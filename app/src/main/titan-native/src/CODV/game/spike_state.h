#pragma once

// Fuzz 4.2 (SHA256 3e722ec2...702e7), RVA E37934-E3A438.
// Verified against original ARM64 instructions; see docs/spike-fuzz-port-20261013.md.
// One actor owns one ClockState. No animation progress is used as a fuse clock.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace codv::spike {

struct Sample {
    bool valid = false;
    bool defusing = false;
    bool defused = false;
    bool timer_present = false;
    bool timer_finished = false;
    float world_time = 0.f;
    float spawn_time = 0.f;
    float plant_duration = 0.f;
    float defuse_duration = 7.f;
    float defuse_start = 0.f;
    float extension = 0.f;
    float fuse_start = 0.f;
    float fuse_end = 0.f;
    float timer_start = 0.f;
    // Keep new integration metadata after the original replay fixture fields.
    bool round_finished = false;
};

struct ClockState {
    bool seen = false;
    bool terminal_defuse = false;
    bool terminal_round = false;
    double first_seen = 0.;
    float last_spawn_time = 0.f;
    bool plant_known = false;
    double plant_epoch = 0.;
    bool end_known = false;
    float end_time = 0.f;
    bool smooth_known = false;
    float smooth_end = 0.f;
    float smooth_world = 0.f;
    double smooth_epoch = 0.;
    bool was_defusing = false;
    bool defuse_latched = false;
    bool can_defuse_at_start = false;
    bool defuse_clock_known = false;
    double defuse_epoch = 0.;
    float last_defuse_start = 0.f;
    float last_world = 0.f;
};

struct Result {
    bool active = false;
    bool defusing = false;
    bool can_defuse = false;
    bool half = false;
    float remaining = 0.f;
    float total = 45.f;
    float life = 0.f;
    float progress = 0.f;
    float required = 7.f;
};

inline bool Positive(float v) { return std::isfinite(v) && v > 0.f; }
inline float Clamp01(float v) { return std::clamp(v, 0.f, 1.f); }

inline float SmoothRemaining(ClockState& c, float end, float world, double now) {
    if (!c.smooth_known || c.smooth_end != end || c.smooth_world != world) {
        c.smooth_known = true;
        c.smooth_end = end;
        c.smooth_world = world;
        c.smooth_epoch = now;
    }
    return std::max(0.f, (end - world) - static_cast<float>(now - c.smooth_epoch));
}

