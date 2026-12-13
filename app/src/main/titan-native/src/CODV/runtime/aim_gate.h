#pragma once

// 自瞄闸门 / 武器分组路由模块。
//
// 从 control_runtime.cpp 抽出，作为单一职责的 gate 逻辑真源。历史上"陀螺不发力/
// 自瞄圈消失"反复复发，根因是同一个决策(cfg.input.aim / 驱动就绪)在多处被重复推导、
// 任一处 desync 就静默掐死陀螺。把闸门集中到这里，每个闸门的 fail-open / fail-closed
// 语义都在此显式记录，避免再散落到 2000+ 行的运行时文件里。
//
// 对照权威源 ZEN(anonx AimBot@0x4D7988):陀螺力闸门 = group.enabled && driver_ready
// && has_target;没有"每组 output channel"概念,陀螺 vs 触摸由下游激活的驱动后端决定。

#include "../game/types.h"                 // FSelfData, Vector3
#include "../state/cheat_state.h"          // 枚举 / CheatConfig / *Cheats / ResolveWeaponAimGroup
#include "Android_driver/kernel_driver.h"  // titan::driver::KernelDriverBackendStatus

#include <cstdint>

namespace titan::codv {

// 选目标阶段的输出。纯 POD,由 BuildFrameTargetEval 填充,ApplyAimSwitchDelay 消费。
struct AimDecision {
    bool has_target = false;
    float yaw_error = 0.0f;
    float pitch_error = 0.0f;
    float screen_x = 0.0f;
    float screen_y = 0.0f;
    uint64_t target_key = 0;
    int target_part = -1;
    uintptr_t target_actor_address = 0;
    uintptr_t target_actor_entry_address = 0;
    uint8_t target_skill_kind = 0;
    bool target_is_blind_eye = false;
    bool target_is_bomb_car = false;
    // raw_target_world = 未施加 predict-lead 的原始骨骼/目标点。2kHz 陀螺高频线程要用它
    // 在每一拍上用**现读**的目标速度重算前置量(见 ResolveGyroTargetWorld); 只发布已经
    // predict 过的 target_world 的话, 高频拍就是在 20~30 拍里重放同一个读取时刻算出来的
    // 陈旧点 —— 目标一横移就系统性拖在后面, 正是"硬锁会锁空气"。
    Vector3 raw_target_world{};
    Vector3 target_world{};
    // 目标原始 ComponentVelocity；参考实现直接用它计算 predict-lead。
    Vector3 target_velocity{};
    bool target_velocity_valid = false;
};

// 一帧的闸门决策快照。下游陀螺/触摸循环只读取此结构,不重新推导闸门。
struct AimGateDecision {
    bool has_target = false;
    bool effective_firing = false;
    bool magnetic_aim_fallback = false;
    bool ultimate_aim_fallback = false;
    bool aim_fire_gate = false;
    bool aim_trigger_allow = false;
    bool aim_target_effective = false;
    bool aim_switch_delay_active = false;
    uint64_t firing_elapsed_ms = 0;

    bool gyro_output_enabled = false;
    bool gyro_aim_path_open = false;
    bool gyro_recoil_path_base = false;

    bool touch_output_enabled = false;
    bool touch_aim_path_open = false;
    bool touch_recoil_path_base = false;
};

// 切枪/切目标延迟的最小可变状态。由调用方(ControlState)持有并按引用传入,
// 使闸门函数保持无隐藏全局、可测试;reset 仍在 ControlState 单点清零。
struct AimSwitchDelayState {
    uint64_t last_target_key = 0;
    uint64_t started_ms = 0;
};

bool IsScopedForAim(const FSelfData& self);
bool AimTriggerUsesFiring(EAimTriggerMode trigger);
bool ShouldStartAim(EAimTriggerMode trigger,
                    bool scoped,
                    bool crouched,
                    bool aim_fire_gate);
bool ShouldStartAim(EAimTriggerMode trigger, const FSelfData& self, bool aim_fire_gate);

bool DriverTouchReady(const titan::driver::KernelDriverBackendStatus& status);
bool WriteTouchReady(const titan::driver::KernelDriverBackendStatus& status);
bool AnyTouchReady(const titan::driver::KernelDriverBackendStatus& status);
bool TouchPathReadyForMode(EInputChannelMode mode,
                           const titan::driver::KernelDriverBackendStatus& status);
// 扳机专用。与 TouchPathReadyForMode 的唯一差别在 Auto:自瞄/压枪的 Auto 含
// "陀螺就绪就别再走触摸"(同一个瞄准量走两条路会双份注入),但扳机是点开火键,
// 陀螺根本按不了按键,拿 gyro_ready 去关扳机纯属误伤——开着陀螺自瞄的用户
// (本作绝大多数)选了 Auto 就永远点不出一发,而且只有 logcat 有 WARN。
// SoftRemapInputChannel 里"扳机不走陀螺仪"是同一条口径,这里补齐运行态那半。
bool TouchPathReadyForTrigger(EInputChannelMode mode,
                              const titan::driver::KernelDriverBackendStatus& status);

// 建帧武器分组路由已移入 cheat_state 的 ResolveFrameAimGroup(与 ClassifyHeldWeapon 同处,
// 使所有 weapon→group 策略单点集中)。此处不再重复解析。

AimGateDecision ComputeAimGate(const CheatConfig& cfg,
                               const FSelfData& self,
                               const AimWeaponCheats& aim,
                               const RecoilWeaponCheats& recoil,
                               bool has_target,
                               bool magnetic_aim_fallback,
                               bool ultimate_aim_fallback,
                               uint64_t firing_elapsed_ms);

void ApplyAimSwitchDelay(const AimWeaponCheats& aim,
                         const AimDecision& decision,
                         AimSwitchDelayState& switch_state,
                         AimGateDecision& gate);

} // namespace titan::codv
