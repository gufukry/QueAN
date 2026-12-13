#pragma once

#include <algorithm>
#include <cmath>

namespace titan::codv {

struct PlayerBoxBounds {
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
};

inline bool BuildPlayerBoxBounds(float center_x,
                                 float raw_top,
                                 float raw_bottom,
                                 PlayerBoxBounds& out) {
    if (!std::isfinite(center_x) || !std::isfinite(raw_top) ||
        !std::isfinite(raw_bottom)) {
        return false;
    }

    float raw_height = raw_bottom - raw_top;
    if (raw_height < 1.0f) {
        raw_height = 1.0f;
        raw_top = raw_bottom - raw_height;
    }

    constexpr float kTopPaddingRatio = 0.12f;
    constexpr float kBottomPaddingRatio = 0.03f;
    out.top = raw_top - raw_height * kTopPaddingRatio;
    out.bottom = raw_bottom + raw_height * kBottomPaddingRatio;

    const float padded_height = out.bottom - out.top;
    const float width = std::max(1.0f, padded_height * 0.5f);
    out.left = center_x - width * 0.5f;
    out.right = center_x + width * 0.5f;
    return std::isfinite(out.left) && std::isfinite(out.top) &&
           std::isfinite(out.right) && std::isfinite(out.bottom);
}

} // namespace titan::codv
