#include "aim_gate.h"

#include "../game/game_state.h"  // GameState::NowMs()

#include <algorithm>
#include <cmath>

namespace titan::codv {

bool IsScopedForAim(const FSelfData& self) {
    // FOV 兜底不能删(见 feedback_aim_state_strict_equals_is_wrong): CurCameraStatus
    // 这一条读失败/驱动抖动时 bAiming 会假性为 false, 开镜档就整档失效。开镜时 FOV
    // 会被压到 60 以下(默认 103), 所以这是一个独立可信的 ADS 证据。
    const bool fov_scoped = std::isfinite(self.Fov) && self.Fov > 1.0f && self.Fov < 60.0f;
    return self.bAiming || fov_scoped;
}

bool AimTriggerUsesFiring(EAimTriggerMode trigger) {
    return trigger == EAimTriggerMode::FireOnly ||
           trigger == EAimTriggerMode::CrouchAndFire ||
           trigger == EAimTriggerMode::CrouchOrFire;
}

bool ShouldStartAim(EAimTriggerMode trigger,
                    bool scoped,
                    bool crouched,
                    bool aim_fire_gate) {
    const bool firing = aim_fire_gate;
    // 逐档对齐 ZEN AimBot switch @0x4f93a0(取值语义见 EAimTriggerMode 的注释)。
    switch (trigger) {
        case EAimTriggerMode::FireOnly:      return firing;
        // ZEN loc_4F96C8 的 W8 是旧目标版本的技能道具兜底，不是开火闸门。
        // 当前 SDK 没有可靠的同源字段，因此普通武器保持纯开镜语义。
        case EAimTriggerMode::ScopeOnly:     return scoped;
        case EAimTriggerMode::Force:         return true;
        case EAimTriggerMode::CrouchOnly:    return crouched;
        case EAimTriggerMode::CrouchAndFire: return crouched && firing;
        case EAimTriggerMode::CrouchOrFire:  return crouched || firing;
        // ZEN 的 default 分支 var_C3C 保持 0, 同为 fail-closed。
        default:                             return false;
    }
}

bool ShouldStartAim(EAimTriggerMode trigger,
                    const FSelfData& self,
                    bool aim_fire_gate) {
    return ShouldStartAim(trigger,
                          IsScopedForAim(self),
                          self.bIsCrouched,
                          aim_fire_gate);
}

bool DriverTouchReady(const titan::driver::KernelDriverBackendStatus& status) {
    return status.touch_ready && !status.system_touch_active;
}

bool WriteTouchReady(const titan::driver::KernelDriverBackendStatus& status) {
    return status.touch_ready &&
           status.system_touch_active &&
           !titan::driver::KernelDriverRequiresDedicatedTouch(status.selected);
}

bool AnyTouchReady(const titan::driver::KernelDriverBackendStatus& status) {
    return DriverTouchReady(status) || WriteTouchReady(status);
}

bool TouchPathReadyForMode(EInputChannelMode mode,
                           const titan::driver::KernelDriverBackendStatus& status) {
    switch (mode) {
        case EInputChannelMode::Auto:
            return !status.gyro_ready && AnyTouchReady(status);
        case EInputChannelMode::DriverTouch:
            return DriverTouchReady(status);
        case EInputChannelMode::WriteTouch:
            return WriteTouchReady(status);
        case EInputChannelMode::Both:
            return AnyTouchReady(status);
        case EInputChannelMode::Disabled:
        case EInputChannelMode::Gyro:
        default:
            return false;
    }
}

bool TouchPathReadyForTrigger(EInputChannelMode mode,
                              const titan::driver::KernelDriverBackendStatus& status) {
    // Trigger taps are backend-agnostic. KernelDriverTouchDown/Up already
    // dispatches to the active driver or evdev backend, including fallback.
    switch (mode) {
        case EInputChannelMode::Auto:
        case EInputChannelMode::Both:
        case EInputChannelMode::DriverTouch:
        case EInputChannelMode::WriteTouch:
            return AnyTouchReady(status);
        case EInputChannelMode::Disabled:
        case EInputChannelMode::Gyro:
        default:
            return false;
    }
}

AimGateDecision ComputeAimGate(const CheatConfig& cfg,
                                const FSelfData& self,
                                const AimWeaponCheats& aim,
                                const RecoilWeaponCheats& recoil,
                                bool has_target,
                                bool magnetic_aim_fallback,
                                bool ultimate_aim_fallback,
                                uint64_t firing_elapsed_ms) {
    AimGateDecision gate{};
    gate.has_target = has_target;
    gate.effective_firing = self.bFiring;
    gate.magnetic_aim_fallback = magnetic_aim_fallback;
    gate.ultimate_aim_fallback = ultimate_aim_fallback;
    // magnetic_aim_fallback 传入的是 **磁扳机开关配置**(trigger.magnetic_trigger，bool)，
    // 不是"磁扳机当前正在下发触摸"的运行时事件。历史上无条件把它 OR 进 aim_fire_gate 会
    // 让 FireOnly/CrouchAndFire/CrouchOrFire 三档退化成"持续锁定"——用户明确选了"看开火
    // 信号"的模式却因为磁扳机开关是开的，aim_fire_gate 永远 true，effective_firing 完全
    // 失效。真实的磁扳机会通过 RunTrigger → 触摸按下 → 游戏内 self.bFiring 拉高，effective
    // _firing 自然会反映；这里绕道 fallback 是双重伪造，纯属 bug。
    //
    // 只在 aim_trigger 不看开火信号的档位(Force/ScopeOnly/CrouchOnly)保留 fallback：
    //   - Force: 一直锁，fallback 无副作用。
    //   - ScopeOnly: 只看开镜，fallback 无副作用(不会把非开镜拉成开镜)。
    //   - CrouchOnly: 只看蹲下，fallback 无副作用。
    // 保留 gate.magnetic_aim_fallback 字段本身供状态面板展示，不动语义。
    const bool magnetic_fallback_active =
        gate.magnetic_aim_fallback && !AimTriggerUsesFiring(aim.aim_trigger);
    gate.aim_fire_gate = gate.effective_firing ||
                         magnetic_fallback_active ||
                         gate.ultimate_aim_fallback;
    gate.aim_trigger_allow = ShouldStartAim(aim.aim_trigger, self, gate.aim_fire_gate);
    // Zenith ScopeOnly is ADS || ultimate fallback. CrouchOnly intentionally
    // remains crouch-only; the combined modes consume aim_fire_gate above.
    if (aim.aim_trigger == EAimTriggerMode::ScopeOnly &&
        gate.ultimate_aim_fallback) {
        gate.aim_trigger_allow = true;
    }
    gate.aim_target_effective = has_target && gate.aim_trigger_allow;
    gate.firing_elapsed_ms = firing_elapsed_ms;

    const auto backend_status = titan::driver::GetKernelDriverBackendStatus();

    // 陀螺力闸门只看两件事:cfg.gyro.enabled(已折叠 master aim + kernel_gyro +
    // InputModeAllowsGyro(cfg.input.aim),见 runtime_config.cpp 的 gyro.enabled 推导)与
    // 驱动是否就绪。旧实现另外用 aim.output_channel 和输入 mode
    // 重复推导同一个 cfg.input.aim 事实——多份拷贝任一 desync 就静默掐死陀螺(天堂读不到
    // 武器 id 时尤其致命)。对齐 ZEN:group/master enabled && driver_ready && trigger_allow,
    // 不引入"每组 output channel"闸门。per-group output_channel 字段已彻底删除(陀螺 vs 触摸
    // 由 gyro/touch.enabled + 驱动后端决定,对齐 ZEN 的全局 driver_mode)。
    const bool gyro_driver_ready = backend_status.gyro_ready;
    gate.gyro_output_enabled = cfg.gyro.enabled && gyro_driver_ready;
    gate.gyro_aim_path_open = cfg.gyro.enabled &&
                               gyro_driver_ready &&
                               gate.aim_trigger_allow;
    gate.gyro_recoil_path_base =
        cfg.gyro.recoil_control &&
        recoil.enabled &&
        // cfg.gyro.recoil_control 已折叠 InputModeAllowsGyro(input.recoil)，这里不再重复
        // 输入 mode 已在配置层折叠，这里只看驱动是否就绪。
        backend_status.gyro_ready;

    // 触摸对称去掉冗余的 output_channel 守卫,但保留 TouchPathReadyForMode:它承载真实的
    // 后端选择(DriverTouch vs WriteTouch vs Auto),不是 cfg.input.aim 的冗余拷贝。
    gate.touch_output_enabled =
        cfg.touch.enabled &&
        TouchPathReadyForMode(cfg.input.aim, backend_status);
    gate.touch_aim_path_open = cfg.touch.enabled &&
                                gate.touch_output_enabled &&
                                gate.aim_trigger_allow;
    gate.touch_recoil_path_base =
        // 不能 AND cfg.touch.enabled：它派生自 input.AIM 通道，会让"陀螺瞄准 + 触摸压枪"
        // 混合配置下触摸压枪永久静默失效。recoil 路只认 recoil 通道，对齐上面的 gyro 兄弟。
        cfg.touch.recoil_control &&
        recoil.enabled &&
        TouchPathReadyForMode(cfg.input.recoil, backend_status);
    return gate;
}

void ApplyAimSwitchDelay(const AimWeaponCheats& aim,
                         const AimDecision& decision,
                         AimSwitchDelayState& switch_state,
                         AimGateDecision& gate) {
    if (!decision.has_target || decision.target_key == 0 || !gate.aim_trigger_allow) {
        switch_state.last_target_key = 0;
        switch_state.started_ms = 0;
        gate.aim_switch_delay_active = false;
        gate.aim_target_effective = false;
        return;
    }

    const float delay_ms = std::clamp(aim.switch_delay_ms, 0.0f, 5000.0f);
    if (delay_ms <= 0.0f) {
        switch_state.last_target_key = decision.target_key;
        switch_state.started_ms = 0;
        gate.aim_switch_delay_active = false;
        return;
    }

    const uint64_t now = GameState::NowMs();
    if (switch_state.last_target_key != 0 &&
        switch_state.last_target_key != decision.target_key) {
        switch_state.started_ms = now;
    }
    switch_state.last_target_key = decision.target_key;

    if (switch_state.started_ms != 0) {
        const uint64_t elapsed = now >= switch_state.started_ms
            ? now - switch_state.started_ms
            : 0;
        if (elapsed < static_cast<uint64_t>(delay_ms)) {
            gate.aim_switch_delay_active = true;
            gate.aim_target_effective = false;
            return;
        }
        switch_state.started_ms = 0;
    }
    gate.aim_switch_delay_active = false;
}

} // namespace titan::codv
