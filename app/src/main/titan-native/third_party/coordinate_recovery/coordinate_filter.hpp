#ifndef COORDINATE_RECOVERY_COORDINATE_FILTER_HPP
#define COORDINATE_RECOVERY_COORDINATE_FILTER_HPP

// Readable C++17 reconstruction of sample functions 0x25FC4C and 0x263680.
// This is a coordinate/bone cache repair filter; it has no cryptographic key.
// Compile without -ffast-math. IEEE-754 comparison behavior is significant.
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <type_traits>
#include <unordered_map>

namespace coordinate_recovery {

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

constexpr std::size_t kBoneCount = 15;
using Bones = std::array<Vec3, kBoneCount>;

// Layout of a vector element consumed by 0x25FC4C. The meaning of
// cached_scalar and active_tag is not established by this function.
struct EntityRecord {
    std::uint64_t id = 0;                   // +0x00
    std::int32_t cached_scalar = 0;          // +0x08
    std::uint8_t scalar_valid = 0;           // +0x0C
    std::array<std::uint8_t, 3> reserved0{}; // +0x0D
    std::uint32_t active_tag = 0;            // +0x10
    std::uint8_t position_valid = 0;         // +0x14
    std::uint8_t bones_valid = 0;            // +0x15
    std::array<std::uint8_t, 2> reserved1{}; // +0x16
    Vec3 position{};                        // +0x18
    Bones bones{};                          // +0x24
};

static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559,
              "The original uses IEEE-754 binary32");
static_assert(sizeof(Vec3) == 12);
static_assert(std::is_standard_layout<EntityRecord>::value);
static_assert(sizeof(EntityRecord) == 216);
static_assert(offsetof(EntityRecord, cached_scalar) == 8);
static_assert(offsetof(EntityRecord, scalar_valid) == 12);
static_assert(offsetof(EntityRecord, active_tag) == 16);
static_assert(offsetof(EntityRecord, position_valid) == 20);
static_assert(offsetof(EntityRecord, bones_valid) == 21);
static_assert(offsetof(EntityRecord, position) == 24);
static_assert(offsetof(EntityRecord, bones) == 36);

// Semantic fields of the 240-byte libc++ hash node in the sample:
// node+0x18 position; node+0x24 relative_bones; node+0xD8 cached_scalar;
// node+0xE0 timestamp_ns; node+0xE8 initialized.
// The original also stores next/hash/key at +0x00/+0x08/+0x10.
struct CacheEntry {
    Vec3 position{};
    Bones relative_bones{};
    std::int32_t cached_scalar = 0;
    std::int64_t timestamp_ns = 0;
    std::uint8_t initialized = 0;
};
using CoordinateCache = std::unordered_map<std::uint64_t, CacheEntry>;

inline bool finite_binary32(float value) noexcept {
    // Exact implementation of (bits & 0x7FFFFFFF) <= 0x7F7FFFFF.
    // In particular, the decompiler's decimal 3.4028e38 is NOT the cutoff.
    std::uint32_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return (bits & 0x7fffffffu) <= 0x7f7fffffu;
}

inline bool valid_position(const Vec3& p) noexcept {
    return finite_binary32(p.x) && finite_binary32(p.y) &&
           finite_binary32(p.z) && p.z >= -50000.0f &&
           (std::fabs(p.x) >= 0.01f || std::fabs(p.y) >= 0.01f ||
            p.z >= -1000.0f);
}

// 0x263680: true means suspicious. NaNs intentionally survive some checks:
// up to two nonfinite/below-floor bones are allowed by the first pass, and
// the following reject-on-< or reject-on-> comparisons do not reject NaN.
inline bool bones_are_suspicious(const Bones& bones, const Vec3& position) {
    unsigned invalid = 0;
    for (const Vec3& b : bones) {
        if (!finite_binary32(b.x) || !finite_binary32(b.y) ||
            !finite_binary32(b.z) || b.z < -50000.0f) {
            ++invalid;
        }
    }
    if (invalid > 2) return true;

    if (std::fabs(bones[0].x - position.x) > 100.0f ||
        std::fabs(bones[0].y - position.y) > 100.0f) {
        return true;
    }
    const float first_z_distance = std::fabs(bones[0].z - position.z);
    if (first_z_distance < 20.0f || first_z_distance > 150.0f) return true;

    unsigned far = 0;
    for (std::size_t i = 1; i < kBoneCount; ++i) {
        const float horizontal = std::hypot(bones[i].x - position.x,
                                            bones[i].y - position.y);
        const float vertical = std::fabs(bones[i].z - position.z);
        // ARM64 FMAXNM, as opposed to FMAX: one NaN yields the other number.
        if (std::fmax(horizontal, vertical) > 220.0f) ++far;
    }
    return far > 3;
}

