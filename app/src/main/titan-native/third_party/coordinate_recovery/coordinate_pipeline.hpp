#pragma once

// Readable static reconstruction of 0x25EDEC/0x25F2D8 and their acquisition
// helpers. MemoryReader is intended for offline snapshots. No driver loading,
// process attachment, name-string reads, drawing, or original 280-byte record
// ABI is reproduced here. Object/field names are semantic guesses, not SDK
// symbols. In particular cached_scalar is not proven to be a player ID.
#include "coordinate_reader.hpp"

#include <array>
#include <cstdint>
#include <unordered_set>
#include <utility>
#include <vector>

namespace coordinate_recovery::reconstructed {

using acquisition::Address;
using acquisition::MemoryReader;
using Matrix = std::array<float, 16>;

struct TeamFields {
    std::int32_t first{};
    std::int32_t second{};
    bool first_valid{};
    bool second_valid{};
};

struct HealthFields {
    float current{};
    float maximum{100.0F};
    bool current_valid{};
    bool maximum_valid{};
};

struct ActorMetadata {
    Address state{}; // Original record +0xD8; "state" is inferred.
    Address mesh{};  // Original record +0xE0.
    HealthFields health{};
    TeamFields team{};
    std::uint8_t relationship{}; // Original +0xF8, source actor+0x910.
    bool relationship_valid{};
};

struct Frame {
    Address scene{}; // Original snapshot +0x00; scene/world semantics inferred.
    Address root{};  // +0x08.
    Address local_actor{}; // +0x10.
    Vec3 local_position{}; // +0x18.
    std::uint8_t local_position_valid{}; // +0x24.
    TeamFields local_team{}; // Values +0x28/+0x2C; validity is retained for clarity.
    Matrix matrix{}; // +0x30.
    std::vector<EntityRecord> records;
    // metadata[i] belongs to records[i]. It is not the original record tail.
    std::vector<ActorMetadata> metadata;
};

namespace detail {
namespace reader_detail = acquisition::detail;

inline bool pointer(const MemoryReader& memory, Address address, Address& out) {
    out = 0;
    return reader_detail::read_address(memory, address, out) &&
           acquisition::valid_pointer(out);
}
inline bool i32(const MemoryReader& memory, Address address, std::int32_t& out) {
    std::array<std::uint8_t, 4> bytes{};
    if (!reader_detail::read(memory, address, bytes.data(), bytes.size())) return false;
    out = reader_detail::load_i32_le(bytes.data());
    return true;
}
inline bool byte(const MemoryReader& memory, Address address, std::uint8_t& out) {
    return reader_detail::read(memory, address, &out, 1);
}
inline bool number(const MemoryReader& memory, Address address, float& out) {
    std::array<std::uint8_t, 4> bytes{};
    if (!reader_detail::read(memory, address, bytes.data(), bytes.size())) return false;
    out = reader_detail::load_float_le(bytes.data());
    return true;
}

// 0x26091C: ordinary 4x4 matrix acquisition, without decryption.
inline bool matrix(const MemoryReader& memory, Address base, Matrix& out) {
    Address p0{}, p1{}, p2{};
    if (!pointer(memory, base + 0xB7D6928, p0) ||
        !pointer(memory, p0 + 0x10, p1) ||
        !pointer(memory, p1 + 0x08, p2)) return false;
    std::array<std::uint8_t, 64> bytes{};
    if (!reader_detail::read(memory, p2 + 0x690, bytes.data(), bytes.size())) return false;
    bool nonzero = false;
    for (std::size_t i = 0; i != out.size(); ++i) {
        out[i] = reader_detail::load_float_le(bytes.data() + 4 * i);
        if (!finite_binary32(out[i])) return false;
        nonzero = nonzero || std::fabs(out[i]) > 0.000001F;
    }
    return nonzero;
}

// 0x261158. The second field is not required to be positive. Failed fallback
// leaves any successfully read primary values/flags intact.
inline TeamFields team(const MemoryReader& memory, Address state, Address actor) {
    TeamFields out{};
    if (state != 0) {
        const bool first_read = i32(memory, state + 0x4C0, out.first);
        out.first_valid = first_read && out.first > 0;
        out.second_valid = i32(memory, state + 0x4C4, out.second);
        if (out.first_valid && out.second_valid) return out;
    }
    std::int32_t first{}, second{};
    const bool first_read = i32(memory, actor + 0x16C8, first);
    const bool second_read = i32(memory, actor + 0x16C4, second);
    if (first_read && first > 0 && second_read) {
        out.first = first;
        out.second = second;
        out.first_valid = out.second_valid = true;
    }
    return out;
}

// 0x261670: health chain actor+0x6E8 -> +0x158 -> +0x0.
inline HealthFields health(const MemoryReader& memory, Address actor) {
    HealthFields out{};
    Address p0{}, p1{}, p2{};
    if (!pointer(memory, actor + 0x6E8, p0) ||
        !pointer(memory, p0 + 0x158, p1) || !pointer(memory, p1, p2)) return out;
    float current{}, maximum{};
    if (number(memory, p2 + 0xEC, current) && finite_binary32(current) &&
        current >= -1.0F && current < 100000.0F) {
        out.current = std::fmax(current, 0.0F);
        out.current_valid = true;
    }
    if (number(memory, p2 + 0x184, maximum) && finite_binary32(maximum) &&
        maximum > 0.0F && maximum < 100000.0F) {
        out.maximum = maximum;
        out.maximum_valid = true;
    }
    return out;
}

// 0x261990. Calling-convention recovery: x1=actor, x2=state,
// w3=current_valid, w4=maximum_valid, s0=current_health.
inline bool dead(const MemoryReader& memory, Address actor, Address state,
                 const HealthFields& health) {
    if (health.current_valid && health.current > 0.0F) return false;
    if (health.current_valid && health.current <= 0.0F && health.maximum_valid)
        return true;
    std::int32_t value{};
    if (i32(memory, actor + 0x171C, value) &&
        static_cast<std::uint32_t>(value) <= 2)
        return value != 0;
    value = 0;
    if (state == 0 || !i32(memory, state + 0x528, value)) return false;
    return static_cast<std::uint32_t>(value) - 1U < 2U;
}

inline bool same_team(const TeamFields& a, const TeamFields& b) {
    return a.first_valid && a.second_valid && b.first_valid && b.second_valid &&
           a.first == b.first && a.second == b.second;
}
} // namespace detail

// Prefix of 0x25D1AC's per-actor display condition. Projection can reject
// additional records later. Both flags are required even with bone drawing off.
inline bool render_candidate(const EntityRecord& record) noexcept {
    return record.position_valid == 1 && record.bones_valid == 1 &&
           finite_binary32(record.position.x) && finite_binary32(record.position.y) &&
           finite_binary32(record.position.z) && record.position.z >= -50000.0F;
}

class Pipeline {
public:
    explicit Pipeline(MemoryReader memory) : memory_(std::move(memory)) {}