inline Result Evaluate(const Sample& s, double now, ClockState& c) {
    Result out{};
    if (!std::isfinite(now)) return out;
    // A terminal actor stays terminal across small server-time corrections.
    // The reader clears these clocks on a new world; within one world, only a
    // new spawn identity may release a terminal latch.
    if (s.valid && c.seen && (now < c.first_seen ||
        (!(c.terminal_defuse || c.terminal_round) &&
         Positive(s.world_time) && s.world_time < c.last_world) ||
        (Positive(s.spawn_time) && Positive(c.last_spawn_time) &&
         s.spawn_time != c.last_spawn_time))) c = {};
    // Round completion is independent of whether this actor's fields can be
    // read on that frame. Latch it even through a transient actor read failure.
    if (s.round_finished || (s.valid && (s.defused ||
        (s.timer_present && s.timer_finished)))) {
        c.terminal_round |= s.round_finished;
        c.terminal_defuse |= s.valid && (s.defused ||
            (s.timer_present && s.timer_finished));
        if (!c.seen) c.first_seen = now;
        c.seen = true;
        if (s.valid) {
            c.last_world = s.world_time;
            c.last_spawn_time = s.spawn_time;
        }
        return out;
    }
    if (!s.valid) return out;
    if (c.terminal_defuse || c.terminal_round) return out;
    if (!c.seen) { c.seen = true; c.first_seen = now; c.last_spawn_time = s.spawn_time; }
    c.last_world = s.world_time;
    const bool planted = Positive(s.world_time) && Positive(s.spawn_time) &&
        Positive(s.plant_duration) && s.world_time >= s.spawn_time + s.plant_duration;
    if (planted && !c.plant_known) {
        c.plant_known = true;
        c.plant_epoch = now - static_cast<double>(s.world_time - (s.spawn_time + s.plant_duration));
    }
    out.total = 45.f + ((std::isfinite(s.extension) && s.extension >= 0.f && s.extension <= 60.f)
                       ? s.extension : 0.f);
    bool have_timer = false;
    float raw_remaining = 0.f;
    auto accept_end = [&](float end) {
        c.end_known = true;
        c.end_time = end;
        raw_remaining = end - s.world_time;
        if (raw_remaining > 0.f) {
            out.remaining = SmoothRemaining(c, end, s.world_time, now);
            have_timer = out.remaining > 0.f;
        }
    };
    if (s.timer_present && std::isfinite(s.world_time) && std::isfinite(s.timer_start) &&
        s.world_time >= s.timer_start) accept_end(s.timer_start + out.total);
    if (!have_timer && s.world_time >= s.fuse_start && s.fuse_start > 0.f &&
        s.fuse_end > s.world_time) accept_end(s.fuse_end);
    if (!have_timer && c.end_known) {
        if (Positive(s.world_time) && std::isfinite(c.end_time)) {
            raw_remaining = c.end_time - s.world_time;
            if (raw_remaining > 0.f) {
                out.remaining = SmoothRemaining(c, c.end_time, s.world_time, now);
                have_timer = out.remaining > 0.f;
            }
        }
    } else if (!have_timer && !(s.fuse_end > 0.f && s.world_time >= s.fuse_end) &&
               (s.defusing || planted)) {
        if (!c.plant_known) { c.plant_known = true; c.plant_epoch = c.first_seen; }
        raw_remaining = out.total - static_cast<float>(now - c.plant_epoch);
        if (raw_remaining > 0.f) { out.remaining = raw_remaining; have_timer = true; }
    }
    if (!have_timer) return Result{};

    out.active = true;
    out.defusing = s.defusing;
    out.can_defuse = raw_remaining >= s.defuse_duration;
    if (s.defusing) {
        if (!c.was_defusing) { c.defuse_latched = true; c.can_defuse_at_start = out.can_defuse; }
        if (c.defuse_latched) out.can_defuse = c.can_defuse_at_start;
    } else c.defuse_latched = false;
    c.was_defusing = s.defusing;
    out.half = s.defuse_duration >= 2.5f && s.defuse_duration <= 3.5f;
    out.required = s.defuse_duration > 0.1f && s.defuse_duration < 20.f
        ? s.defuse_duration : (out.half ? 3.5f : 7.f);
    if (!s.defusing) {
        c.defuse_clock_known = false;
        c.last_defuse_start = 0.f;
        out.progress = out.half ? 0.5f : 0.f;
    } else {
        const float server_elapsed = s.world_time - s.defuse_start;
        const bool valid_elapsed = s.defuse_start > 0.f && s.world_time >= s.defuse_start &&
            server_elapsed >= 0.f && server_elapsed <=
                (out.half ? 2.f * out.required : out.required) + 0.5f;
        if (!c.defuse_clock_known || (s.defuse_start > 0.f &&
            std::fabs(s.defuse_start - c.last_defuse_start) > 0.05f)) {
            c.defuse_clock_known = true;
            c.defuse_epoch = now - (valid_elapsed ? static_cast<double>(server_elapsed) : 0.);
            c.last_defuse_start = s.defuse_start;
        } else if (valid_elapsed && server_elapsed > static_cast<float>(now - c.defuse_epoch) + 0.12f) {
            c.defuse_epoch = now - static_cast<double>(server_elapsed);
        }
        const float elapsed = static_cast<float>(now - c.defuse_epoch);
        out.progress = out.half ? elapsed / (2.f * out.required) +
                                  (elapsed <= out.required ? 0.5f : 0.f)
                                : elapsed / out.required;
        out.progress = Clamp01(out.progress);
    }
    out.life = 1.f - out.remaining / (out.total > 0.f ? out.total : 1.f);
    return out;
}

inline float DefuseRemaining(const Result& s) {
    return std::max(0.f, std::max(0.f, s.required) * (s.half ? 2.f : 1.f) *
                        (1.f - Clamp01(s.progress)));
}

} // namespace codv::spike