inline float elapsed_seconds(std::int64_t now_ns, std::int64_t before_ns) noexcept {
    // SUB X wraps modulo 2^64, then SCVTF S interprets the result as signed.
    // Conversion to float occurs BEFORE division by the binary32 1e9 value.
    const std::uint64_t wrapped = static_cast<std::uint64_t>(now_ns) -
                                  static_cast<std::uint64_t>(before_ns);
    std::int64_t signed_delta;
    std::memcpy(&signed_delta, &wrapped, sizeof(signed_delta));
    return static_cast<float>(signed_delta) / 1000000000.0f;
}

inline Vec3 subtract(const Vec3& a, const Vec3& b) noexcept {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
inline Vec3 add(const Vec3& a, const Vec3& b) noexcept {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
inline void hide(EntityRecord& entity) noexcept {
    entity.position_valid = 0;
    entity.bones_valid = 0;
}

// 0x25FC4C. Mutates the records and persistent per-entity cache in place.
// enabled and self_position_valid are bit-0 tests; record/cache flags are
// deliberately bytes since the sample mixes ==1 and bit-0 comparisons.
inline void filter_coordinates(CoordinateCache& cache,
                               std::uint8_t enabled,
                               EntityRecord* entities,
                               std::size_t count,
                               std::uint64_t self_id,
                               Vec3 self_position,
                               std::uint8_t self_position_valid,
                               std::int64_t now_ns) {
    if ((enabled & 1u) == 0) {
        cache.clear();
        return;
    }

    bool have_self_position = (self_position_valid & 1u) != 0 &&
                              valid_position(self_position);
    if (!have_self_position) {
        for (std::size_t i = 0; i < count; ++i) {
            const EntityRecord& candidate = entities[i];
            if (candidate.id == self_id && candidate.position_valid == 1 &&
                valid_position(candidate.position)) {
                self_position = candidate.position;
                have_self_position = true;
                break;
            }
        }
    }

    for (std::size_t i = 0; i < count; ++i) {
        EntityRecord& entity = entities[i];
        if (entity.id == 0 || entity.active_tag == 0) continue;
        if (entity.id == self_id) {
            cache.erase(entity.id); // helper 0x2637E8
            continue;
        }

        if ((entity.position_valid & 1u) == 0) {
            entity.position = {0.0f, 0.0f, -90000.0f};
            entity.position_valid = 1;
        }

        auto found = cache.find(entity.id);
        CacheEntry* previous = found == cache.end() ? nullptr : &found->second;
        if (previous && previous->initialized == 1 &&
            !valid_position(entity.position)) {
            if (elapsed_seconds(now_ns, previous->timestamp_ns) > 0.12f) {
                hide(entity);
                continue;
            }
            entity.position = previous->position;
            entity.position_valid = 1;
        }

        const bool position_bad = !valid_position(entity.position);
        const bool bones_bad = entity.bones_valid != 1 ||
                               bones_are_suspicious(entity.bones, entity.position);
        float age = 999.0f;
        bool speed_jump = false;
        if (previous && previous->initialized == 1) {
            age = elapsed_seconds(now_ns, previous->timestamp_ns);
            if (!position_bad && age > 0.0f && age <= 1.0f) {
                const float moved = std::hypot(entity.position.x - previous->position.x,
                                               entity.position.y - previous->position.y);
                // Original 0x260494 is FMADD, i.e. one final rounding.
                speed_jump = moved * 0.01f > std::fma(age, 12.0f, 0.35f);
            }
        }

        if (!position_bad && !bones_bad && !speed_jump) {
            if (entity.cached_scalar == 0 && previous && previous->cached_scalar != 0) {
                entity.cached_scalar = previous->cached_scalar;
                entity.scalar_valid = 1;
            }
            CacheEntry replacement;
            replacement.position = entity.position;
            for (std::size_t b = 0; b < kBoneCount; ++b) {
                replacement.relative_bones[b] = subtract(entity.bones[b], entity.position);
            }
            replacement.cached_scalar = entity.cached_scalar;
            replacement.timestamp_ns = now_ns;
            replacement.initialized = 1;
            cache[entity.id] = replacement;
        } else if (previous && (previous->initialized & 1u) != 0) {
            if (age > 0.12f) {
                hide(entity);
                continue;
            }
            if (previous->cached_scalar != 0) {
                entity.cached_scalar = previous->cached_scalar;
                entity.scalar_valid = 1;
            }
            if (position_bad || speed_jump) {
                entity.position = previous->position;
                entity.position_valid = 1;
            }
            for (std::size_t b = 0; b < kBoneCount; ++b) {
                entity.bones[b] = add(entity.position, previous->relative_bones[b]);
            }
            entity.bones_valid = entity.position_valid;
            // Repairs do not refresh the cache timestamp.
        }

        // Only horizontal distance is used. Exactly 0.5 is retained.
        // This occurs AFTER accepting a snapshot into the cache.
        if (have_self_position && entity.position_valid == 1 &&
            std::hypot(entity.position.x - self_position.x,
                       entity.position.y - self_position.y) * 0.01f < 0.5f) {
            hide(entity);
        }
    }
}

} // namespace coordinate_recovery
#endif