    // 0x25D018: reset both caches and all context identity fields.
    void reset() {
        mesh_cache_.clear();
        coordinate_cache_.clear();
        base_ = mesh_scene_ = mesh_local_ = filter_scene_ = filter_local_ = 0;
    }

    // Mirrors 0x25EDEC wrapping 0x25F2D8. Failure resets every cache and
    // leaves out empty, never leaking a partially collected frame.
    // Single-time convenience overload for a deterministic snapshot.
    bool update(Address module_base, std::uint8_t enabled, std::int64_t now_ns,
                Frame& out) {
        return update(module_base, enabled, now_ns, now_ns, out);
    }

    // The binary samples acquisition time before entity iteration and, unless
    // given an explicit filtering-time override, samples again after collection.
    // Separate explicit times preserve that distinction without reading a clock.
    bool update(Address module_base, std::uint8_t enabled,
                std::int64_t acquisition_now_ns, std::int64_t filter_now_ns,
                Frame& out) {
        out = Frame{};
        if (base_ != module_base) {
            reset();
            base_ = module_base;
        }
        Frame temporary;
        if (!collect(module_base, acquisition_now_ns, temporary)) {
            reset();
            return false;
        }
        if (filter_scene_ != temporary.scene || filter_local_ != temporary.local_actor) {
            coordinate_cache_.clear();
            filter_scene_ = temporary.scene;
            filter_local_ = temporary.local_actor;
        }
        filter_coordinates(coordinate_cache_, enabled & 1U,
                           temporary.records.data(), temporary.records.size(),
                           temporary.local_actor, temporary.local_position,
                           temporary.local_position_valid, filter_now_ns);
        out = std::move(temporary);
        return true;
    }

