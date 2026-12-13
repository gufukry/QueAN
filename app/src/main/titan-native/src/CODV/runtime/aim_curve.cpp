#include "aim_curve.h"
#include "imgui_internal.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace titan::codv {
namespace {

// Neville's algorithm 的原地版本：把 y 数组当作 tableau，逐轮消掉一列。
// N 节点 -> N-1 阶多项式插值；数值稳定性优于逐项 Lagrange 展开。
// 输入 xs/ys 长度 = n；返回 x 处的插值。
float NevilleAt(const float* xs, const float* ys, int n, float x) {
    std::array<float, kAimCurveMaxNodes> p{};
    for (int i = 0; i < n; ++i) {
        p[static_cast<size_t>(i)] = ys[i];
    }
    for (int k = 1; k < n; ++k) {
        for (int i = 0; i < n - k; ++i) {
            const float xi = xs[i];
            const float xk = xs[i + k];
            const float denom = xk - xi;
            if (std::fabs(denom) < 1e-9f) {
                // 节点 x 重复 → Neville 分母为 0。Sanitize 会保证严格递增，
                // 但双保险：直接取邻居平均，避免 NaN 传播。
                p[static_cast<size_t>(i)] =
                    0.5f * (p[static_cast<size_t>(i)] + p[static_cast<size_t>(i + 1)]);
                continue;
            }
            const float w1 = (xk - x) / denom;
            const float w2 = (x - xi) / denom;
            p[static_cast<size_t>(i)] =
                w1 * p[static_cast<size_t>(i)] + w2 * p[static_cast<size_t>(i + 1)];
        }
    }
    return p[0];
}

}  // namespace

void SanitizeAimCurve(AimResponseCurve& curve) {
    const AimResponseCurve defaults;
    for (size_t i = 0; i < curve.bezier_handles.size(); ++i) {
        float& value = curve.bezier_handles[i];
        value = std::isfinite(value) ? std::clamp(value, 0.0f, 1.0f) : defaults.bezier_handles[i];
    }
    curve.node_count = std::clamp(curve.node_count, 2, kAimCurveMaxNodes);
    curve.order = std::clamp(curve.order, 1, 5);

    // 排序 + 值 clamp。用键-值配对稳定排序，避免 nodes_x/nodes_y 错位。
    struct Node {
        float x;
        float y;
    };
    std::array<Node, kAimCurveMaxNodes> tmp{};
    for (int i = 0; i < curve.node_count; ++i) {
        float x = std::isfinite(curve.nodes_x[i]) ? curve.nodes_x[i] : 0.0f;
        float y = std::isfinite(curve.nodes_y[i]) ? curve.nodes_y[i] : 0.0f;
        tmp[static_cast<size_t>(i)] = {std::clamp(x, 0.0f, 1.0f),
                                        std::clamp(y, 0.0f, 1.0f)};
    }
    std::sort(tmp.begin(), tmp.begin() + curve.node_count,
              [](const Node& a, const Node& b) { return a.x < b.x; });

    // 强制首末端点：x[0]=0，x[N-1]=1。y 保留用户设定值，不动。
    tmp[0].x = 0.0f;
    tmp[static_cast<size_t>(curve.node_count - 1)].x = 1.0f;

    // 相邻 x 完全相同时向后微推（≥1e-4 保证 Neville 分母不炸）。
    constexpr float separation = 1e-4f;
    for (int i = 1; i < curve.node_count - 1; ++i) {
        const float hi = 1.0f - separation * (curve.node_count - 1 - i);
        const float lo = std::min(tmp[static_cast<size_t>(i - 1)].x + separation, hi);
        tmp[static_cast<size_t>(i)].x = std::clamp(tmp[static_cast<size_t>(i)].x,
            lo, hi);
    }

    for (int i = 0; i < curve.node_count; ++i) {
        curve.nodes_x[i] = tmp[static_cast<size_t>(i)].x;
        curve.nodes_y[i] = tmp[static_cast<size_t>(i)].y;
    }
    // 未使用的槽清零，避免 UI 显示脏数据。
    for (int i = curve.node_count; i < kAimCurveMaxNodes; ++i) {
        curve.nodes_x[i] = 0.0f;
        curve.nodes_y[i] = 0.0f;
    }
}

float EvaluateAimCurve(const AimResponseCurve& curve, float t) {
    if (!std::isfinite(t)) {
        return 0.0f;
    }
    t = std::clamp(t, 0.0f, 1.0f);
    if (curve.bezier) {
        if (t == 0.0f || t == 1.0f) return t;
        const auto& h = curve.bezier_handles;
        const ImVec2 p1(h[0], h[1]), p2(h[2], h[3]);
        float lo = 0.0f, hi = 1.0f;
        // x is monotone for control handles in [0,1]. Invert x, then evaluate y.
        // Use the same bundled Dear ImGui cubic evaluator as the preview.
        for (int i = 0; i < 24; ++i) {
            const float u = (lo + hi) * 0.5f;
            if (ImBezierCubicCalc(ImVec2(0, 0), p1, p2, ImVec2(1, 1), u).x < t) lo = u;
            else hi = u;
        }
        return std::clamp(ImBezierCubicCalc(ImVec2(0, 0), p1, p2, ImVec2(1, 1), (lo + hi) * 0.5f).y, 0.0f, 1.0f);
    }

    const int n = std::clamp(curve.node_count, 1, kAimCurveMaxNodes);
    if (n == 1) {
        return std::clamp(curve.nodes_y[0], 0.0f, 1.0f);
    }

    // 度数 = min(order, node_count - 1)。order=1 → 分段线性；否则用局部
    // Neville 插值窗口 = degree+1 个最近节点。全局 Lagrange 度数太高会 Runge
    // 振荡，用滑动窗口的局部插值把振荡限制在窗口内。
    const int degree = std::clamp(curve.order, 1, n - 1);
    const int window = degree + 1;  // 用几个节点参与本次插值

    // 找 t 所在的段：last i where nodes_x[i] <= t
    int seg = 0;
    for (int i = 1; i < n; ++i) {
        if (curve.nodes_x[i] <= t) {
            seg = i;
        } else {
            break;
        }
    }
    // window 起点：让窗口中心尽量落在 seg 上，两端不越界
    int start = seg - (window - 1) / 2;
    start = std::clamp(start, 0, n - window);
    const int end = start + window;

    float y = NevilleAt(curve.nodes_x + start,
                        curve.nodes_y + start,
                        end - start,
                        t);
    return std::clamp(y, 0.0f, 1.0f);
}

}  // namespace titan::codv
