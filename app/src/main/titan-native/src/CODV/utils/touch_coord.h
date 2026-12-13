#pragma once

// 触屏坐标统一工具。
// 260626: 之前 control_runtime.cpp 与 Android_draw/draw_Gui.cpp 各自维护一份
// NormalizeTouchPortraitCoord (前者用 std::max/std::clamp, 后者用 ImMax/ImClamp,
// 行为完全一致), 抽到这里统一管理, 避免后续两端漂移。
//
// 设计:
//   value      = 用户配置的触屏坐标值(可能是 design 坐标也可能已是 runtime 坐标);
//   runtime_dim = 当前屏幕该方向像素数;
//   design_dim = 配置文件里假设的设计稿尺寸(竖屏 X 用 3000, Y 用 4000);
//
// 行为:
//   - NaN/Inf → 居中;
//   - 超过 runtime 但落在合理倍数 design 内 → 按比例缩到 runtime;
//   - clamp 到 [0, runtime_dim - 1] 范围。

#include <algorithm>
#include <cmath>

namespace titan::codv {

inline float NormalizeTouchPortraitCoord(float value, float runtime_dim, float design_dim)
{
    const float max_v = std::max(runtime_dim - 1.0f, 0.0f);
    if (!std::isfinite(value)) {
        return runtime_dim * 0.5f;
    }
    if (value > max_v && design_dim > max_v + 1.0f && value <= design_dim * 1.25f) {
        value = value / design_dim * max_v;
    }
    return std::clamp(value, 0.0f, max_v);
}

} // namespace titan::codv