    const acquisition::MeshSelectionCache& mesh_cache() const { return mesh_cache_; }
    const CoordinateCache& coordinate_cache() const { return coordinate_cache_; }

private:
    bool collect(Address base, std::int64_t now_ns, Frame& frame) {
        // The binary validates a masked copy of module_base but adds offsets
        // to the original input value. Preserve that distinction here.
        if (!acquisition::valid_pointer(acquisition::normalize_pointer(base))) return false;
        Address node70{}, node30{};
        if (!detail::pointer(memory_, base + 0xB7BA1F0, frame.root) ||
            !detail::pointer(memory_, frame.root + 0x70, node70) ||
            !detail::pointer(memory_, node70 + 0x70, frame.scene) ||
            !detail::pointer(memory_, frame.root + 0x30, node30) ||
            !detail::pointer(memory_, node30 + 0x2F8, frame.local_actor)) return false;

        // 0x25ED88 only clears the mesh cache. The coordinate cache identity
        // is separately checked by update after collection has succeeded.
        if ((mesh_scene_ != 0 && mesh_scene_ != frame.scene) ||
            (mesh_local_ != 0 && mesh_local_ != frame.local_actor)) mesh_cache_.clear();
        mesh_scene_ = frame.scene;
        mesh_local_ = frame.local_actor;
        if (!detail::matrix(memory_, base, frame.matrix)) return false;
        frame.local_position_valid = acquisition::read_position_with_fallback(
            memory_, frame.local_actor, frame.local_position);
        Address local_state{};
        if (!detail::pointer(memory_, frame.local_actor + 0x8E8, local_state) &&
            !detail::pointer(memory_, frame.local_actor + 0x2E8, local_state))
            local_state = 0;
        frame.local_team = detail::team(memory_, local_state, frame.local_actor);

        Address list_owner{};
        if (!detail::pointer(memory_, frame.scene + 0x1C0, list_owner)) return false;
        std::array<std::uint8_t, 16> bytes{};
        if (!acquisition::detail::read(memory_, list_owner + 0x2E0,
                                        bytes.data(), bytes.size())) return false;
        const Address data = acquisition::normalize_pointer(
            acquisition::detail::load_u64_le(bytes.data()));
        const auto count = acquisition::detail::load_i32_le(bytes.data() + 8);
        const auto capacity = acquisition::detail::load_i32_le(bytes.data() + 12);
        if (static_cast<std::uint32_t>(count) > 512U || capacity < count ||
            capacity > 1024 || (count != 0 && !acquisition::valid_pointer(data)))
            return false;
        frame.records.reserve(static_cast<std::size_t>(count));
        frame.metadata.reserve(static_cast<std::size_t>(count));
        std::unordered_set<Address> seen;
        for (std::int32_t i = 0; i < count; ++i) {
            ActorMetadata metadata;
            Address actor{};
            // State-slot failure aborts the frame; actor-field failure skips.
            if (!detail::pointer(memory_, data + 8ULL * i, metadata.state)) return false;
            if (!detail::pointer(memory_, metadata.state + 0x4E8, actor)) continue;
            if (actor == frame.local_actor || !seen.insert(actor).second) continue;
            EntityRecord record{};
            record.id = actor;
            record.active_tag = 1;
            metadata.team = detail::team(memory_, metadata.state, actor);
            metadata.relationship_valid = detail::byte(
                memory_, actor + 0x910, metadata.relationship);
            if (metadata.relationship_valid &&
                (metadata.relationship == 3 || metadata.relationship == 4)) continue;
            const bool relationship_exemption = metadata.relationship_valid &&
                (metadata.relationship == 1 || metadata.relationship == 2);
            if (!relationship_exemption && detail::same_team(metadata.team, frame.local_team))
                continue;
            metadata.health = detail::health(memory_, actor);
            if (detail::dead(memory_, actor, metadata.state, metadata.health)) continue;
            std::int32_t scalar{};
            if (detail::i32(memory_, metadata.state + 0x4D0, scalar) &&
                static_cast<std::uint32_t>(scalar) - 1U <= 0x05F5E0FEU) {
                record.cached_scalar = scalar;
                record.scalar_valid = 1;
            }
            // Name conversion at 0x261BB8 is intentionally omitted: it does
            // not feed coordinate filtering or influence entity admission.
            record.position_valid = acquisition::read_position_primary(
                memory_, actor, record.position);
            metadata.mesh = acquisition::select_mesh(memory_, mesh_cache_, actor, now_ns);
            record.bones_valid = acquisition::read_bones(memory_, metadata.mesh, record.bones);
            frame.records.push_back(record);
            frame.metadata.push_back(metadata);
        }
        return true;
    }

    MemoryReader memory_;
    acquisition::MeshSelectionCache mesh_cache_;
    CoordinateCache coordinate_cache_;
    Address base_{};
    Address mesh_scene_{}, mesh_local_{};
    Address filter_scene_{}, filter_local_{};
};

} // namespace coordinate_recovery::reconstructed
