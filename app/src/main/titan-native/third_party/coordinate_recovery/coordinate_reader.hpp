#pragma once

// Reconstructed from the AArch64 sample, not original source or a game SDK.
// Offline acquisition only: provide a callback backed by a memory dump.
#include "coordinate_filter.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <limits>
#include <unordered_map>

namespace coordinate_recovery::acquisition {

using Address = std::uint64_t;
// Return true only when all requested bytes have been copied to destination.
using MemoryReader = std::function<bool(Address, void*, std::size_t)>;
using BonePositions = std::array<Vec3, 15>;

inline constexpr Address kPointerMask = 0x00FFFFFFFFFFFFFFULL;
inline constexpr Address kPointerMinimum = 0x10000001ULL;
inline constexpr Address kPointerMaximum = 0xFFFFFFFFFFULL;
inline constexpr Address kPoisonPointer = 0x7F800001ULL;
inline constexpr Address kPrimaryComponentOffset = 0x338;
inline constexpr Address kPrimaryPositionOffset = 0x1F0;
inline constexpr Address kFallbackComponentOffset = 0x198;
inline constexpr Address kFallbackPositionOffset = 0x134;
inline constexpr Address kMeshTransformOffset = 0x1E0;
inline constexpr Address kBoneArrayOffset = 0x580;
inline constexpr Address kBoneStride = 0x30;
inline constexpr std::size_t kTransformReadSize = 0x28;
inline constexpr std::int64_t kMeshHoldNanoseconds = 121000000;
// .rodata 0x23A948 and 0x23A960, in the exact source iteration order.
inline constexpr std::array<Address, 3> kMeshOffsets{0xE30, 0xE20, 0x328};
inline constexpr std::array<std::int32_t, 15> kBoneIndices{
    9, 6, 3, 21, 44, 22, 45, 23, 46, 68, 72, 69, 73, 70, 74};

static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559,
              "The sample uses IEEE-754 binary32");

namespace detail {

inline std::uint32_t load_u32_le(const std::uint8_t* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}

inline std::uint64_t load_u64_le(const std::uint8_t* p) {
    return load_u32_le(p) | (std::uint64_t(load_u32_le(p + 4)) << 32);
}

inline float load_float_le(const std::uint8_t* p) {
    const auto bits = load_u32_le(p);
    float result;
    std::memcpy(&result, &bits, sizeof(result));
    return result;
}

inline std::int32_t load_i32_le(const std::uint8_t* p) {
    const auto bits = load_u32_le(p);
    std::int32_t result;
    std::memcpy(&result, &bits, sizeof(result));
    return result;
}

inline Vec3 load_vec3_le(const std::uint8_t* p) {
    return {load_float_le(p), load_float_le(p + 4), load_float_le(p + 8)};
}

// The actual binary compares float magnitude bits with 0x7F7FFFFF.
// This includes FLT_MAX (the decimal "3.4028e38" in IDA is rounded).
inline bool finite(float value) {
    std::uint32_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return (bits & 0x7FFFFFFFU) <= 0x7F7FFFFFU;
}

inline bool finite(const Vec3& v) {
    return finite(v.x) && finite(v.y) && finite(v.z);
}

inline bool read(const MemoryReader& memory, Address address, void* out,
                 std::size_t size) {
    return address != 0 && memory && memory(address, out, size);
}

inline bool read_address(const MemoryReader& memory, Address address,
                         Address& out) {
    std::array<std::uint8_t, 8> bytes{};
    if (!read(memory, address, bytes.data(), bytes.size())) return false;
    out = load_u64_le(bytes.data()) & kPointerMask;
    return true;
}

inline bool read_vec3(const MemoryReader& memory, Address address, Vec3& out) {
    std::array<std::uint8_t, 12> bytes{};
    if (!read(memory, address, bytes.data(), bytes.size())) return false;
    out = load_vec3_le(bytes.data());
    return true;
}

inline std::int64_t signed_wrapping_delta(std::int64_t now,
                                         std::int64_t before) {
    const auto bits = std::uint64_t(now) - std::uint64_t(before);
    std::int64_t result;
    std::memcpy(&result, &bits, sizeof(result));
    return result;
}

}  // namespace detail

inline Address normalize_pointer(Address pointer) { return pointer & kPointerMask; }

inline bool valid_pointer(Address normalized_pointer) {
    return normalized_pointer != kPoisonPointer &&
           normalized_pointer >= kPointerMinimum &&
           normalized_pointer <= kPointerMaximum;
}

inline Vec3 invalid_position() { return {0.0F, 0.0F, -90000.0F}; }

// sub_261DB0: read *(actor + 0x338) -> component + 0x1F0.
// It rejects NaN/Inf only; range/out-of-world rejection is in its wrapper.
inline bool read_position_primary(const MemoryReader& memory, Address actor,
                                  Vec3& output) {
    output = invalid_position();
    Address component = 0;
    Vec3 candidate{};
    if (!detail::read_address(memory, actor + kPrimaryComponentOffset, component) ||
        !valid_pointer(component) ||
        !detail::read_vec3(memory, component + kPrimaryPositionOffset, candidate) ||
        !detail::finite(candidate)) return false;
    output = candidate;
    return true;
}

