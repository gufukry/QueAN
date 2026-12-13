#pragma once
#include "spike_state.h"
#include "ue4/UE4Offsets.h"
#include <cstring>
#include <limits>

namespace codv::spike {

enum class RoundPhase : uint8_t {
    Unknown = 0,
    Ready = 1,
    Fighting = 2,
    Finished = 3,
    C4Time = 4,
};

template<class Reader>
RoundPhase ReadRoundPhase(Reader* drv, uintptr_t pawn) {
    int32_t phase = 0;
    if (!drv || !UE4::Offsets::Address::IsValid(pawn) ||
        !drv->readv(pawn + UE4::Offsets::ASGBaseCharacter::CurrentRoundPhase,
                    &phase, sizeof(phase)) || phase < 1 || phase > 4)
        return RoundPhase::Unknown;
    return static_cast<RoundPhase>(phase);
}

template<class Reader>
float ReadWorldTime(Reader* drv, uintptr_t world) {
    uintptr_t state = 0;
    float time = 0.f;
    if (!drv || !UE4::Offsets::Address::IsValid(world) ||
        !drv->readv(world + UE4::Offsets::UWorld::GameState, &state, sizeof(state)) ||
        !UE4::Offsets::Address::IsValid(state) ||
        !drv->readv(state + UE4::Offsets::AGameStateBase::ReplicatedWorldTimeSeconds,
                    &time, sizeof(time)) || !std::isfinite(time))
        return std::numeric_limits<float>::quiet_NaN();
    return time;
}

template<class Reader>
Sample ReadActorSample(Reader* drv, uintptr_t actor, float world_time) {
    Sample s{};
    namespace O = UE4::Offsets::SpikeActor;
    // A failed clock read is not server time zero: allowing it through would
    // activate the sample's timer-start-zero or active-defuse fallback paths.
    if (!drv || !UE4::Offsets::Address::IsValid(actor) || !std::isfinite(world_time)) return s;
    // Coalesce this contiguous span; do not repeat reads in render/radar.
    uint8_t fields[O::Extension + sizeof(float) - O::PlantDuration]{};
    uint8_t defused = 0;
    if (!drv->readv(actor + O::PlantDuration, fields, sizeof(fields)) ||
        !drv->readv(actor + O::Defused, &defused, sizeof(defused))) return s;
    auto number = [&](uintptr_t offset) {
        float value = 0.f;
        std::memcpy(&value, fields + offset - O::PlantDuration, sizeof(value));
        return value;
    };
    const uint8_t defusing = fields[O::Defusing - O::PlantDuration];
    if (defused > 1 || defusing > 1) return s;
    s.world_time = world_time;
    s.plant_duration = number(O::PlantDuration);
    s.defuse_duration = number(O::DefuseDuration);
    s.defuse_start = number(O::DefuseStart);
    s.extension = number(O::Extension);
    s.fuse_start = number(O::FuseStart);
    s.fuse_end = number(O::FuseEnd);
    s.defusing = defusing != 0;
    s.defused = defused != 0;
    // Reject corrupt/mismatched actor layouts instead of inventing a countdown.
    if (!std::isfinite(s.plant_duration) || !std::isfinite(s.defuse_duration) ||
        !std::isfinite(s.defuse_start) || !std::isfinite(s.fuse_start) ||
        !std::isfinite(s.fuse_end)) return Sample{};
    (void)drv->readv(actor + O::SpawnTime, &s.spawn_time, sizeof(s.spawn_time));
    uintptr_t timer = 0;
    if (drv->readv(actor + O::Timer, &timer, sizeof(timer)) &&
        UE4::Offsets::Address::IsValid(timer)) {
        uint8_t finished = 0;
        float start = 0.f;
        if (drv->readv(timer + O::TimerFinished, &finished, sizeof(finished)) &&
            drv->readv(timer + O::TimerStart, &start, sizeof(start)) &&
            finished <= 1 && std::isfinite(start)) {
            s.timer_present = true;
            s.timer_finished = finished != 0;
            s.timer_start = start;
        }
    }
    s.valid = true;
    return s;
}

} // namespace codv::spike
