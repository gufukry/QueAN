#pragma once

#include "../game/reader.h"
#include "../state/cheat_state.h"
#include "control_runtime_status.h"
#include "overlay_config_state.h"

namespace titan::codv {

void SetControlDisplayOrientation(int orientation);

// 参考实现把全局 360°开关放在独立的运行态字节里,不进每枪序列化的 AimConfig。
bool GetGlobalAimFullCircleEnabled();
void SetGlobalAimFullCircleEnabled(bool enabled);

void RunAimControls(BaseRW* drv,
                    const FDataReader& reader,
                    const CheatConfig& config,
                    float screen_w,
                    float screen_h);
// 260625 (\u4ee3\u7801\u51c0\u5316): \u539f\u6709 RunAimControls(const FReaderSnapshot&, ...) \u91cd\u8f7d\u5b9e\u9645\u4e0a\u88ab\u5e9f\u5f03,
// \u5728\u751f\u4ea7\u4ee3\u7801\u4e2d\u6ca1\u6709\u4efb\u4f55\u5916\u90e8\u8c03\u7528\u65b9 (\u53ea\u88ab\u540c\u6587\u4ef6\u5185\u7684\u53cc\u80de\u51fd\u6570\u4e92\u76f8\u5f15\u7528)\u3002
// \u6e32\u67d3\u7ebf\u7a0b\u4f7f\u7528 RefreshRenderCamera \u8c03\u6574\u76f8\u673a, \u81ea\u7784\u63a7\u5236\u4ecd\u8d70\u5168\u5c40\u552f\u4e00\u7684 reader \u8def\u5f84\u3002
// \u4e3a\u4e86\u51cf\u5c11 control_runtime.cpp \u4e2d \u00b7 4 \u5bf9 \u00b7 \u51e0\u767e\u884c\u91cd\u590d\u903b\u8f91, \u8be5\u91cd\u8f7d\u5df2\u79fb\u9664\u3002
// \u672a\u6765\u5982\u9700\u6062\u590d snapshot \u8def\u5f84, \u53ef\u91cd\u65b0 git revert \u672c\u6b21\u63d0\u4ea4\u3002
void ResetAimControls();

// 高频 gyro(对齐对方 ~2000Hz AimBot 线程)。aim/reader 线程发布目标快照；
// 所有陀螺后端每拍用 memory adapter 重读相机 POV 与目标速度，再重算误差。
// 避免驱动陀螺在 2kHz 下重复注入 reader 的旧误差。SetGyroHiFreqActive 启停时置位；
// 循环常转、从不无限期 park(对齐 ZEN _Z6AimBotPv @0x4f5208 的 CSEL 两档):
// active_last_tick 为真睡 500us,否则睡 50ms,期间可被发布/停机提前唤醒。
// 空闲拍照样跑帧复位,这正是"没有目标就自动归零"的机制 —— 不能改回 park,
// 否则最后一帧的持续注入量永远留在驱动侧(视角被拖到最上方一直转圈)。
void SetGyroHiFreqActive(bool running);
bool WaitForGyroHiFreqWork(bool active_last_tick);
bool RunGyroHiFreqTick(BaseRW* drv);

} // namespace titan::codv