inline bool position_acceptable_for_fallback_wrapper(const Vec3& position) {
    return detail::finite(position) && position.z >= -50000.0F &&
           (std::fabs(position.x) >= 0.01F || std::fabs(position.y) >= 0.01F ||
            position.z >= -1000.0F);
}

// sub_260D4C: the local/reference-position path, including its alternative read.
// Actor acquisition at 0x25FA8C calls read_position_primary directly.
inline bool read_position_with_fallback(const MemoryReader& memory, Address actor,
                                        Vec3& output) {
    if (read_position_primary(memory, actor, output) &&
        position_acceptable_for_fallback_wrapper(output)) return true;
    Address component = 0;
    Vec3 candidate{};
    if (detail::read_address(memory, actor + kFallbackComponentOffset, component) &&
        valid_pointer(component) &&
        detail::read_vec3(memory, component + kFallbackPositionOffset, candidate) &&
        position_acceptable_for_fallback_wrapper(candidate)) {
        output = candidate;
        return true;
    }
    output = invalid_position();
    return false;
}

struct MeshDescriptor {
    Address mesh{};
    Address bone_data{};
    std::int32_t count{};
    std::int32_t capacity{};
    bool pointer_valid{};
    bool bones_valid{};
};
static_assert(offsetof(MeshDescriptor, bone_data) == 0x08);
static_assert(offsetof(MeshDescriptor, count) == 0x10);
static_assert(offsetof(MeshDescriptor, capacity) == 0x14);
static_assert(offsetof(MeshDescriptor, pointer_valid) == 0x18);
static_assert(offsetof(MeshDescriptor, bones_valid) == 0x19);

// sub_262CAC, returned by hidden result pointer in x8. x1 is the mesh pointer.
inline MeshDescriptor inspect_mesh(const MemoryReader& memory, Address mesh) {
    MeshDescriptor result{};
    result.mesh = normalize_pointer(mesh);
    result.pointer_valid = valid_pointer(result.mesh);
    if (!result.pointer_valid) return result;
    std::array<std::uint8_t, 16> bytes{};
    if (!detail::read(memory, result.mesh + kBoneArrayOffset,
                      bytes.data(), bytes.size())) return result;
    result.bone_data = normalize_pointer(detail::load_u64_le(bytes.data()));
    result.count = detail::load_i32_le(bytes.data() + 8);
    result.capacity = detail::load_i32_le(bytes.data() + 12);
    result.bones_valid = valid_pointer(result.bone_data) &&
        result.count >= 75 && result.count <= 1024 &&
        result.capacity >= result.count && result.capacity <= 2048;
    return result;
}

struct MeshCacheEntry {
    Address selected_mesh{};
    std::int64_t last_good_nanoseconds{};
    bool has_good_timestamp{};
};

struct MeshSelectionCache {
    std::unordered_map<Address, MeshCacheEntry> entries;
    void clear() { entries.clear(); }
    void erase(Address actor) { entries.erase(actor); }
};

// sub_261F4C: sticky selection across three actor fields. A still-present
// mesh retains priority for 121 ms after its bone array last passed validation.
// Missing current mesh switches immediately. A clock rollback also preserves
// the mesh because the original delta test is signed and has no lower bound.
inline Address select_mesh(const MemoryReader& memory, MeshSelectionCache& cache,
                           Address actor, std::int64_t now_nanoseconds) {
    std::array<MeshDescriptor, 3> candidates{};
    Address first_pointer = 0;
    Address first_good = 0;
    for (std::size_t i = 0; i != kMeshOffsets.size(); ++i) {
        Address pointer = 0;
        if (!detail::read_address(memory, actor + kMeshOffsets[i], pointer) ||
            !valid_pointer(pointer)) continue;
        candidates[i] = inspect_mesh(memory, pointer);
        if (first_pointer == 0 && candidates[i].pointer_valid) first_pointer = pointer;
        if (first_good == 0 && candidates[i].bones_valid) first_good = pointer;
    }

    auto& entry = cache.entries[actor];
    bool present = false;
    bool good = false;
    if (entry.selected_mesh != 0) {
        for (const auto& candidate : candidates) {
            if (candidate.mesh == entry.selected_mesh && candidate.pointer_valid) {
                present = true;
                good = candidate.bones_valid;
                break;
            }
        }
    }
    if (good) {
        entry.last_good_nanoseconds = now_nanoseconds;
        entry.has_good_timestamp = true;
    }
    const bool hold = entry.has_good_timestamp &&
        detail::signed_wrapping_delta(now_nanoseconds, entry.last_good_nanoseconds) <
        kMeshHoldNanoseconds;

    if (!present) {
        entry.selected_mesh = first_good != 0 ? first_good : first_pointer;
        entry.has_good_timestamp = first_good != 0;
        if (first_good != 0) entry.last_good_nanoseconds = now_nanoseconds;
    } else if (!good && !hold && first_good != 0) {
        entry.selected_mesh = first_good;
        entry.has_good_timestamp = true;
        entry.last_good_nanoseconds = now_nanoseconds;
    }

    const Address result = entry.selected_mesh;
    if ((result | first_pointer) == 0) cache.entries.erase(actor);
    return result;
}

