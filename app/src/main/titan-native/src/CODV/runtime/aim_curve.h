#pragma once

// 自瞄响应曲线求值。数据结构见 cheat_state.h::AimResponseCurve。
//
// 语义：t = length_px / cap_px（当前误差占允许 cap 的比例），Curve(t) 是增益
//       系数(0..1)，控制运行时 raw_x/raw_y 的缩放。t 会先 clamp 到 [0,1]。
// 默认线性曲线 y=x 时等价原硬 cap 行为(scale = min(1, cap/length))。
//
// 实现细节：
// - node_count=1 → 常数（永远返回 nodes_y[0]）
// - node_count>=2 → 按 x 排序后 Lagrange 插值，度数 = min(order, node_count-1)
// - 度数 >= 4 时可能 Runge 振荡；输出 clamp 到 [0,1] 兜住
// - enabled=false 时**不应**调本函数，由调用方走原线性路径

#include "../state/cheat_state.h"

namespace titan::codv {

// 归一化曲线求值。t 允许任意 finite 值，内部会 clamp 到 [0,1]。返回 [0,1]。
float EvaluateAimCurve(const AimResponseCurve& curve, float t);

// 检查+修复(in-place)：node_count 夹到 [2, kAimCurveMaxNodes]，
// order 夹到 [1, 5]，节点按 x 升序排列，端点强制为 x=0/x=1，所有值 clamp 到 [0,1]。
// UI 保存前/JSON 读入后调一次，避免非法状态被 Evaluate 撞上。
void SanitizeAimCurve(AimResponseCurve& curve);

}  // namespace titan::codv
