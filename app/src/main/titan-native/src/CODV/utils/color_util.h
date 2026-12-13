#pragma once

// 共享小工具: ImU32 颜色构造。
// 260626: 之前 codv_runtime.cpp 与 esp_projection.cpp 各自维护一份完全相同的
// RgbToU32(包含 std::clamp + IM_COL32),抽到这里统一管理。
//
// 选 inline 函数 + header-only 是因为:
//   - 函数体短,内联无副作用;
//   - 不引入额外 .cpp,避免在两个 NDK 模块的 link 顺序里多挂一个依赖。

#include "ImGui/imgui.h"

#include <algorithm>
#include <array>

namespace titan::codv {

inline ImU32 RgbToU32(const std::array<float, 3>& rgb, int alpha = 255)
{
    const int r = static_cast<int>(std::clamp(rgb[0], 0.0f, 1.0f) * 255.0f + 0.5f);
    const int g = static_cast<int>(std::clamp(rgb[1], 0.0f, 1.0f) * 255.0f + 0.5f);
    const int b = static_cast<int>(std::clamp(rgb[2], 0.0f, 1.0f) * 255.0f + 0.5f);
    return IM_COL32(r, g, b, std::clamp(alpha, 0, 255));
}

} // namespace titan::codv