// Both mesh component and bone reads request 40 bytes. The transform array's
// element stride is 48 bytes; there is no padding between translation and scale
// among the 40 bytes this sample actually reads.
struct Transform40 {
    std::array<float, 4> rotation{};  // x, y, z, w
    Vec3 translation{};
    Vec3 scale{};
};
static_assert(sizeof(Transform40) == kTransformReadSize);
static_assert(offsetof(Transform40, translation) == 0x10);
static_assert(offsetof(Transform40, scale) == 0x1C);

inline bool read_transform(const MemoryReader& memory, Address address,
                           Transform40& result) {
    std::array<std::uint8_t, kTransformReadSize> bytes{};
    if (!detail::read(memory, address, bytes.data(), bytes.size())) return false;
    for (std::size_t i = 0; i != 4; ++i)
        result.rotation[i] = detail::load_float_le(bytes.data() + 4 * i);
    result.translation = detail::load_vec3_le(bytes.data() + 0x10);
    result.scale = detail::load_vec3_le(bytes.data() + 0x1C);
    return true;
}

inline bool valid_component_transform(const Transform40& transform) {
    const auto& q = transform.rotation;
    float norm2 = std::fma(q[0], q[0], q[1] * q[1]);
    norm2 = std::fma(q[2], q[2], norm2);
    norm2 = std::fma(q[3], q[3], norm2);
    return detail::finite(norm2) && norm2 > 0.25F && norm2 < 4.0F &&
           detail::finite(transform.translation) && detail::finite(transform.scale) &&
           std::fabs(transform.scale.x) > 0.001F &&
           std::fabs(transform.scale.y) > 0.001F &&
           std::fabs(transform.scale.z) > 0.001F;
}

// sub_262230, 0x26251C..0x2625A8. Equivalent to
// t + (w*w-dot(q.xyz,q.xyz))*p + 2*q.xyz*dot(q.xyz,p)
//   + 2*w*cross(q.xyz,p), where p = local_translation * component.scale.
// No quaternion normalization and no parent-bone traversal are performed.
// Explicit fma preserves the sample's fused ARM operations. Compile without
// -ffast-math and with -ffp-contract=off for the remaining non-fused products.
inline Vec3 transform_bone_translation(const Transform40& component,
                                       const Vec3& local_translation) {
    const float qx = component.rotation[0], qy = component.rotation[1];
    const float qz = component.rotation[2], qw = component.rotation[3];
    const float py = local_translation.y * component.scale.y;
    const float pz = local_translation.z * component.scale.z;
    const float px = local_translation.x * component.scale.x;
    float norm_xyz = std::fma(qx, qx, qy * qy);
    float dot = std::fma(qx, px, py * qy);
    norm_xyz = std::fma(qz, qz, norm_xyz);
    const float cross_y = std::fma(qz, px, -(pz * qx));
    dot = std::fma(qz, pz, dot);
    const float factor = std::fma(qw, qw, -norm_xyz);
    const float cross_x = std::fma(qy, pz, -(py * qz));
    const float twice_w = qw + qw;
    const float twice_dot = dot + dot;
    const float y1 = std::fma(qy, twice_dot, py * factor);
    const float x1 = std::fma(qx, twice_dot, px * factor);
    const float cross_z = std::fma(qx, py, -(px * qy));
    const float z1 = std::fma(qz, twice_dot, pz * factor);
    const float rotated_y = std::fma(cross_y, twice_w, y1);
    const float rotated_x = std::fma(cross_x, twice_w, x1);
    const float rotated_z = std::fma(cross_z, twice_w, z1);
    return {component.translation.x + rotated_x,
            component.translation.y + rotated_y,
            component.translation.z + rotated_z};
}

// sub_262230 returns a boolean in w0 (IDA's long double prototype is wrong).
// Every failure clears all 15 output vectors; partial results never escape.
inline bool read_bones(const MemoryReader& memory, Address mesh,
                       BonePositions& output) {
    output.fill(Vec3{});
    const auto descriptor = inspect_mesh(memory, mesh);
    if (!descriptor.bones_valid) return false;
    Transform40 component{};
    // Original uses its input mesh for this read, not descriptor.mesh.
    if (!read_transform(memory, mesh + kMeshTransformOffset, component) ||
        !valid_component_transform(component)) return false;
    BonePositions temporary{};
    for (std::size_t i = 0; i != kBoneIndices.size(); ++i) {
        Transform40 bone{};
        const Address address = descriptor.bone_data +
            kBoneStride * static_cast<Address>(kBoneIndices[i]);
        if (!read_transform(memory, address, bone) ||
            !detail::finite(bone.translation)) return false;
        temporary[i] = transform_bone_translation(component, bone.translation);
        if (!detail::finite(temporary[i])) return false;
    }
    output = temporary;
    return true;
}

}  // namespace coordinate_recovery::acquisition
