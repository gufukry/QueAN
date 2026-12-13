#pragma once
#include "coordinate_filter.hpp"

namespace coordinate_recovery::projection {
using Matrix = std::array<float, 16>;
struct Vec2 { float x{}, y{}; };

// 0x25C058: original returns the two floats in S0/S1.
inline Vec2 project_with_w(const Matrix& m, Vec3 p, float w,
                           float half_width, float half_height) {
    float x = std::fma(m[0], p.x, p.y * m[4]);
    float y = std::fma(m[1], p.x, p.y * m[5]);
    y = std::fma(m[9], p.z, y);
    x = std::fma(m[8], p.z, x);
    y = m[13] + y;
    x = m[12] + x;
    return {std::fma(x / w, half_width, half_width),
            std::fma((-y) / w, half_height, half_height)};
}
inline float clip_w(const Matrix& m, Vec3 p) {
    float w = std::fma(m[3], p.x, m[7] * p.y);
    w = std::fma(m[11], p.z, w);
    return w + m[15];
}
inline bool project(const Matrix& m, Vec3 p, float half_width,
                    float half_height, Vec2& output) {
    const float w = clip_w(m, p);
    if (!finite_binary32(w) || std::fabs(w) < 0.001f) return false;
    output = project_with_w(m, p, w, half_width, half_height);
    return finite_binary32(output.x) && finite_binary32(output.y);
}

struct ProjectedEntity {
    std::array<Vec2, kBoneCount> bones{};
    float clip_depth{};
    float center_x{}, foot_y{}, top_y{};
    float box_left{}, box_top{}, box_bottom{}, box_width{};
};
// Coordinate-related portion of 0x25D1AC. Drawing APIs are intentionally absent.
// Behind-camera points remain valid here: width>0 is a later drawing gate,
// whereas the original behind-enemy indicator may also consume negative depth.
inline bool project_entity(const Matrix& m, const EntityRecord& e,
                           float half_width, float half_height,
                           ProjectedEntity& out) {
    out = {};
    if (e.position_valid != 1 || e.bones_valid != 1 ||
        !finite_binary32(e.position.x) || !finite_binary32(e.position.y) ||
        !finite_binary32(e.position.z) || e.position.z < -50000.0f) return false;
    const float w = clip_w(m, e.position);
    if (!finite_binary32(w) || std::fabs(w) < 0.001f) return false;
    Vec3 foot = e.position, top = e.position;
    foot.z += -5.0f;
    top.z += 205.0f;
    const auto c = project_with_w(m, e.position, w, half_width, half_height);
    // The sample intentionally shares the unmodified actor's w for both Y's.
    const auto f = project_with_w(m, foot, w, half_width, half_height);
    const auto t = project_with_w(m, top, w, half_width, half_height);
    if (!finite_binary32(c.x) || !finite_binary32(f.y) ||
        !finite_binary32(t.y)) return false;
    for (std::size_t i = 0; i < kBoneCount; ++i) {
        Vec3 p = e.bones[i];
        p.z += i == 0 ? 7.0f : 0.0f;
        if (!project(m, p, half_width, half_height, out.bones[i])) return false;
    }
    out.clip_depth = w;
    out.center_x = c.x;
    out.foot_y = f.y;
    out.top_y = t.y;
    const float height = f.y - t.y;
    out.box_width = height * 0.5f;
    // 0x25D5F4..0x25D608: left uses separate FMUL/FADD; vertical
    // extents use fused FMSUB/FMADD. Preserve their rounding distinctions.
    out.box_left = c.x + height * -0.25f;
    out.box_top = std::fma(out.box_width, -1.1f, f.y);
    out.box_bottom = std::fma(out.box_width, 1.1f, f.y);
    return true;
}
} // namespace coordinate_recovery::projection
