#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "px_filter.h"

namespace px_dynamic_policy {
// Distances are UE centimeters. A thin wall is not a fragment: test its longest
// axis, not volume/minimum thickness. Avoid fingerprint-dependent admission.
inline bool ValidBounds(float x, float y, float z) {
    const float longest = std::max({x, y, z});
    return std::isfinite(x) && std::isfinite(y) && std::isfinite(z) &&
           x >= 0 && y >= 0 && z >= 0 && longest >= 40.f && longest <= 20000.f;
}
inline bool BlocksSight(uint8_t flags, uint32_t blocks, uint32_t channel) {
    return px_filter::IsSceneQueryShape(flags) && !px_filter::IsTriggerShape(flags) &&
           px_filter::IsLineOfSightOccluder(blocks) && channel != px_filter::ECC_Pawn;
}
inline int MembershipInterval(int base, bool changed, uint64_t stable_ms) {
    base = std::clamp(base, 1, 1000);
    if (changed) return std::clamp(base / 2, 33, 50);
    if (stable_ms < 1000) return std::clamp(base, 80, 125);
    return std::clamp(base * 2, 200, 250);
}
// Even while membership is idle, inexpensive pose/timestamp polling continues.
inline int PoseInterval(int base) { return std::clamp(base / 2, 33, 50); }
inline bool InsideRadius(float distance, float bound_radius, float radius, bool retained) {
    const float margin = retained ? std::max(1000.f, radius * .15f) : 0.f;
    return distance <= radius + bound_radius + margin;
}
} // namespace px_dynamic_policy
