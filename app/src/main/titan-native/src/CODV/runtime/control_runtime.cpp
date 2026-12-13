#include "control_runtime.h"

#include "Android_driver/kernel_driver.h"
#include "Android_touch/touch_transform.h"
#include "aim_bone_selector.h"
#include "aim_curve.h"
#include "aim_gate.h"
#include "anti_flash.h"
#include "../config/runtime_config.h"
#include "../game/aim/recoil_table.h"
#include "../game/game_state.h"
#include "../game/id_catalog.h"
#include "../game/item_catalog.h"
#include "../game/target_runtime_state.h"
#include "../game/physx_bridge/PhysxBridge.h"
#include "../game/visibility/visible_scene.h"
#include "../render/player_box_geometry.h"
#include "../utils/touch_coord.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>

#if defined(__ANDROID__)
#include <android/log.h>
#endif

namespace titan::codv {
namespace {

bool IsTrackedSkillActorBaseLive(BaseRW* drv,
                                 uintptr_t actor,
                                 uintptr_t actor_entry) {
    if (!drv ||
        !UE4::Offsets::Address::IsValid(actor) ||
        !UE4::Offsets::Address::IsValid(actor_entry)) {
        return false;
    }

    uintptr_t listed_actor = 0;
    if (!drv->readv(actor_entry + UE4::Offsets::UNetDriver::ActorPtrOffset,
                    &listed_actor, sizeof(listed_actor)) ||
        listed_actor != actor) {
        return false;
    }

    namespace AC = UE4::Offsets::AActor;
    constexpr size_t kFlagSpan = AC::ActorFlags65 - AC::bHidden + 1;
    uint8_t flags[kFlagSpan] = {};
    if (!drv->readv(actor + AC::bHidden, flags, sizeof(flags)) ||
        (flags[0] & AC::bHiddenMask) != 0 ||
        (flags[kFlagSpan - 1] & AC::bBeingDestroyedMask) != 0) {
        return false;
    }

    uintptr_t root = 0;
    if (!drv->readv(actor + AC::RootComponent, &root, sizeof(root)) ||
        !UE4::Offsets::Address::IsValid(root)) {
        return false;
    }

    Vector3 position{};
    if (!drv->readv(root + UE4::Offsets::USceneComponent::WorldLocation,
                    &position, sizeof(position)) ||
        !position.IsFinite() || position.IsZero()) {
        return false;
    }

    return true;
}

bool IsIsoBallActorLive(BaseRW* drv,
                        uintptr_t actor,
                        uintptr_t actor_entry) {
    if (!IsTrackedSkillActorBaseLive(drv, actor, actor_entry)) {
        return false;
    }
    uint8_t consumed = 0;
    if (!drv->readv(actor + UE4::Offsets::IsoBallActor::ConsumedSignal,
                    &consumed, sizeof(consumed)) ||
        (consumed & UE4::Offsets::IsoBallActor::ConsumedMask) != 0) {
        return false;
    }
    return true;
}

bool IsBlindEyeActorLive(BaseRW* drv,
                         uintptr_t actor,
                         uintptr_t actor_entry) {
    if (!IsTrackedSkillActorBaseLive(drv, actor, actor_entry)) {
        return false;
    }
    uint8_t active = 0;
    return drv->readv(actor + UE4::Offsets::BlindEyeActor::ActiveSignal,
                      &active, sizeof(active)) &&
           (active & UE4::Offsets::BlindEyeActor::ActiveMask) != 0;
}

bool IsBlindEyeItem(const FItemData& item) {
    constexpr const char* kClassName = "GAA_AGT_RE_C_BulletActor_C";
    return item.ClassName.find(kClassName) != std::string::npos ||
           item.ModelName.find(kClassName) != std::string::npos;
}

bool IsBombCarItem(const FItemData& item) {
    constexpr const char* kClassName = "BP_AGT_RA_C_Robot_v2_C";
    return item.ClassName.find(kClassName) != std::string::npos ||
           item.ModelName.find(kClassName) != std::string::npos;
}

bool IsBombCarActorLive(BaseRW* drv,
                        uintptr_t actor,
                        uintptr_t actor_entry) {
    if (!IsTrackedSkillActorBaseLive(drv, actor, actor_entry)) {
        return false;
    }
    uint8_t active = 0;
    return drv->readv(actor + UE4::Offsets::BombCarActor::ActiveSignal,
                      &active, sizeof(active)) &&
           (active & UE4::Offsets::BombCarActor::ActiveMask) != 0;
}

// 全局 360°自瞄开关。参考实现把它放在独立运行态字节里(不进每枪 AimConfig),
// 运行态有效值 = 本开关 || 当前枪组的 shotgun_full_circle。
std::atomic<bool> g_global_aim_full_circle{false};

enum class TriggerState : uint8_t {
    Idle = 0,
    Arm = 1,
    Fire = 2,
    Cooldown = 3,
};

// The 500us gyro loop must not copy CheatConfig (roughly 2KB) or FSelfData's
// weapon-name strings every tick. Keep only the scalar state consumed by
// RunGyro and the optional live-camera refresh.
struct GyroRuntimeConfig {
    GyroCheats gyro{};
    int gyro_sensitivity = 100;
    float global_aim_mult = 1.0f;
    WeaponSensCorrection weapon_sc{};
};

struct GyroSelfSnapshot {
    uintptr_t pawn_address = 0;
    uintptr_t controller_address = 0;
    Vector3 position{};
    Vector3 camera_location{};
    uintptr_t camera_manager_address = 0;
    float camera_yaw = 0.0f;
    float camera_pitch = 0.0f;
    float fov = 103.0f;
    bool aiming = false;
    bool crouched = false;
    bool camera_valid = false;
    bool recoil_correction_valid = false;
    float recoil_base0 = 0.0f;
    float recoil_base1 = 0.0f;
    int recoil_aiming_state = 0;
    int recoil_weapon_id = 0;
    float recoil_table_pitch = 0.0f;
    float recoil_table_yaw = 0.0f;
};

GyroRuntimeConfig MakeGyroRuntimeConfig(const CheatConfig& config) {
    GyroRuntimeConfig out{};
    out.gyro = config.gyro;
    out.gyro_sensitivity = config.aim_weapon.gyro_sensitivity;
    out.global_aim_mult = config.aim_weapon.global_aim_mult;
    out.weapon_sc = config.weapon_sc;
    return out;
}

GyroSelfSnapshot MakeGyroSelfSnapshot(const FSelfData& self) {
    GyroSelfSnapshot out{};
    out.pawn_address = self.PawnAddress;
    out.controller_address = self.ControllerAddress;
    out.position = self.Position;
    out.camera_location = self.CameraLocation;
    out.camera_manager_address = self.CameraManagerAddress;
    out.camera_yaw = self.CameraYaw;
    out.camera_pitch = self.CameraPitch;
    out.fov = self.Fov;
    out.aiming = self.bAiming;
    out.crouched = self.bIsCrouched;
    out.camera_valid = self.bCameraValid;
    out.recoil_correction_valid = self.bRecoilCorrectionValid;
    out.recoil_base0 = self.RecoilBase0;
    out.recoil_base1 = self.RecoilBase1;
    out.recoil_aiming_state = self.RecoilAimingState;
    out.recoil_weapon_id = self.RecoilWeaponId;
    out.recoil_table_pitch = self.RecoilTablePitch;
    out.recoil_table_yaw = self.RecoilTableYaw;
    return out;
}


float LookupWeaponSC(const WeaponSensCorrection& sc, int weapon_id) {
    switch (weapon_id) {
        case 10103: return sc.sc10103;
        case 10201: return sc.sc10201;
        case 10202: return sc.sc10202;
        case 10401: return sc.sc10401;
        case 10403: return sc.sc10403;
        case 10404: return sc.sc10404;
        case 10601: return sc.sc10601;
        case 10602: return sc.sc10602;
        case 10105: return sc.sc10105;
        case 10402: return sc.sc10402;
        default:    return 0.0f;
    }
}

// Populate the shared RecoilInputs struct from the gyro snapshot + weapon SC.
// Both angle-domain (ComputeRecoilAngleSetpoint) and pixel-domain (RunTouch
// via codv::aim::recoil::ComputeRecoilScreenOffset) call sites read from
// this so a new field / rename cannot silently drift between them.
::codv::aim::recoil::RecoilInputs MakeRecoilInputs(const WeaponSensCorrection& weapon_sc,
                                                    const GyroSelfSnapshot& self) {
    ::codv::aim::recoil::RecoilInputs in{};
    in.pawn = self.pawn_address;
    in.weapon_id = self.recoil_weapon_id;
    in.base0        = self.recoil_base0;
    in.base1        = self.recoil_base1;
    in.extra        = LookupWeaponSC(weapon_sc, self.recoil_weapon_id);
    in.aiming_state = self.recoil_aiming_state;
    return in;
}

::codv::aim::recoil::RecoilInputs MakeRecoilInputs(const WeaponSensCorrection& weapon_sc,
                                                    const FSelfData& self) {
    ::codv::aim::recoil::RecoilInputs in{};
    in.pawn = self.PawnAddress;
    in.weapon_id = self.RecoilWeaponId;
    in.base0        = self.RecoilBase0;
    in.base1        = self.RecoilBase1;
    in.extra        = LookupWeaponSC(weapon_sc, self.RecoilWeaponId);
    in.aiming_state = self.RecoilAimingState;
    return in;
}

// 自瞄判定中心 = 屏幕中心 + 弹道落点偏移。
// ZEN sub_4104B43C0 在候选循环**之前**就把两者加好了:
//   0x4104B48E8  BL sub_410465E3C            ; 算弹道偏移 → [SP,#arg_2C8]/+4
//   0x4104B48F8  LDR S8,[dword_410DC0574]    ; 屏幕中心 X
//   0x4104B4910  LDR S10,[dword_410DC0578]   ; 屏幕中心 Y
//   0x4104B4BA4  FADD S0, S10, S12           ; centerY + offY → [SP,#a62]
//   0x4104B4BB0  FADD S9,  S8,  S9           ; centerX + offX → [SP,#arg_174]
// 这两个槽位随后被 0x4104B5400 / 0x4104B543C / 0x4104B5610 读走做
// FSUB→FMUL→FSQRT 的半径比较 —— 也就是 FOV 圆门本身。所以偏移**进判定**,
// 不只是画圈好看。判定中心必须与 status.aim_circle_offset_* 同源,否则
// 圈画在一处、判定在另一处(弹道越远偏离越大,近距离看不出来)。
void ComputeAimCenter(const WeaponSensCorrection& weapon_sc,
                      const FSelfData& self,
                      float screen_w,
                      float screen_h,
                      float& out_center_x,
                      float& out_center_y) {
    out_center_x = screen_w * 0.5f;
    out_center_y = screen_h * 0.5f;
    if (!self.bValid || !self.bRecoilCorrectionValid) return;
    float off_x = 0.0f;
    float off_y = 0.0f;
    ::codv::aim::recoil::ComputeRecoilScreenOffset(
        MakeRecoilInputs(weapon_sc, self), true, false,
        self.Fov, screen_w * 0.5f, screen_h * 0.5f, off_x, off_y);
    if (std::isfinite(off_x)) out_center_x += off_x;
    if (std::isfinite(off_y)) out_center_y += off_y;
}

void ComputeRecoilAngleSetpoint(const GyroRuntimeConfig& cfg,
                                 const GyroSelfSnapshot& self,
                                 const RecoilWeaponCheats& /*recoil*/,
                                 float& out_yaw,
                                 float& out_pitch) {
    ::codv::aim::recoil::ComputeRecoilAngleOffset(
        MakeRecoilInputs(cfg.weapon_sc, self), out_yaw, out_pitch);
}

// RecoilStrength(WeaponAimConfig+0x30) 的运行态用法。ZEN _Z6AimBotPv 逐指令
// (IDA 实例 13339 Zenith_ida_importable_keep_symbols.so):
//   0x4FB048 LDRB W8,[cfg+0x29] / TBNZ #0        -> RecoilEnabled
//   0x4FB060 LDRB W8,[cfg+0x2A] / TBZ  #0        -> 武器 0x2777 的第二开关
//   0x4FB068 LDR  S0,[cfg+0x30] / FCMP #0 / B.LE -> RecoilStrength 仅当 >0 才继续
//   0x4FB0D8 LDR  S0,[cfg+0x2C] / FCVTZU         -> RecoilDelay(ms) 与 recoilStartTimeMs 比
//   0x4FB104 FSUB S13, S13, S0                   -> **瞄点世界 Z 减去 RecoilStrength**
// S13 在 0x4FB040 刚被 STR 进 lastAimCoord.2(瞄点 Z), FSUB 排在那条 STR 之后, 所以
// EMA 状态留的是原始点, 只有本帧输出用下压后的点。⇒ RecoilStrength 的量纲是**世界
// 单位**, 语义是"瞄点往下压多少", 不是任何角度/像素增益。见 ResolveAimPointRecoilDrop。
//
// 2026-08-04 订正: 上一版把 0x4FB068 那条 LDR 读成"RecoilStrength 参与角度换算",
// 于是拿它当 0..5× 增益去乘 RunGyro 里的弹道折进量。那条 LDR 后面紧跟的是
// FCMP S0,#0.0 / B.LE, 是**闸门**不是运算; 真正的运算是 0x4FB104 的 FSUB。
// 误用后果见 RunGyro 折进处的注释(稳态锁空气 + 收敛过程开火转不动)。
constexpr float kRecoilStrengthNeutral = 6.0f;
constexpr float kRecoilStrengthMax = 30.0f;

// 仅供 Titan 自有的"无目标压枪"用(陀螺 delta 支路 + 触摸 delta 支路)。ZEN 的 AimBot
// 输出块必须先锁到目标才会执行, 没有这条无目标支路, 所以那两处没有可对齐的参考实现,
// RecoilStrength 是它们唯一的强度旋钮 —— 这里保留归一化增益(6 = 1.0× 中性档)。
// **不要**把它用回 ZEN 1:1 的弹道折进(那里对方不乘任何系数)。
float RecoilStrengthScale(const RecoilWeaponCheats& recoil) {
    return std::clamp(recoil.strength, 0.0f, kRecoilStrengthMax) / kRecoilStrengthNeutral;
}

// ZEN 0x4FB048..0x4FB104 的三道闸门 + 取值, 1:1。返回"瞄点世界 Z 要下压多少世界单位",
// 0 = 不下压。施加点见 BuildFrameTargetEval(EMA/预判之后、投影与 atan2 之前)。
float ResolveAimPointRecoilDrop(const RecoilWeaponCheats& recoil,
                                bool firing,
                                uint64_t firing_elapsed_ms) {
    if (!recoil.enabled || !firing) return 0.0f;                    // 0x4FB048
    const float strength = std::clamp(recoil.strength, 0.0f, kRecoilStrengthMax);
    if (!(strength > 0.0f)) return 0.0f;                            // 0x4FB068
    const float delay_ms = std::max(0.0f, recoil.delay_ms);         // 0x4FB0D8
    if (firing_elapsed_ms < static_cast<uint64_t>(delay_ms)) return 0.0f;
    return strength;                                                // 0x4FB100/0x4FB104
}

struct ControlState {
    bool aim_touch_down = false;
    bool trigger_touch_down = false;
    float touch_x = 0.0f;
    float touch_y = 0.0f;
    float trigger_touch_x = 0.0f;
    float trigger_touch_y = 0.0f;
    float last_gyro_x = 0.0f;
    float last_gyro_y = 0.0f;
    bool firing_active = false;
    uint64_t firing_started_ms = 0;
    TriggerState trigger_state = TriggerState::Idle;
    uint64_t trigger_state_ms = 0;
    bool trigger_had_hit = false;
    uint64_t trigger_ads_stable_since_ms = 0;
    int trigger_ads_weapon_id = 0;
    uint32_t trigger_random_state = 0x4d595df4u;
    struct RecoilDeltaTracker {
        float last_x = 0.0f;
        float last_y = 0.0f;
        bool active_prev = false;
        int last_weapon_id = 0;

        void Update(float curr_x, float curr_y, int weapon_id, float& out_dx, float& out_dy) {
            const bool need_relatch = !active_prev || last_weapon_id != weapon_id;
            if (need_relatch) {
                last_x = curr_x;
                last_y = curr_y;
            }
            out_dx = curr_x - last_x;
            out_dy = curr_y - last_y;
            last_x = curr_x;
            last_y = curr_y;
            last_weapon_id = weapon_id;
            active_prev = true;
        }

        void Reset() {
            last_x = 0.0f;
            last_y = 0.0f;
            active_prev = false;
            last_weapon_id = 0;
        }
    };
    RecoilDeltaTracker gyro_recoil;
    RecoilDeltaTracker touch_recoil;
    float touch_aim_accum_x = 0.0f;
    float touch_aim_accum_y = 0.0f;
    float touch_aim_frac_x = 0.0f;
    float touch_aim_frac_y = 0.0f;
    uint64_t aim_target_key = 0;
    uint64_t touch_target_key = 0;
    uint64_t target_hold_last_valid_ms = 0;
    int aim_target_part = -1;
    int touch_target_part = -1;
    AimSwitchDelayState switch_delay{};
    uint64_t nearest_part_lock_target_key = 0;
    int nearest_part_lock = -1;
    uint64_t touch_recoil_started_ms = 0;
    int touch_recoil_delay_weapon_id = 0;
};

ControlState g_control{};
std::mutex g_control_mtx;
int g_display_orientation = 2;
constexpr int kAimTouchSlot = 7;
constexpr int kTriggerTouchSlot = 8;

// 陀螺输出模型 —— 严格照抄 ZEN _Z6AimBotPv @0x4f4f0c。
//
// KernelDriverGyro 是**持续注入量**:写下去的 (x,y) 会被载荷叠加到之后的每一个
// 陀螺 event 上, 直到被覆盖为止 (见 gyro_inject.h 的 axis_raw 语义)。
//
// ZEN 不靠"边沿检测再补一发零"来停 —— 它的默认态就是零:
//
//   loop:                                       ; 0x4f5200 起
//     usleep(active ? 500us : 50ms)             ; 0x4f5208 CSEL
//     aimcount = 0                              ; 0x4f5224 每拍清零
//     ...
//     if (gyroReleased == 1) {                  ; 0x4f618c 帧复位, 每条路径开头都有
//         gyro[0x18] = 0;                       ; STRB WZR  关激活标志
//         *(uint64*)gyro = 0;                   ; STR  XZR  x,y 两个 float 一次清
//         gyroReleased = 0;
//     }
//     if (有目标) {                             ; 0x4fb564-0x4fb574
//         gyro.x/y = ...; gyro[0x18] = 1; gyroReleased = 1;
//     }
//     if (gyroReleased || antiFlash*)           ; 0x4fb678-0x4fb698
//     else if (!gyroWrittenRelease)             ; 0x4fb86c
//
// 要点:
//  1. gyroReleased = "上一帧写过非零", 不是"待重试"。每帧**先按它把共享页复位成
//     零**, 有目标才把非零写回去。所以任何一帧不写 = 自动归零, 不存在"边沿丢了
//     就永久残留"。Titan 旧模型是反的(默认保持上次值, 靠边沿去写零), 边沿一旦
//     丢失(system gyro hook 掉线 / 1s 重试节流 / 驱动 fd 恢复中)驱动侧就一直持有
//     最后那一帧的注入量 —— 表现就是视角被拖到最上方一直转圈, 挪屏幕无法恢复,
//     只有重新锁上目标写入新值才被覆盖。
//  2. ZEN 清的是 enabled 标志 + 两个 float, **一起清**。载荷侧 `if (!enabled)
//     return;` 是快速出口, 比 axis==0 更强: 即使 axis 因写失败仍是旧值, 只要
//     enabled=0 载荷就整批不动。归零因此不依赖 axis 写成功。
//  3. gyroWrittenRelease 是"零已刷出"的**幂等**标记 —— 归零只刷一包, 不是重试
//     计数器。

// 上一拍是否写过非零(ZEN gyroReleased)。帧复位消费并清零。
bool g_gyro_released = false;
// 归零包是否已经刷出去(ZEN gyroWrittenRelease)。避免空闲期每拍重复刷同一包零。
bool g_gyro_written_release = false;

// 唯一的陀螺输出出口(ZEN 0x4fb564-0x4fb574: 写 axis + enabled=1 + gyroReleased=1)。
bool WriteGyroOutputLocked(float x, float y) {
    const bool ok = titan::driver::KernelDriverGyro(x, y);
    g_control.last_gyro_x = x;
    g_control.last_gyro_y = y;
    g_gyro_released = true;
    g_gyro_written_release = false;
    return ok;
}

// ZEN 先在本地包里清零(0x4F618C)，完成本拍计算后才在 0x4FB69C 或
// 0x4FB878 提交一次最终包。这里的 Begin 也只重置本地状态，不能先向驱动发送零，
// 否则连续锁定时每 500us 都会制造一个 enabled=0 的窗口并漏掉落在窗口内的传感器事件。
void BeginGyroFrameLocked() {
    g_gyro_released = false;
    g_control.last_gyro_x = 0.0f;
    g_control.last_gyro_y = 0.0f;
}

bool CommitGyroFrameLocked() {
    if (g_gyro_released) {
        return true;  // RunGyro/背闪已经提交了本拍唯一的非零包。
    }
    if (g_gyro_written_release) {
        return true;  // 零已在驱动侧, 幂等, 不重复打 ioctl。
    }
    // 只有后端确认 disabled+axis=0 已写出才置位。失败时保持 false，空闲循环
    // 下一拍继续重试；否则共享包会永久保留上一次 enabled=1 的非零轴，直到
    // 新目标出现并覆盖，表现为无目标时持续向地面转圈。
    g_gyro_written_release = titan::driver::KernelDriverGyroStop();
    return g_gyro_written_release;
}

// 同一个动作, 保留旧名字给停机/复位路径。
bool ZeroGyroOutputLocked() {
    BeginGyroFrameLocked();
    return CommitGyroFrameLocked();
}

float AnglePerPixel(float fov_deg, float screen_w) {
    const float safe_fov = std::isfinite(fov_deg) && fov_deg > 10.0f && fov_deg < 180.0f ? fov_deg : 103.0f;
    const float half_w = std::max(screen_w * 0.5f, 1.0f);
    const float angle_per_px = std::tan(safe_fov * 0.0087266f) * 57.29578f / half_w;
    return std::max(angle_per_px, 0.0001f);
}

float EffectiveTouchAimSize(const TouchCheats& touch) {
    const float size = std::isfinite(touch.touch_range) ? touch.touch_range : 200.0f;
    return std::clamp(size, 20.0f, 1000.0f);
}

void ClampTouchPointToSafeArea(float portrait_w, float portrait_h, float& x, float& y) {
    constexpr float kSafeMargin = 80.0f;
    if (portrait_w > kSafeMargin * 2.0f) {
        x = std::clamp(x, kSafeMargin, portrait_w - kSafeMargin);
    }
    if (portrait_h > kSafeMargin * 2.0f) {
        y = std::clamp(y, kSafeMargin, portrait_h - kSafeMargin);
    }
}

void ResolveTouchPointPortrait(const TouchCheats& touch,
                               float display_w,
                               float display_h,
                               float& out_x,
                               float& out_y) {
    const float portrait_w = std::max(1.0f, std::min(display_w, display_h));
    const float portrait_h = std::max(1.0f, std::max(display_w, display_h));
    out_x = NormalizeTouchPortraitCoord(touch.touch_x, portrait_w, 3000.0f);
    out_y = NormalizeTouchPortraitCoord(touch.touch_y, portrait_h, 4000.0f);
    ClampTouchPointToSafeArea(portrait_w, portrait_h, out_x, out_y);
}

void ResolveTouchPointDisplay(const TouchCheats& touch,
                               float display_w,
                               float display_h,
                               int orientation,
                               float& out_x,
                              float& out_y) {
    float px = 0.0f;
    float py = 0.0f;
    ResolveTouchPointPortrait(touch, display_w, display_h, px, py);
    const My_Vector2 display = TouchTransform::PortraitToDisplay(
        {px, py},
        TouchTransform::MakeScreenSize({display_w, display_h}),
        orientation);
    out_x = display.x;
    out_y = display.y;
}

void ResolveTriggerFirePointPortrait(const TriggerCheats& trigger,
                                     float display_w,
                                     float display_h,
                                     float& out_x,
                                     float& out_y) {
    const float portrait_w = std::max(1.0f, std::min(display_w, display_h));
    const float portrait_h = std::max(1.0f, std::max(display_w, display_h));
    out_x = NormalizeTouchPortraitCoord(trigger.fire_x, portrait_w, 3000.0f);
    out_y = NormalizeTouchPortraitCoord(trigger.fire_y, portrait_h, 4000.0f);
    ClampTouchPointToSafeArea(portrait_w, portrait_h, out_x, out_y);
}

bool ReleaseAimTouch() {
    if (!g_control.aim_touch_down) {
        return true;
    }
    if (!titan::driver::KernelDriverTouchUpSlot(kAimTouchSlot)) {
        // Keep the local state asserted so the next control tick retries the
        // teardown instead of losing ownership of a potentially held slot.
        return false;
    }
    g_control.aim_touch_down = false;
    return true;
}

bool ReleaseTriggerTouch() {
    if (!g_control.trigger_touch_down) {
        return true;
    }
    if (!titan::driver::KernelDriverTouchUpSlot(kTriggerTouchSlot)) {
        // A failed Up must remain observable; clearing this flag would make a
        // later frame believe slot 8 is free and permanently lose cleanup.
        return false;
    }
    g_control.trigger_touch_down = false;
    return true;
}

bool ReleaseAllTouch() {
    const bool aim_released = ReleaseAimTouch();
    const bool trigger_released = ReleaseTriggerTouch();
    return aim_released && trigger_released;
}

void ResetAimControlsLocked() {
    const bool aim_release_pending = !ReleaseAimTouch();
    const bool trigger_release_pending = !ReleaseTriggerTouch();
    ControlState reset{};
    // Preserve only failed teardown ownership across the logical reset. All
    // aiming/recoil/trigger state is otherwise intentionally discarded.
    reset.aim_touch_down = aim_release_pending;
    reset.trigger_touch_down = trigger_release_pending;
    // last_gyro_* 描述的是**驱动侧**当前持有的注入量, 不是本地状态机的一部分,
    // 原样带过来交给下面的 ZeroGyroOutputLocked 清。
    reset.last_gyro_x = g_control.last_gyro_x;
    reset.last_gyro_y = g_control.last_gyro_y;
    g_control = reset;
    ZeroGyroOutputLocked();
}

uint64_t MakeAimTargetKey(uint8_t kind, uint64_t id) {
    return (static_cast<uint64_t>(kind) << 56) | (id & 0x00FFFFFFFFFFFFFFULL);
}

// Zenith 1.23 uses the same pawn+0x450 signal for Nearest read/write hold
// (@0x4104B4E54 and @0x4104B9264), independently of physical firing.
bool NearestPartLockHold(const FSelfData& self) {
    return self.bFiring || self.bUltimateRouteSignal;
}

Vector3 ApplyReferencePrediction(const Vector3& raw_target,
                                 const Vector3& self_position,
                                 const Vector3& velocity,
                                 bool velocity_valid,
                                 float predict_multiplier) {
    if (!raw_target.IsFinite() || !velocity_valid || !velocity.IsFinite() ||
        !std::isfinite(predict_multiplier) || predict_multiplier <= 0.001f) {
        return raw_target;
    }
    const float flight_seconds = raw_target.Distance(self_position) / 100.0f / 500.0f;
    const Vector3 predicted = raw_target + velocity * (flight_seconds * predict_multiplier);
    return predicted.IsFinite() ? predicted : raw_target;
}

// 模板而非 std::function:唯一调用点(BuildFrameTargetEval)传的 [&] lambda 捕获 5 个
// 引用,超出 libc++ 的小对象缓冲 → 原来每个扳机候选、每拍一次堆分配。访问顺序、
// 掩码与回调内容不变。
template <typename VisitFn>
void VisitTriggerBones(const FCharacterData& cd,
                       const TriggerCheats& trigger,
                       VisitFn&& visit) {
    auto visit_slot = [&](int slot) {
        if (!cd.BonePositions.IsValid(slot)) return;
        const Vector3* point = cd.BonePositions.GetBonePtr(slot);
        if (point && point->IsFinite()) visit(point);
    };

    const int mask = SelectedTriggerBones(trigger);
    for (int slot = 0; slot < BoneSlotCount; ++slot) {
        if (mask & (1 << slot)) visit_slot(slot);
    }
}

struct TriggerDecision {
    bool hit = false;
    float screen_x = 0.0f;
    float screen_y = 0.0f;
    float distance_px = 0.0f;
    // UI 反馈用:离准星最近的那个目标当帧算出来的判定半径(像素)与它的实际距离。
    // 判定范围是按目标距离缩放的(ComputeTriggerRadiusPixels),不是固定大小的屏幕圈,
    // 所以只能取"当前正在评估的那个目标"的半径给 draw 层画示意圈。无目标时为 0。
    float radius_px = 0.0f;
    float nearest_distance_px = 0.0f;
};

// 持械分类(是枪 / 已知非自瞄近战 / 读不到)已统一到 cheat_state.cpp 的 ClassifyHeldWeapon,
// 对齐 ZEN AimBot 的单数字梯子。旧的 IsKnownNonAimHeldItemId 黑名单 + IsRuntimeGunWeaponId
// 白名单(与武器梯子逐 id 等价的冗余表)已删除,统一由 held.kind 派生。

bool BuildItemProbeFromNames(const std::string& actor_name,
                             const std::string& class_name,
                             FItemData& out) {
    ItemClassMatch item_match{};
    std::string matched_name = actor_name;
    if (matched_name.empty() ||
        !MatchItemClass(matched_name, item_match)) {
        matched_name = class_name;
        if (matched_name.empty() ||
            !MatchItemClass(matched_name, item_match)) {
            return false;
        }
    }

    out = {};
    out.ModelName = actor_name;
    out.ClassName = matched_name;
    out.DisplayName = item_match.display_name;
    out.Color = item_match.color;
    out.SkillKind = static_cast<uint8_t>(item_match.kind);
    out.SpikeStageCached = static_cast<uint8_t>(ComputeSpikeStage(out));
    return true;
}

bool ResolveHeldUltimateWeaponFromNames(const FSelfData& self,
                                        EWeaponAimGroup& out_group) {
    struct NamePair {
        const std::string& actor_name;
        const std::string& class_name;
    };
    const NamePair candidates[] = {
        {self.ShootWeaponActorName, self.ShootWeaponClassName},
        {self.WeaponActorName, self.WeaponClassName},
        {self.MeleeWeaponActorName, self.MeleeWeaponClassName},
    };
    for (const NamePair& candidate : candidates) {
        FItemData probe{};
        if (!BuildItemProbeFromNames(candidate.actor_name, candidate.class_name, probe)) {
            continue;
        }
        if (!IsAgentUltimateWeaponItem(probe)) {
            continue;
        }
        if (!ResolveAgentUltimateAimGroup(probe, out_group)) {
            continue;
        }
        return true;
    }
    return false;
}

bool ItemLooksHeldBySelf(const FItemData& item, const FSelfData& self) {
    return self.PawnAddress != 0 &&
           (item.InstigatorAddress == self.PawnAddress ||
            item.OwnerAddress == self.PawnAddress ||
            item.Owner2Address == self.PawnAddress);
}

bool ResolveHeldUltimateWeaponFromItems(const FDataReader& reader,
                                       const FSelfData& self,
                                       EWeaponAimGroup& out_group) {
    for (const auto& entry : reader.GetItems()) {
        const FItemData& item = entry.second;
        if (!IsAgentUltimateWeaponItem(item)) {
            continue;
        }
        if (!ItemLooksHeldBySelf(item, self)) {
            continue;
        }
        if (!ResolveAgentUltimateAimGroup(item, out_group)) {
            continue;
        }
        return true;
    }
    return false;
}

bool ResolveHeldUltimateWeaponMode(const FDataReader& reader,
                                   const FSelfData& self,
                                   EWeaponAimGroup& out_group) {
    // The pawn+0x450 heuristic is handled before this fallback so it can
    // override a still-valid normal WeaponID exactly like Zenith 1.23.
    if (ResolveHeldUltimateWeaponFromNames(self, out_group)) {
        return true;
    }
    return ResolveHeldUltimateWeaponFromItems(reader, self, out_group);
}

void DisableAimControlsForHeldItem(AimWeaponCheats& aim,
                                   TriggerCheats& trigger,
                                   RecoilWeaponCheats& recoil) {
    aim.enabled = false;
    aim.aim_destroyable_props = false;
    aim.aim_iso_ball = false;
    aim.aim_ultimate_item = false;
    aim.cover_no_aim = false;
    trigger.enabled = false;
    recoil.enabled = false;
}

// 参考实现 AimBot 的 LOS 探针:一次遍历同时给出「可不可见」和「第一根可见骨」。
// 第一根可见骨必须带出来 —— ZEN 0x4F6D14 `CSEL X8, 头, 该骨, EQ` 拿它当瞄点回退,
// 只判 covered 不带骨 = 丢掉整条回退路(见 ResolveAimPointByLos)。
struct TargetLosProbe {
    bool available = false;     // false = PhysX 掩体没开/场景没起来 → 调用方一律 fail-open
    bool has_geometry = false;  // 既无 Position 又无可测骨 → fail-open
    bool anchor_clear = false;  // ① 主锚点可见
    bool bone_clear = false;    // ③ 找到第一根可见骨(= ZEN W21)
    Vector3 clear_bone{};       // 那根可见骨的世界坐标
};

// LOS 起点。false = PhysX 掩体没开/场景没起来/自机没相机 → 调用方一律 fail-open。
bool ResolveLosOrigin(const CheatConfig& cfg, const FSelfData& self, Vector3& out_origin) {
    if (cfg.player.cover_render_mode != ECoverRenderMode::Physx ||
        !cfg.physx.enabled ||
        !cfg.physx.use_line_of_sight) {
        return false;  // PhysX cover 未启用 → 不做 cover 过滤
    }
    if (!::codv::visibility::SceneManager::Instance().IsReady()) {
        return false;  // anonx missing scene -> visible/fail-open.
    }
    // 起点用相机快照 (与骨骼同一时基, 见 feedback_physx_cover_camera_bone_time_skew)。
    out_origin = self.ViewOrigin.IsFinite() && !self.ViewOrigin.IsZero()
        ? self.ViewOrigin
        : (self.CameraLocation.IsFinite() && !self.CameraLocation.IsZero()
            ? self.CameraLocation
            : Vector3{});
    return out_origin.IsFinite() && !out_origin.IsZero();
}

// 单点 LOS。查询不可用/场景缺失一律按 clear 返回 (fail-open, 与 ZEN LineTraceSingle
// 缺场景指针即 return true 同语义)。
bool QueryLosClear(const Vector3& origin, const Vector3& target) {
    if (!target.IsFinite()) return false;
    bool blocked = false;
    if (!::codv::visibility::SceneManager::Instance().QueryBlocked(origin, target, &blocked)) {
        return true;
    }
    return !blocked;
}

template <typename CharacterT>
TargetLosProbe ProbeTargetLos(const CheatConfig& cfg,
                              const FSelfData& self,
                              const CharacterT& cd,
                              const Vector3& anchor,
                              bool anchor_valid) {
    TargetLosProbe probe{};
    Vector3 origin{};
    if (!ResolveLosOrigin(cfg, self, origin)) {
        return probe;
    }
    probe.available = true;

    // IDA 铁证 anonx_320000000.bin sub_4d7988 (AimBot) 0x4db4b0..0x4db774:
    //   ① fast-path 0x4db4d0 BL sub_48AD8C: 主锚点 (actor Position) 一次 LOS,
    //      TBZ W0,#0 → clear 直接跳 loc_4DB794 判可见。
    //   ② slow-path 0x4db4e0..0x4db68c: 从 actor+0x58 起以 12 字节步长构建
    //      up-to-15 骨列表 (CMP X28,#0xF), 跳过全零骨 (0x4db558..0x4db578)。
    //   ③ 0x4db690..0x4db750: 逐骨 dedup (0x4db6f8..0x4db728 骨==actor 位置
    //      即跳), per-bone BL sub_48AD8C @ 0x4db740, TBNZ W0,#0 → 任一 clear
    //      跳 loc_4DBC14 判可见。
    //   ④ 0x4db774: 全部 blocked → W20=0 covered。
    //
    // 之前"单点 cd.Position"是回归: 脚陷进地板/栏杆时假 covered,而 ESP 走
    // 头+盆双骨判蓝 (RenderQueryLineOfSight),造成"骨骼变蓝但自瞄不锁"。
    auto query_clear = [&](const Vector3& tgt) -> bool { return QueryLosClear(origin, tgt); };

    // ① 主锚点 fast-path (0x4db4d0)。
    const bool has_anchor = anchor_valid && anchor.IsFinite() && !anchor.IsZero();
    if (has_anchor && query_clear(anchor)) {
        probe.has_geometry = true;
        probe.anchor_clear = true;
        return probe;
    }

    // ② + ③ 15 骨 any-clear。全零骨 skip; 与主锚点重合骨 dedup。
    const auto& bones = cd.BonePositions;
    bool tested_any_bone = false;
    if (bones.bHasAny) {
        for (int i = 0; i < BoneSlotCount; ++i) {
            if (!bones.IsValid(i)) continue;
            const Vector3* p = bones.GetBonePtr(i);
            if (p == nullptr || !p->IsFinite() || p->IsZero()) continue;
            if (has_anchor && *p == anchor) continue;
            tested_any_bone = true;
            if (query_clear(*p)) {
                probe.has_geometry = true;
                probe.bone_clear = true;
                probe.clear_bone = *p;
                return probe;
            }
        }
    }

    // ④ 主锚点 + 全骨都 blocked → covered。
    // 完全无 Position 无骨 (上游 Ready() 应已拦截) → fail-open 不误杀。
    probe.has_geometry = has_anchor || tested_any_bone;
    return probe;
}

template <typename CharacterT>
bool IsTargetCoveredByPhysx(const CheatConfig& cfg,
                             const FSelfData& self,
                             const CharacterT& cd) {
    const bool has_position = cd.Position.IsFinite() && !cd.Position.IsZero();
    const TargetLosProbe probe = ProbeTargetLos(cfg, self, cd, cd.Position, has_position);
    if (!probe.available || !probe.has_geometry) {
        return false;  // 未启用/没几何 → fail-open,与原实现同语义
    }
    return !(probe.anchor_clear || probe.bone_clear);
}

// 参考实现 _Z6AimBotPv 0x4F6A20..0x4F6D28 的**瞄点定型**(不是可见性过滤):
//   ① 0x4F6A44 对 P(=按 AimPos 选好的点)打一次射线,可见 → 就用 P
//      (0x4F6A60 TBZ W0,#0 不跳 ⇒ W21=0 直落 loc_4F6D48)
//   ② P 被挡 → 0x4F6C78 起逐骨扫(跳全零骨/跳与 P 重合骨),0x4F6CEC 每根打一次射线,
//      0x4F6D04 命中**第一根**可见骨即 W21=1,随后
//        0x4F6D10 CMP AimPos,#4 / 0x4F6D14 CSEL X8, 记录+0x124(头), 该骨, EQ
//        ⇒ AimPos==4「强制头部」:瞄点拉回**头**(即原 P),头被挡也照锁
//        ⇒ 其它档(头/颈/胸/最近):瞄点**换成那根可见骨**,不再往挡住的部位上打
//   ③ 一根都不可见 → 0x4F6D28 W21=0,收尾闸门 0x4F6E14 `CSEL W8,WZR,W21,NE` 不豁免,
//      0x4F6E34 再打一次射线必失败 → loc_4F69F0 **丢掉这个目标**
// 这就是 ForceHead 与 Head 唯一的区别所在:没有 ② 这条回退,两档完全等价。
// 返回 false = 丢目标;needs_los=false(掩体过滤没开/PhysX 没起来) → 原样用 P。
// out_bone_fallback = ZEN 的 W21:**只有走了 ② 才置位**(P 直接可见时 0x4F6A64 明确
// `MOV W21,WZR`)。收尾闸门要用它,不能用"是不是 ForceHead"代替。
template <typename CharacterT>
bool ResolveAimPointByLos(const CheatConfig& cfg,
                          const FSelfData& self,
                          const CharacterT& cd,
                          bool needs_los,
                          EAimBone aim_bone,
                          int allowed_parts,
                          const Vector3& primary,
                          Vector3& out_world,
                          bool& out_bone_fallback) {
    out_world = primary;
    out_bone_fallback = false;
    if (!needs_los) {
        return true;
    }
    const TargetLosProbe probe = ProbeTargetLos(cfg, self, cd, primary, true);
    if (!probe.available || !probe.has_geometry) {
        return true;  // fail-open,与 IsTargetCoveredByPhysx 同语义
    }
    if (probe.anchor_clear) {
        return true;  // ① 0x4F6A64 MOV W21,WZR
    }
    if (aim_bone == EAimBone::ForceHead && probe.bone_clear) {
        out_bone_fallback = true;
        return true;
    }
    for (int part = 0; part < kAimPartCount; ++part) {
        if (!(allowed_parts & (1 << part))) continue;
        const AimPointSelection candidate = SelectAimPart(cd.BonePositions, part);
        if (!candidate.valid) continue;
        // Only this anchor is consumed; do not repeat the unused bone fallback.
        Vector3 origin{};
        if (ResolveLosOrigin(cfg, self, origin) &&
            candidate.world.IsFinite() && !candidate.world.IsZero() &&
            QueryLosClear(origin, candidate.world)) {
            out_world = candidate.world;
            out_bone_fallback = true;
            return true;
        }
    }
    return false; // Never fall back to a body part the user disabled.
}

// 参考实现收尾闸门 0x4F6E04..0x4F6E38(在**加完预判之后**、目标定案之前):
//   0x4F6E0C LDR W8,[cfg,#8]           ; AimPos
//   0x4F6E14 CSEL W8, WZR, W21, NE     ; W8 = (AimPos==4) ? W21 : 0
//   0x4F6E18 TBNZ W8,#0 → loc_4F6E3C   ; 置位才跳过复检
//   0x4F6E34 BL LineTraceSingle(相机, 预判后的瞄点)
//   0x4F6E38 TBZ W0,#0 → loc_4F69F0    ; 被挡 → 丢掉这个目标
// 豁免只在「强制头部 + 瞄点被强行拉回已知被挡的头」时成立 —— 那种情况下复检必然
// 假失败。其余所有档(含强制头部但 P 本来就可见)都要复检:预判把落点带进掩体
// (目标贴着墙角横向跑)时 ZEN 会丢目标, 不会对着墙开枪。
bool IsPredictedAimPointBlocked(const CheatConfig& cfg,
                                const FSelfData& self,
                                const Vector3& predicted) {
    Vector3 origin{};
    if (!ResolveLosOrigin(cfg, self, origin)) {
        return false;  // fail-open
    }
    return !QueryLosClear(origin, predicted);
}

AimWeaponCheats ScaleAimConfigForRuntime(const CheatConfig& /*config*/, AimWeaponCheats aim) {
    aim.aim_bone = SelectedAimBone(aim);
    if (SelectedAimParts(aim) == 0) aim.enabled = false;
    // AimSpeed UI 1~200;算法侧 floor 0.1。0/负值=未设置→出厂默认 40。
    if (!(aim.aim_speed > 0.001f)) {
        aim.aim_speed = 40.0f;
    } else {
        aim.aim_speed = std::clamp(aim.aim_speed, 0.1f, 200.0f);
    }
    aim.hip_radius = std::clamp(aim.hip_radius, 0.0f, 500.0f);
    aim.scope_radius = std::clamp(aim.scope_radius, 0.0f, 500.0f);
    aim.max_aim_distance = std::clamp(aim.max_aim_distance, 1.0f, 500.0f);
    aim.shotgun_max_dist = std::clamp(aim.shotgun_max_dist, 0.0f, 30.0f);
    aim.aim_target_priority = std::clamp(aim.aim_target_priority, 0, 1);
    aim.predict = std::clamp(aim.predict, 0.0f, 3.0f);
    aim.switch_delay_ms = std::clamp(aim.switch_delay_ms, 0.0f, 1000.0f);
    aim.target_dropout_grace_ms = std::clamp(aim.target_dropout_grace_ms, 0.0f, 500.0f);
    return aim;
}

AimWeaponCheats GetActiveAimConfigForGroup(const CheatConfig& config, EWeaponAimGroup group) {
    if (!config.aim_weapon.use_group_config) {
        return ScaleAimConfigForRuntime(config, AimWeaponConfigFromGyro(config.gyro));
    }
    return ScaleAimConfigForRuntime(config, GetAimGroupConfig(config, group));
}

TriggerCheats GetActiveTriggerConfigForGroup(const CheatConfig& config, EWeaponAimGroup group) {
    TriggerCheats out = config.trigger_weapon.use_group_config
        ? MergeTriggerConfigForGroup(config.trigger, GetTriggerGroupConfig(config, group)) : config.trigger;
    if (SelectedTriggerBones(out) == 0) out.enabled = false;
    return out;
}

// 360°自瞄的投影层:常规路径要求目标在相机前方,投影失败即出局;
// 360 路径对"在身后"的目标保留哨兵坐标(-1,-1)继续参与选目标,
// 这样背后的敌人不会因为投影失败被丢掉。
bool ResolveAimScreenPoint(const FSelfData& self,
                           const FCameraProjection& camera,
                           const Vector3& world,
                           bool full_circle,
                           float angle_per_px,
                           float screen_w,
                           float screen_h,
                           float center_x,
                           float center_y,
                           float& out_x,
                           float& out_y,
                           float& out_distance) {
    if (!world.IsFinite()) return false;
    if (camera.bValid) {
        const FWorldToScreenExResult projected =
            WorldToScreenCameraEx(world, camera, screen_w, screen_h, 0.0f);
        if (!projected.bFinite) return false;
        if (projected.bBehind) {
            if (!full_circle) return false;
            // 参考实现在 360 路径保留投影哨兵,不去合成一个屏幕外的 yaw/pitch 坐标。
            out_x = -1.0f;
            out_y = -1.0f;
        } else {
            out_x = projected.ScreenX;
            out_y = projected.ScreenY;
        }
    } else if (!ProjectWorldToScreenForGate(self, camera, world, angle_per_px,
                                           screen_w, screen_h, out_x, out_y)) {
        return false;
    }
    const float dx = out_x - center_x;
    const float dy = out_y - center_y;
    out_distance = std::sqrt(dx * dx + dy * dy);
    return std::isfinite(out_x) && std::isfinite(out_y) && std::isfinite(out_distance);
}

float ComputeTriggerRadiusPixels(const FSelfData& self,
                                 const FCameraProjection& camera,
                                 const FCharacterData& character,
                                 const TriggerCheats& trigger,
                                 float angle_per_px,
                                 float screen_w,
                                 float screen_h) {
    if (!character.HasValidPosition() || !character.Position.IsFinite()) {
        return 0.0f;
    }
    Vector3 upper = character.Position;
    upper.z += 50.0f;
    float base_x = 0.0f;
    float base_y = 0.0f;
    float upper_x = 0.0f;
    float upper_y = 0.0f;
    if (!ProjectWorldToScreenForGate(self, camera, character.Position, angle_per_px,
                                     screen_w, screen_h, base_x, base_y) ||
        !ProjectWorldToScreenForGate(self, camera, upper, angle_per_px,
                                     screen_w, screen_h, upper_x, upper_y)) {
        return 0.0f;
    }
    const float radius = std::fabs(base_y - upper_y) *
                         trigger.trigger_radius_percent * 0.01f;
    return std::isfinite(radius) && radius >= 0.0f ? radius : 0.0f;
}

// Keep aim-box gating identical to the ESP box: actor foot plus head bone
// (or the same 180-unit fallback), with width equal to half the projected
// height. This makes the interactive gate match what the user sees.
bool ComputeAimPlayerBox(const FCharacterData& character,
                         const FSelfData& self,
                         const FCameraProjection& camera,
                         float angle_per_px,
                         float screen_w,
                         float screen_h,
                         float& left,
                         float& top,
                         float& right,
                         float& bottom) {
    if (!character.HasValidPosition() || !character.Position.IsFinite() ||
        character.Position.IsZero()) {
        return false;
    }
    float foot_x = 0.0f;
    float foot_y = 0.0f;
    if (!ProjectWorldToScreenForGate(self, camera, character.Position,
                                     angle_per_px, screen_w, screen_h,
                                     foot_x, foot_y)) {
        return false;
    }
    Vector3 head_world = character.Position;
    head_world.z += 180.0f;
    const Vector3* head_bone = character.BonePositions.GetBonePtr(0);
    if (character.BonePositions.IsValid(0) && head_bone &&
        head_bone->IsFinite() && !head_bone->IsZero()) {
        head_world = *head_bone;
    }
    float head_x = 0.0f;
    float head_y = 0.0f;
    if (!ProjectWorldToScreenForGate(self, camera, head_world,
                                     angle_per_px, screen_w, screen_h,
                                     head_x, head_y)) {
        return false;
    }
    top = head_y;
    bottom = foot_y;
    PlayerBoxBounds box{};
    if (!BuildPlayerBoxBounds(foot_x, top, bottom, box)) {
        return false;
    }
    left = box.left;
    top = box.top;
    right = box.right;
    bottom = box.bottom;
    return true;
}

bool LocalPlanarStopReady(BaseRW* drv, const FSelfData& self) {
    if (!drv || !UE4::Offsets::Address::IsValid(self.PawnAddress)) return false;
    const uintptr_t root = drv->read<uintptr_t>(
        self.PawnAddress + UE4::Offsets::AActor::RootComponent);
    if (!UE4::Offsets::Address::IsValid(root)) return false;
    Vector3 velocity{};
    if (!drv->readv(root + UE4::Offsets::USceneComponent::ComponentVelocity,
                    &velocity, sizeof(velocity)) || !velocity.IsFinite()) {
        return false;
    }
    const float planar_speed = std::sqrt(velocity.x * velocity.x + velocity.y * velocity.y);
    return std::isfinite(planar_speed) && planar_speed < 1.0f;
}

bool StopAimGateReady(BaseRW* drv, const FSelfData& self, const AimWeaponCheats& aim) {
    return !aim.stop_aim || LocalPlanarStopReady(drv, self);
}

bool BuildFrameTargetEval(BaseRW* drv,
                          const FDataReader& reader,
                          const CheatConfig& cfg,
                          const AimWeaponCheats& aim_cfg,
                          const TriggerCheats& trigger,
                          bool allow_character_targets,
                          bool allow_active_world_skill_scan,
                          bool full_circle,
                          bool shotgun_mode,
                          // ZEN 0x4FB104:瞄点世界 Z 的下压量(世界单位),0 = 不压。
                          float aim_point_z_drop,
                          // ZEN 0x4104B4BA4/0x4104B4BB0:判定中心含弹道偏移,与自瞄圈同源。
                          // 由 BuildAimControlFrame 用同一组输入(weapon_sc/self/屏幕)算一次传入,
                          // PublishAimControlStatus 的圈偏移读同一个数。
                          float center_x,
                          float center_y,
                          float screen_w,
                          float screen_h,
                          AimDecision& aim_out,
                          TriggerDecision& trigger_out) {
    const FSelfData& self = reader.GetSelfData();
    aim_out = {};
    trigger_out = {};
    if (!self.bValid || !self.bCameraValid) return false;

    const float angle_per_px = AnglePerPixel(self.Fov, screen_w);
    FCameraProjection camera{};
    BuildCameraProjection(self.CameraLocation, self.CameraRotation, self.Fov, camera);
    const bool stop_aim_gate_ready = StopAimGateReady(drv, self, aim_cfg);
    const bool scoped = IsScopedForAim(self);
    const float fov_radius = scoped
        ? (aim_cfg.scope_radius > 1.0f ? aim_cfg.scope_radius : aim_cfg.range)
        : (aim_cfg.hip_radius > 1.0f ? aim_cfg.hip_radius : aim_cfg.range);
    const float aim_radius_px = std::max(1.0f, fov_radius);
    // 对齐 anonx: 每枪自瞄菜单无通用距离限制(只有霰弹枪组有专属 ShotgunMaxDist)。
    // "强锁距离限制"UI 已下线,通用自瞄距离门放开;像素 FOV(hip/scope_radius)仍是唯一入围条件。
    // 参考实现只在"360°+霰弹枪"这一条分支才读 ShotgunMaxDist;0 = 不启用该门。
    const float effective_max_dist =
        full_circle && shotgun_mode && aim_cfg.shotgun_max_dist > 0.0f
            ? aim_cfg.shotgun_max_dist
            : 1.0e6f;
    (void)aim_cfg.max_aim_distance;
    float best_score = 0.0f;
    bool have_best = false;
    Vector3 best_raw_world{};
    Vector3 best_velocity{};
    bool best_velocity_valid = false;
    uintptr_t best_actor_address = 0;
    uintptr_t best_actor_entry_address = 0;
    uint8_t best_skill_kind = 0;
    bool best_is_blind_eye = false;
    bool best_is_bomb_car = false;
    uint64_t best_key = 0;
    int best_part = -1;
    // Keep the previously effective target while it is still a valid candidate.
    // Without this, tiny per-frame projection changes can reorder two nearby
    // candidates and make continuous-lock mode oscillate between them.
    const uint64_t preferred_target_key = g_control.aim_target_key != 0
        ? g_control.aim_target_key
        : g_control.touch_target_key;
    bool best_is_preferred = false;
    bool best_crosshair_in_box = false;
    bool preferred_candidate_valid = false;
    bool preferred_box_exit = false;
    const bool preferred_is_character =
        preferred_target_key != 0 &&
        static_cast<uint8_t>(preferred_target_key >> 56) == 1;
    const bool aim_enabled = allow_character_targets && aim_cfg.enabled && stop_aim_gate_ready;
    const bool trigger_enabled = allow_character_targets && trigger.enabled;
    const bool character_targeting_enabled = aim_enabled || trigger_enabled;
    const bool needs_cover_query =
        aim_cfg.cover_no_aim && (aim_enabled || trigger_enabled);
    const bool main_skill_item_aim_enabled =
        allow_active_world_skill_scan && stop_aim_gate_ready && HasWorldSkillAimCandidates(aim_cfg);
    const bool skill_item_aim_enabled = main_skill_item_aim_enabled;
    if (!character_targeting_enabled && !skill_item_aim_enabled) {
        return false;
    }

    // 低频目标筛选诊断：用户侧看到的“自瞄没效果”可能只是候选在
    // 目标链某一层被过滤。保持每秒一行，避免在逐帧热路径刷屏。
    struct TargetDiag {
        size_t chars = 0;
        size_t health_invalid = 0;
        size_t team_filtered = 0;
        size_t ultimate_filtered = 0;
        size_t aim_state_filtered = 0;
        size_t not_ready = 0;
        size_t out_of_range = 0;
        size_t covered = 0;
        size_t box_filtered = 0;
        size_t aim_invalid = 0;
        size_t outside_gate = 0;
        size_t los_failed = 0;
        size_t predicted_failed = 0;
        size_t accepted = 0;
    } target_diag;

    float best_trigger_hit = 0.0f;
    bool have_trigger_hit = false;
    TriggerDecision best_trigger{};
    // 与命中判定分开的一路"最近目标"记录:即使没进圈也要留下半径,让 UI 能把
    // 判定范围画出来(否则用户拖滑条时永远看不到圈)。
    float nearest_any_dist = 0.0f;
    float nearest_any_radius = 0.0f;
    bool have_nearest_any = false;

    auto update_trigger = [&](const Vector3& trigger_world, float radius) {
        if (!trigger.enabled || !trigger_world.IsFinite() ||
            !std::isfinite(radius) || radius < 0.0f) {
            return;
        }
        float sx = 0.0f;
        float sy = 0.0f;
        if (!ProjectWorldToScreenForGate(self, camera, trigger_world, angle_per_px,
                                         screen_w, screen_h, sx, sy)) {
            return;
        }
        const float dx = sx - center_x;
        const float dy = sy - center_y;
        const float dist = std::sqrt(dx * dx + dy * dy);
        if (!have_nearest_any || dist < nearest_any_dist) {
            have_nearest_any = true;
            nearest_any_dist = dist;
            nearest_any_radius = radius;
        }
        if (dist <= radius && (!have_trigger_hit || dist < best_trigger_hit)) {
            have_trigger_hit = true;
            best_trigger_hit = dist;
            best_trigger.hit = true;
            best_trigger.screen_x = sx;
            best_trigger.screen_y = sy;
            best_trigger.distance_px = dist;
        }
    };

    const auto& chars = reader.GetCharacters();
    target_diag.chars = chars.size();
    for (const auto& entry : chars) {
        const FCharacterData& cd = entry.second;
        // A transient health read failure may retain the last render snapshot
        // for anti-flicker, but never makes a stale actor aim/trigger eligible.
        if (!cd.bHealthReadValid) {
            ++target_diag.health_invalid;
            continue;
        }
        const TargetRuntimeState target_state = BuildTargetRuntimeState(cd, self);
        if (target_state.team_filtered) {
            ++target_diag.team_filtered;
            continue;
        }
        // Yoru's 1.25 0x13B8 signal marks the untargetable/ultimate state.
        // Do not acquire or retain this character as an aim target while set.
        if (cd.bUltimateRouteSignal) {
            ++target_diag.ultimate_filtered;
            continue;
        }
        if (cd.bAimExcludedByState) {
            ++target_diag.aim_state_filtered;
            continue;
        }
        const uint64_t actor_key = entry.first;

        if (!target_state.Ready()) {
            ++target_diag.not_ready;
            continue;
        }
        const float dist_m = self.Position.Distance(cd.Position) / 100.0f;
        // 距离门必须排在 cover 之前:cover 之后的两个分支(自瞄 :972 / 扳机 :1034)
        // 本来就各自带着同一个 dist_m <= effective_max_dist,所以超距目标做不做
        // cover 判定结果完全一样 —— 而 IsTargetCoveredByPhysx 最坏是 1+15 次
        // 跨场景 embree 射线(掩体后的敌人必定跑满),白扔在够不到的人身上。
        if (dist_m > effective_max_dist) {
            ++target_diag.out_of_range;
            continue;
        }
        // 「强制头部」= ZEN AimPos==4。旧注释写的"直接 goto 跳过 occlusion 测试,隔墙
        // 也照锁头"是错的,逐条反汇编 _Z6AimBotPv 证明那道豁免**带前提**:
        //   0x4F6A20  P = 记录+0x118(上游按 AimPos 解析好的主瞄点; +0x124 单独存头)
        //   0x4F6A44  P 非零 → BL LineTrace::LineTraceSingle(相机, P)
        //   0x4F6A60  TBZ W0,#0 → P 被挡才进骨骼回退; P 可见则 W21=0 直接用 P
        //   0x4F6C78  骨骼表逐根扫: 跳全零骨(0x4F6C94)、跳与 P 重合的骨(0x4F6CA0..0x4F6CD4)
        //   0x4F6CEC  BL LineTraceSingle(相机, 该骨) ; 0x4F6CF0 不可见 → 下一根
        //   0x4F6D04  命中第一根可见骨 → W21 = 1
        //   0x4F6D10  CMP AimPos,#4 / 0x4F6D14 CSEL X8, 记录+0x124(头), 该可见骨, EQ
        //             ⇒ AimPos==4 瞄点强制拉回**头**;其它档瞄点改成那根可见骨
        //   0x4F6C74  一根都不可见 → 0x4F6D28 W21 = 0(瞄点仍是被挡的 P)
        //   0x4F6E0C  收尾闸门: W8 = (AimPos==4) ? W21 : 0
        //   0x4F6E18  TBNZ W8,#0 → 跳过复检;否则 0x4F6E34 对(带预判的)瞄点再打一次
        //             LineTrace, 0x4F6E38 失败 → loc_4F69F0 **丢掉这个目标**
        // 所以 AimPos==4 的真语义是「头被挡也照锁头,前提是身上还有任意一处可见」,
        // 不是「隔墙锁头」—— 整个人都被挡时 W21=0, 收尾闸门照打射线, 照样丢目标。
        // Titan 的 IsTargetCoveredByPhysx 本来就是"主锚点 + 全骨 any-clear",
        // !covered ⇔ ZEN 的「P 可见 || 任一骨可见」, 正好就是 AimPos==4 的收敛条件,
        // 所以强制头部照常吃 covered 即 1:1。旧代码的豁免让全身被墙挡死的人也进候选,
        // 枪口指着墙 = 用户报的"锁空气"。
        // Cover state comes from the anonx three-scene PhysX LOS query.
        const bool covered =
            needs_cover_query && IsTargetCoveredByPhysx(cfg, self, cd);
        if (covered) {
            ++target_diag.covered;
            continue;
        }

        if (aim_enabled) {
            const uint64_t candidate_key = MakeAimTargetKey(1, actor_key);
            float box_left = 0.0f;
            float box_top = 0.0f;
            float box_right = 0.0f;
            float box_bottom = 0.0f;
            const bool box_valid = ComputeAimPlayerBox(
                cd, self, camera, angle_per_px, screen_w, screen_h,
                box_left, box_top, box_right, box_bottom);
            const bool crosshair_in_box =
                box_valid && center_x >= box_left && center_x <= box_right &&
                center_y >= box_top && center_y <= box_bottom;
            const bool candidate_is_preferred =
                preferred_target_key != 0 && candidate_key == preferred_target_key;
            if (candidate_is_preferred && box_valid && !crosshair_in_box) {
                // Bypass dropout grace only if a valid challenger is under
                // the crosshair; box exit alone must not renew an invalid lock.
                preferred_box_exit = true;
            }
            const bool character_aim_eligible =
                (!aim_cfg.box_aim || crosshair_in_box) &&
                // A locked character can only be replaced by explicit box entry.
                (!preferred_is_character || candidate_is_preferred ||
                 crosshair_in_box);
            if (character_aim_eligible) {
            const bool nearest_lock_hold = NearestPartLockHold(self);
            const int locked_part =
                aim_cfg.aim_bone == EAimBone::Nearest &&
                nearest_lock_hold &&
                g_control.nearest_part_lock_target_key == candidate_key
                    ? g_control.nearest_part_lock
                    : -1;
            const AimPointSelection aim = aim_cfg.aim_bone == EAimBone::Nearest
                ? SelectNearestScreenAimPoint(self, camera, cd, angle_per_px,
                                              screen_w, screen_h, center_x, center_y,
                                              locked_part, SelectedAimParts(aim_cfg))
                : SelectAimPoint(cd, aim_cfg.aim_bone);
            // 自瞄圈半径闸门 ZEN 是**两道**,分别打在预判前和预判后的点上:
            //   第一道(裸点) 0x4F6A08 `LDR S0,[X24,#0x130] / FCMP S0,S11 / CSET LE
            //                / ORR 360flag / TBZ → loc_4F69F0`
            //                记录 +0x130 = 上游按主瞄点(+0x118)算好的屏幕距离(像素),
            //                S11 = 全局 AimbotRange(0x4F6678 `LDR S11,[AimbotRange]`),
            //                与末尾 0x4F69E0 那次 sqrt 比的是同一个寄存器 ⇒ 同为像素。
            //                这道在任何射线之前, 圈外目标直接跳过, 不白花 1+15 根射线。
            //   第二道(预判点) 0x4F69C0 `FSUB/FMUL/FADD/FSQRT S13 / FCMP S13,S11`。
            // 并且 +0x130 就是候选表的**排序键**:0x4F6980 `__introsort<...$_0...>`,
            // 比较器 `LDR S0,[X1,#0x130] / LDR S1,[X0,#0x130] / FCMP / B.PL` = 升序。
            // ⇒ ZEN「顺序取第一个过闸门的候选」== Titan「取裸屏幕距离最小的候选」,
            //   分数也必须取**裸点**的屏幕距离(不是预判点的)才对得上。
            float target_screen_x = 0.0f;
            float target_screen_y = 0.0f;
            float screen_dist = 0.0f;
            // 360°自瞄下背后的目标保留投影哨兵(-1,-1)继续参与竞争,不再直接丢弃。
            const bool raw_point_ok =
                aim.valid && aim.world.IsFinite() &&
                ResolveAimScreenPoint(self, camera, aim.world, full_circle, angle_per_px,
                                      screen_w, screen_h, center_x, center_y,
                                      target_screen_x, target_screen_y, screen_dist);
            if (!raw_point_ok) {
                ++target_diag.aim_invalid;
            }
            // 360°自瞄跳过一切像素门;否则一律走圆形 FOV 门。
            const bool inside_gate =
                raw_point_ok && (full_circle || screen_dist <= aim_radius_px);
            if (raw_point_ok && !inside_gate) {
                ++target_diag.outside_gate;
            }
            const bool in_gyro_range = cfg.gyro.enabled && inside_gate;
            const bool in_touch_range = cfg.touch.enabled && inside_gate;
            // ZEN 0x4F6A44/0x4F6CEC/0x4F6D14:瞄准部位被挡时改瞄「第一根可见骨」,
            // 「强制头部」是唯一例外(瞄点仍拉回头);全身皆挡 → 丢目标。
            Vector3 raw_aim_world{};
            bool bone_fallback = false;
            if ((in_gyro_range || in_touch_range) &&
                ResolveAimPointByLos(cfg, self, cd, needs_cover_query, aim_cfg.aim_bone, SelectedAimParts(aim_cfg),
                                     aim.world, raw_aim_world, bone_fallback)) {
                // ZEN 0x4F6D60 的预判用的是**当场现读**的 actor+0x90 速度
                // (`ADD X0,X8,#0x90 / MOV W2,#0x60 / BL driver::read`)。
                // 0x4F80D8 的 0.30/0.70 是颈/骨盆坐标插值，与目标速度无关。
                // 0x4F6D98..0x4F6DFC 的 FMADD 把前置量写回瞄点寄存器 S15/S8/S9,
                // 之后的三件事全部拿这个**预判后**的点算:
                //   0x4F6E34  再打一次 LineTrace(0x4F6E38 失败 → loc_4F69F0)
                //   0x4F6E58.. 世界→屏幕投影, 0x4F6F28 四条屏幕边界
                //   0x4F69C0  sqrt(dx²+dy²) vs 自瞄圈半径
                // loc_4F69F0 = `ADD X24,X24,#0x138` 下一条敌人记录 ⇒ 丢这个目标、
                // 顺位让次优目标去竞争, 不是整帧空过。
                const Vector3 candidate_world = ApplyReferencePrediction(
                    raw_aim_world,
                    self.Position,
                    cd.Velocity,
                    cd.bVelocityValid,
                    aim_cfg.predict);
                // 0x4F6E14 `CSEL W8,WZR,W21,NE`:只有「强制头部 且 瞄点被拉回
                // 已知被挡的头」才豁免复检(否则必然假失败)。
                const bool skip_final_los =
                    aim_cfg.aim_bone == EAimBone::ForceHead && bone_fallback;
                float predicted_screen_x = 0.0f;
                float predicted_screen_y = 0.0f;
                float predicted_screen_dist = 0.0f;
                const bool predicted_gate_ok =
                    (!needs_cover_query || skip_final_los ||
                     !IsPredictedAimPointBlocked(cfg, self, candidate_world)) &&
                    ResolveAimScreenPoint(self, camera, candidate_world, full_circle,
                                          angle_per_px, screen_w, screen_h, center_x, center_y,
                                          predicted_screen_x, predicted_screen_y,
                                          predicted_screen_dist) &&
                    (full_circle || predicted_screen_dist <= aim_radius_px);
                if (predicted_gate_ok) {
                    ++target_diag.accepted;
                    // AimTargetPriority: 0=准星(屏幕距离)优先,1=世界距离优先;
                    // 360°自瞄下背后目标没有可比的屏幕距离,强制走世界距离。
                    const bool distance_priority = full_circle || aim_cfg.aim_target_priority == 1;
                    const float score = distance_priority ? dist_m : screen_dist;
                    preferred_candidate_valid =
                        preferred_candidate_valid || candidate_is_preferred;
                    bool replace_best = !have_best;
                    if (have_best && candidate_is_preferred) {
                        // A preferred target wins unless the user has moved out
                        // of its box and into this challenger's box.
                        replace_best = best_is_preferred ||
                                       crosshair_in_box || !best_crosshair_in_box;
                    } else if (have_best && best_is_preferred) {
                        // Explicit box entry is the only target-switch signal.
                        replace_best = crosshair_in_box && !best_crosshair_in_box;
                    } else if (have_best) {
                        replace_best = score < best_score;
                    }
                    if (replace_best) {
                        have_best = true;
                        best_score = score;
                        best_is_preferred = candidate_is_preferred;
                        best_crosshair_in_box = crosshair_in_box;
                        best_raw_world = raw_aim_world;
                        best_key = candidate_key;
                        best_part = aim.nearest_part;
                        // 2kHz 陀螺拍要靠它现读目标速度重算前置量。
                        best_actor_address = cd.Address != 0 ? cd.Address : actor_key;
                        best_actor_entry_address = 0;
                        best_skill_kind = 0;
                        best_is_blind_eye = false;
                        best_is_bomb_car = false;
                        best_velocity_valid = cd.bVelocityValid && cd.Velocity.IsFinite();
                        best_velocity = best_velocity_valid ? cd.Velocity : Vector3{};
                    }
                } else {
                    ++target_diag.predicted_failed;
                }
            } else if (in_gyro_range || in_touch_range) {
                ++target_diag.los_failed;
            }
            } else {
                ++target_diag.box_filtered;
            }
        }

        // covered 在上面已经 continue 掉了,这里不必再判。
        if (trigger_enabled) {
            const float trigger_radius = ComputeTriggerRadiusPixels(
                self, camera, cd, trigger, angle_per_px, screen_w, screen_h);
            VisitTriggerBones(cd, trigger, [&](const Vector3* raw_trigger_world) {
                if (!raw_trigger_world) return;
                const Vector3 predicted = ApplyReferencePrediction(
                    *raw_trigger_world,
                    self.Position,
                    cd.Velocity,
                    cd.bVelocityValid,
                    aim_cfg.predict);
                update_trigger(predicted, trigger_radius);
            });
        }
    }

    if (skill_item_aim_enabled) {
        // ZEN 先完成角色候选选择，再扫描 PropAimCandidate。任一道具通过 FOV+LOS
        // 就覆盖角色结果；道具全部失败时才保留角色。因此道具必须有独立分数池。
        bool have_skill_best = false;
        bool skill_best_is_preferred = false;
        float best_skill_score = 0.0f;
        Vector3 skill_los_origin{};
        const bool skill_los_available =
            ResolveLosOrigin(cfg, self, skill_los_origin);
        auto try_skill_item = [&](const FItemData& item,
                                  const AimWeaponCheats& item_aim_cfg,
                                  uintptr_t item_key) {
            if (IsAgentUltimateWeaponItem(item)) {
                return;
            }
            if (static_cast<ESkillItemKind>(item.SkillKind) ==
                    ESkillItemKind::IsoBall &&
                !IsIsoBallActorLive(
                    drv,
                    item.Address != 0 ? item.Address : item_key,
                    item.ActorArrayEntryAddress)) {
                return;
            }
            if (static_cast<ESkillItemKind>(item.SkillKind) ==
                    ESkillItemKind::IsoBall) {
                const bool owned_by_self =
                    self.PawnAddress != 0 &&
                    (item.OwnerAddress == self.PawnAddress ||
                     item.Owner2Address == self.PawnAddress ||
                     item.InstigatorAddress == self.PawnAddress);
                if (!::codv::id_catalog::IsIsoHeroId(self.HeroId) ||
                    !owned_by_self) {
                    return;
                }
            }
            const bool is_blind_eye = IsBlindEyeItem(item);
            if (is_blind_eye &&
                !IsBlindEyeActorLive(
                    drv,
                    item.Address != 0 ? item.Address : item_key,
                    item.ActorArrayEntryAddress)) {
                return;
            }
            const bool is_bomb_car = IsBombCarItem(item);
            if (is_bomb_car &&
                !IsBombCarActorLive(
                    drv,
                    item.Address != 0 ? item.Address : item_key,
                    item.ActorArrayEntryAddress)) {
                return;
            }
            Vector3 aim_world = item.bAimPositionValid ? item.AimPosition : item.Position;
            int item_target_part = -1;
            if (!aim_world.IsFinite() || aim_world.IsZero()) {
                return;
            }
            // ZEN 自瞄引擎(acq.c:1180)对非霰弹目标无距离门——唯一距离剔除是霰弹专属
            // ShotgunMaxDist。已删道具通用 max_aim_distance 90m 门。别再 sync 加回。
            const float world_distance = self.Position.Distance(aim_world) / 100.0f;
            if (full_circle && shotgun_mode && item_aim_cfg.shotgun_max_dist > 0.0f &&
                world_distance > item_aim_cfg.shotgun_max_dist) {
                return;
            }
            float target_screen_x = 0.0f;
            float target_screen_y = 0.0f;
            float screen_dist = 0.0f;
            if (!ResolveAimScreenPoint(self, camera, aim_world, full_circle, angle_per_px,
                                       screen_w, screen_h, center_x, center_y,
                                       target_screen_x, target_screen_y, screen_dist)) {
                return;
            }
            const float item_fov_radius = scoped
                ? (item_aim_cfg.scope_radius > 1.0f ? item_aim_cfg.scope_radius : item_aim_cfg.range)
                : (item_aim_cfg.hip_radius > 1.0f ? item_aim_cfg.hip_radius : item_aim_cfg.range);
            const float item_aim_radius_px = std::max(1.0f, item_fov_radius);
            // 道具路无包围盒(道具没有角色高度模型),360°下直接跳过像素门。
            const bool inside_gate = full_circle || screen_dist <= item_aim_radius_px;
            const bool in_gyro_range = cfg.gyro.enabled && inside_gate;
            const bool in_touch_range = cfg.touch.enabled && inside_gate;
            if (!in_gyro_range && !in_touch_range) {
                return;
            }
            // 参考实现的道具候选在排序后逐个 LineTraceSingle；PhysX/场景未就绪
            // 时 Titan 的查询保持 fail-open，与参考实现缺场景时的返回语义一致。
            if (skill_los_available && !QueryLosClear(skill_los_origin, aim_world)) {
                return;
            }
            // PropAimCandidate 比较器固定按 record+0x14 的屏幕距离升序，完全不读
            // 人物的 AimTargetPriority 世界距离选项。
            const float score = screen_dist;
            const uint64_t candidate_key = MakeAimTargetKey(2, item_key);
            const bool candidate_is_preferred =
                preferred_target_key != 0 && candidate_key == preferred_target_key;
            preferred_candidate_valid =
                preferred_candidate_valid || candidate_is_preferred;
            if (!have_skill_best || candidate_is_preferred ||
                (!skill_best_is_preferred && score < best_skill_score)) {
                have_skill_best = true;
                skill_best_is_preferred = candidate_is_preferred;
                best_skill_score = score;
                // A valid locked character remains selected over unrelated world
                // items. An already locked item gets the same retention behavior.
                if (best_is_preferred && !candidate_is_preferred) {
                    return;
                }
                have_best = true;
                best_score = score;
                best_is_preferred = candidate_is_preferred;
                best_raw_world = aim_world;
                best_key = candidate_key;
                best_part = item_target_part;
                // 道具/大招走的是另一条候选循环, ZEN 的 0x4F6E34 收尾复检不在那条路上。
                // 道具/大招目标不走"现读 pawn 速度"那条路(kind!=1), 地址一并清掉。
                best_actor_address = item.Address != 0 ? item.Address : item_key;
                best_actor_entry_address = item.ActorArrayEntryAddress;
                best_skill_kind = item.SkillKind;
                best_is_blind_eye = is_blind_eye;
                best_is_bomb_car = is_bomb_car;
                best_velocity = {};
                best_velocity_valid = false;
            }
        };

        for (const auto& entry : reader.GetItems()) {
            const FItemData& item = entry.second;
            const bool allow_main =
                main_skill_item_aim_enabled && AllowWorldSkillAimItem(item, aim_cfg);
            if (!allow_main) {
                continue;
            }
            try_skill_item(item, aim_cfg, entry.first);
        }

    }

    // 读取丢帧保护暂时停用；保留失效旧 key 的清理，避免旧锁阻止后续选目标。
    if (preferred_target_key != 0) {
        const uint64_t now_ms = GameState::NowMs();
        const bool explicit_box_switch =
            preferred_box_exit && have_best && best_crosshair_in_box &&
            static_cast<uint8_t>(best_key >> 56) == 1;
        if (preferred_candidate_valid || explicit_box_switch) {
            // Retain a valid lock or allow explicit entry into another box.
            // An out-of-radius/invalid old target still has to expire.
            g_control.target_hold_last_valid_ms = now_ms;
        } else {
            if (g_control.target_hold_last_valid_ms == 0 ||
                now_ms < g_control.target_hold_last_valid_ms) {
                g_control.target_hold_last_valid_ms = now_ms;
            }
            // const uint64_t target_dropout_grace_ms = static_cast<uint64_t>(
            //     std::clamp(aim_cfg.target_dropout_grace_ms, 0.0f, 500.0f));
            constexpr uint64_t target_dropout_grace_ms = 0;
            const uint64_t missing_ms = now_ms - g_control.target_hold_last_valid_ms;
            if (missing_ms < target_dropout_grace_ms) {
                have_best = false;
            } else {
                if (g_control.aim_target_key == preferred_target_key) {
                    g_control.aim_target_key = 0;
                    g_control.aim_target_part = -1;
                }
                if (g_control.touch_target_key == preferred_target_key) {
                    g_control.touch_target_key = 0;
                    g_control.touch_target_part = -1;
                }
                g_control.target_hold_last_valid_ms = 0;
            }
        }
    } else {
        g_control.target_hold_last_valid_ms = 0;
    }

    if (have_trigger_hit) {
        trigger_out = best_trigger;
    }
    if (have_nearest_any) {
        trigger_out.radius_px = nearest_any_radius;
        trigger_out.nearest_distance_px = nearest_any_dist;
    }

    if (have_best) {
        // ZEN 0x4F6D60..0x4F6DFC 直接读取目标 FRepMovement 并计算 predict-lead。
        // 0x4F80D8 的 0.30/0.70 是颈/骨盆插值得到胸点，不是跨帧速度 EMA。
        const Vector3 best_world = ApplyReferencePrediction(
            best_raw_world,
            self.Position,
            best_velocity,
            best_velocity_valid,
            aim_cfg.predict);
        // ZEN 0x4FB104 `FSUB S13, S13, [cfg+0x30]`:瞄点世界 Z 减去 RecoilStrength。
        // 它排在 0x4FB040 `STR S13,[X21,lastAimCoord.2]`(存**原始** Z)之后 ⇒ 下压
        // 只作用于本帧输出,不进缓存/不污染下一帧的 EMA。所以这里只改投影与角度用的
        // 点,raw_target_world 仍发布未下压的原始点。
        Vector3 aimed_world = best_world;
        if (aim_point_z_drop > 0.0f && aimed_world.IsFinite()) {
            aimed_world.z -= aim_point_z_drop;
        }
        // ZEN 的收尾复检(0x4F6E34)已经在上面逐候选做掉了 —— 那一级用的是现读裸速度,
        // 最终目标点不再叠加 Titan 自创的跨帧速度状态，所以这里只剩投影。
        float best_screen_x = 0.0f;
        float best_screen_y = 0.0f;
        float best_screen_distance = 0.0f;
        if (!ResolveAimScreenPoint(self, camera, aimed_world, full_circle, angle_per_px,
                                   screen_w, screen_h, center_x, center_y,
                                   best_screen_x, best_screen_y, best_screen_distance)) {
            have_best = false;
        } else {
            const FRotator target = VectorToRotator(aimed_world - self.CameraLocation);
            aim_out.yaw_error = DeltaAngleDeg(target.Yaw, self.CameraYaw);
            aim_out.pitch_error = DeltaAngleDeg(target.Pitch, self.CameraPitch);
            aim_out.screen_x = best_screen_x;
            aim_out.screen_y = best_screen_y;
            aim_out.has_target = true;
            aim_out.target_key = best_key;
            aim_out.target_part = best_part;
            aim_out.target_actor_address = best_actor_address;
            aim_out.target_actor_entry_address = best_actor_entry_address;
            aim_out.target_skill_kind = best_skill_kind;
            aim_out.target_is_blind_eye = best_is_blind_eye;
            aim_out.target_is_bomb_car = best_is_bomb_car;
            // 未 predict 的原始点也发布出去:2kHz 拍要用现读速度在它上面重算前置量。
            aim_out.raw_target_world =
                best_raw_world.IsFinite() ? best_raw_world : best_world;
            aim_out.target_world = aimed_world;
            aim_out.target_velocity = best_velocity;
            aim_out.target_velocity_valid = best_velocity_valid;
        }
    }

    if (aim_cfg.aim_bone == EAimBone::Nearest) {
        const bool lock_hold = NearestPartLockHold(self);
        if (have_best && lock_hold && best_part >= 0) {
            g_control.nearest_part_lock_target_key = best_key;
            g_control.nearest_part_lock = best_part;
        } else if (!lock_hold || !have_best || best_part < 0) {
            g_control.nearest_part_lock_target_key = 0;
            g_control.nearest_part_lock = -1;
        }
    } else {
        g_control.nearest_part_lock_target_key = 0;
        g_control.nearest_part_lock = -1;
    }

#if defined(__ANDROID__)
    if (aim_cfg.enabled) {
        static uint64_t last_target_diag_log_ms = 0;
        const uint64_t now_ms = GameState::NowMs();
        if (now_ms - last_target_diag_log_ms >= 1000) {
            last_target_diag_log_ms = now_ms;
            __android_log_print(
                ANDROID_LOG_WARN, "TitanGyroGate",
                "target_diag chars=%zu health_invalid=%zu team=%zu ultimate=%zu aim_state=%zu "
                "not_ready=%zu range=%zu covered=%zu box=%zu aim_invalid=%zu "
                "outside=%zu los_fail=%zu predicted_fail=%zu accepted=%zu final=%d",
                target_diag.chars, target_diag.health_invalid,
                target_diag.team_filtered, target_diag.ultimate_filtered,
                target_diag.aim_state_filtered,
                target_diag.not_ready, target_diag.out_of_range,
                target_diag.covered, target_diag.box_filtered,
                target_diag.aim_invalid, target_diag.outside_gate,
                target_diag.los_failed, target_diag.predicted_failed,
                target_diag.accepted, aim_out.has_target ? 1 : 0);
        }
    }
#endif

    return aim_out.has_target || trigger_out.hit;
}

float GyroFovDivisor(float fov_deg) {
    const float fov = std::isfinite(fov_deg) ? fov_deg : 103.0f;
    if (fov >  80.0f && fov <= 160.0f) return 2.5f;
    if (fov >  70.0f && fov <=  80.0f) return 2.0f;
    if (fov >  55.0f && fov <=  70.0f) return 1.6f;
    if (fov >  44.0f && fov <=  55.0f) return 1.3f;
    if (fov >  26.0f && fov <=  44.0f) return 0.7f;
    if (fov >  20.0f && fov <=  26.0f) return 0.5f;
    return 0.27f;
}

void ApplyGyroOrientation(const GyroCheats& gyro, float raw_x, float raw_y,
                          float& out_x, float& out_y,
                          bool allow_manual_axis_swap = true) {
    const float sx = gyro.invert_gyro_x ? -1.0f : 1.0f;
    const float sy = gyro.invert_gyro_y ? -1.0f : 1.0f;
    const int orientation = gyro.gyro_auto_orient ? g_display_orientation : gyro.gyro_orientation;
    if (orientation == 2) {
        out_x = sx * raw_x;
        out_y = -(raw_y * sy);
    } else if (orientation == 1) {
        out_x = -(raw_x * sx);
        out_y = -(raw_y * sy);
    } else {
        out_x = orientation ? sx * raw_x : -(raw_x * sx);
        out_y = sy * raw_y;
    }
    if (allow_manual_axis_swap && !gyro.gyro_auto_orient && gyro.gyro_swap_xy) {
        std::swap(out_x, out_y);
    }
}

void ResetGyroRecoilLatch() {
    g_control.gyro_recoil.Reset();
}

// 背闪输出层。对齐 ZEN 陀螺路径 0x4104B9AD4-0x4104B9B60
// (逐指令见 docs/antiflash/40_gyro_path_true_algorithm.md §2.3-2.5):
//   引擎已完成 ÷FOV分档 与 Speed*3 夹紧(它们是步长公式的一部分),
//   这里只剩 ×(100/GyroSens) 与 orientation, 然后写驱动。
//
// 与自瞄 RunGyro 的两点差异, 都是 ZEN 硬证:
//   · **没有 GlobalMult(AimMoveMultiplier)** —— 自瞄有, 背闪陀螺路径没有。
//   · 到位/保持期传进来的是 (0,0), 必须照写 —— 陀螺是持续注入量,
//     不显式写零就会一直转 (ZEN @0x4104B8228 同样显式写零)。
void ApplyAntiFlashSteer(const CheatConfig& config,
                         const AntiFlashSteer& steer) {
    float raw_x = std::isfinite(steer.yaw_step_deg) ? steer.yaw_step_deg : 0.0f;
    float raw_y = std::isfinite(steer.pitch_step_deg) ? steer.pitch_step_deg : 0.0f;

    if (raw_x != 0.0f || raw_y != 0.0f) {
        const int sens_raw = config.aim_weapon.gyro_sensitivity;
        if (sens_raw >= 1) {
            const float sens_mult = 100.0f / static_cast<float>(sens_raw);
            raw_x *= sens_mult;
            raw_y *= sens_mult;
        }
    }

    float out_x = 0.0f;
    float out_y = 0.0f;
    ApplyGyroOrientation(config.gyro, raw_x, raw_y, out_x, out_y, false);
    WriteGyroOutputLocked(out_x, out_y);
}

void RunGyro(const GyroRuntimeConfig& cfg,
             const GyroSelfSnapshot& self,
             const AimWeaponCheats& aim,
             bool full_circle,
             const RecoilWeaponCheats& recoil,
             const AimGateDecision& gate,
             float yaw_error,
             float pitch_error,
             uint64_t target_key,
             int target_part,
             float screen_w) {
    const GyroCheats& gyro = cfg.gyro;
    // 早退 = 本帧不输出。Begin 只清本地帧状态，调用者随后用 Commit 把本拍的最终零包
    // 提交一次；这里不能自己写零，否则正常路径又会回到“零包+非零包”双写。
    if (gate.aim_switch_delay_active) {
        ResetGyroRecoilLatch();
        return;
    }
    const float gyro_recoil_delay = recoil.delay_ms;
    const bool aim_path_open = gate.gyro_aim_path_open;
    const bool aim_effective = aim_path_open && gate.aim_target_effective;
    const bool recoil_data_ready = gate.gyro_recoil_path_base && self.recoil_correction_valid;
    const bool recoil_delay_ready =
        gate.firing_elapsed_ms >= static_cast<uint64_t>(std::max(0.0f, gyro_recoil_delay));
    const bool recoil_path_open =
        recoil_data_ready && recoil_delay_ready && gate.effective_firing;
    if (!aim_path_open && !recoil_path_open) {
        ResetGyroRecoilLatch();
        return;
    }

    // Zenith _Z6AimBotPv @0x4FB468..0x4FB574（本次载入 binary SHA-256
    // 5d9b8abb04ea19a18942ba87cf729066df3fa1de1dfd9be2400d667fe1875b9e）:
    //   像素圆形 cap(AimSpeed,floor0.1) → FOV 分档 ÷ → (sens>=1?100/sens:1) →
    //   * GyroSpeed/AimMoveMultiplier(无 clamp) → flipX/flipY orientation。
    // 证据: 0x4FB500 CMP W8,#1 / B.LT 跳过乘；否则 100.0/sens (0x42C80000)。
    const int gyro_sens_raw = cfg.gyro_sensitivity;
    const float gyro_sens_mult = (gyro_sens_raw >= 1)
        ? (100.0f / static_cast<float>(gyro_sens_raw))
        : 1.0f;
    // 对方对 GyroSpeed/AimMoveMultiplier 不做运行时 [0.5,4] 夹取
    // (0x4FB524..0x4FB544 读取后直接相乘)。
    const float global_mult = std::isfinite(cfg.global_aim_mult)
        ? cfg.global_aim_mult
        : 1.0f;

    float clamped_yaw_error = yaw_error;
    float clamped_pitch_error = pitch_error;
    if (aim_effective) {
        const bool target_changed = g_control.aim_target_key != target_key;
        const bool part_changed = g_control.aim_target_part != target_part;
        if (target_changed || part_changed) {
            if (target_changed) {
                ResetGyroRecoilLatch();
            }
        }
        g_control.aim_target_key = target_key;
        g_control.aim_target_part = target_part;
    } else if (!aim_path_open) {
        g_control.aim_target_key = 0;
        g_control.aim_target_part = -1;
    }
    // ZEN 不对自瞄误差施加 bezier 曲线增益:BezierStrength/MinDist 运行态 0 xref
    // (仅 config 解析 sub_4104E0630 + 设置菜单 sub_4104682D4 读取,消费者 sub_410498CF0
    // 从不读),已删 AimCurveGain,误差直通。别再 sync 加回。
    // 弹道折进(ZEN 0x4FB440..0x4FB464, _Z6AimBotPv):
    //   FMSUB S0,S0,S2,S12  -> yaw_err   - out_x * degPerPx
    //   FMADD S1,S1,S2,S10  -> pitch_err + out_y * degPerPx
    // out_x/out_y 来自 GetBoneRecoilScreenOffset(0x4ba6c8),那函数自身只有
    // `selfAddr && fov > 0` 一道闸;这两条 F(M)xxx **前面没有任何分支**。上游
    // 0x4FB048/0x4FB068/0x4FB0D8 那三道(RecoilEnabled / RecoilStrength>0 /
    // RecoilDelay)管的是 0x4FB104 的瞄点 Z 下压,与本折进无关。
    // 又因 out_* 本身 = (halfW/tan(fov*pi/360))*deg2rad(= pxPerDeg)乘出来的,
    // pxPerDeg × degPerPx ≡ 1 ⇒ 这段代数上就是 ComputeRecoilAngleSetpoint 的输出
    // 直接相加,**不乘任何系数、不受压枪开关影响**。自瞄圈 ComputeAimCenter 早就是
    // 无条件加同一份偏移,这样"圈画在哪 = 枪指到哪"才自洽。
    //
    // 2026-08-04 修:此前这里乘了 RecoilStrengthScale(0..5×),是把 0x4FB068 的闸门
    // 误读成增益。力度拉到 30 时折进量放大 5 倍,折算成像素远超下面的
    // cap_px = AimSpeed,scale = cap_px/length 把 yaw 分量压到近零、整条预算被饱和的
    // pitch 吃光 ⇒ 用户报的「开火时陀螺仪转不动」;稳态准星停在真实弹道落点上方 5 倍处
    // ⇒ 同时表现为「锁空气」。RecoilStrength 的真消费者见 ResolveAimPointRecoilDrop。
    float recoil_yaw_target = 0.0f;
    float recoil_pitch_target = 0.0f;
    const bool recoil_fold_ready = aim_effective && self.recoil_correction_valid;
    if (recoil_path_open || recoil_fold_ready) {
        ComputeRecoilAngleSetpoint(cfg, self, recoil, recoil_yaw_target, recoil_pitch_target);
    }
    if (recoil_fold_ready) {
        clamped_yaw_error += recoil_yaw_target;
        clamped_pitch_error += recoil_pitch_target;
    }
    float raw_x = aim_effective ? clamped_yaw_error : 0.0f;
    float raw_y = aim_effective ? clamped_pitch_error : 0.0f;
    if (recoil_path_open && !aim_effective) {
        float delta_yaw = 0.0f;
        float delta_pitch = 0.0f;
        g_control.gyro_recoil.Update(recoil_yaw_target, recoil_pitch_target,
                                     self.recoil_weapon_id, delta_yaw, delta_pitch);
        const float strength_norm = RecoilStrengthScale(recoil);
        raw_x += delta_yaw * strength_norm;
        raw_y += delta_pitch * strength_norm;
    } else {
        ResetGyroRecoilLatch();
    }

    if (aim_effective && !full_circle) {
        // Zenith @0x4FB468..0x4FB4D0: 把误差转像素后用 AimSpeed 做二维圆形 cap,
        // 再按比例缩回角度轴。floor=0.1; length<=1e-3 跳过。
        // 360°自瞄(ShotgunFullCircle)在 live 路径跳过这个 cap,否则背后的目标
        // 每帧只能挪 AimSpeed 像素,永远转不过身。
        //
        // 响应曲线：aim.response_curve.enabled 时把线性硬 cap 换成 Curve(t) 增益。
        //   t     = length_px / cap_px          (clamp 0..1)
        //   gain  = EvaluateAimCurve(curve, t)  (clamp 0..1)
        //   scale = length_px > 0 ? cap_px * gain / length_px : gain
        //
        // 默认曲线 y=x 时: gain=t=length/cap, scale=cap*(length/cap)/length=1, 完全等价
        // 老行为(当 length<=cap 不缩，length>cap 缩到 cap)。用户调 S 形/指数等曲线时可以
        // 做到"小误差不动、大误差全速"或者反之，比单一 aim_speed 灵活得多。
        const float deg_per_px = AnglePerPixel(self.fov, screen_w);
        if (deg_per_px > 0.0001f) {
            const float yaw_px = raw_x / deg_per_px;
            const float pitch_px = raw_y / deg_per_px;
            const float length_px = std::sqrt(yaw_px * yaw_px + pitch_px * pitch_px);
            const float cap_px = std::max(aim.aim_speed, 0.1f);
            constexpr float kMinLen = 1.0e-3f;  // 对方 0x3A83126F ≈ 0.001
            if (length_px > kMinLen) {
                if (aim.response_curve.enabled) {
                    const float t = std::min(1.0f, length_px / cap_px);
                    const float gain = EvaluateAimCurve(aim.response_curve, t);
                    // 目标像素长度 = cap * gain。scale = 目标 / 实际。
                    const float target_px = cap_px * gain;
                    const float scale = target_px / length_px;
                    raw_x *= scale;
                    raw_y *= scale;
                } else if (length_px > cap_px) {
                    const float scale = cap_px / length_px;
                    raw_x *= scale;
                    raw_y *= scale;
                }
            }
        }
    }

    if (aim_effective || recoil_path_open) {
        // FOV 分档 ÷ → 100/GyroSens × → GyroSpeed/AimMoveMultiplier ×
        // 360-degree acquisition already bypasses the pixel cap; bypass the
        // normal hip-fire FOV damping as well so a rear target snaps at full
        // strength instead of being divided by 2.5 at the normal 103° FOV.
        const float fov_div = full_circle ? 1.0f : GyroFovDivisor(self.fov);
        if (fov_div > 0.001f) {
            raw_x /= fov_div;
            raw_y /= fov_div;
        }
        raw_x *= gyro_sens_mult * global_mult;
        raw_y *= gyro_sens_mult * global_mult;
    }

    float out_x = 0.0f;
    float out_y = 0.0f;
    ApplyGyroOrientation(gyro, raw_x, raw_y, out_x, out_y);

    // 非有限值绝不能进驱动:载荷侧只 isFinite 丢弃, 但 host 这边一旦把 NaN 记进
    // last_gyro_*, 归零判据 (!=0) 对 NaN 恒真却又永远比较不出相等, 状态机会卡住。
    if (!std::isfinite(out_x) || !std::isfinite(out_y)) {
        return;  // 本帧不输出;帧复位已归零。
    }
    WriteGyroOutputLocked(out_x, out_y);
}

ETriggerBlockReason RunTrigger(BaseRW* drv,
                               const CheatConfig& cfg,
                               const TriggerCheats& trigger,
                               const FSelfData& self,
                               EWeaponAimGroup active_group,
                               const TriggerDecision& decision,
                               float screen_w,
                               float screen_h) {
    const uint64_t now = GameState::NowMs();
    bool output_failed = false;

    // A previous release can fail transiently (driver handoff, fd recovery,
    // or a backend restart). Retry it before allowing another press whenever
    // the FSM is no longer in its active Fire phase.
    if (g_control.trigger_state != TriggerState::Fire &&
        g_control.trigger_touch_down) {
        output_failed = !ReleaseTriggerTouch();
    }

    auto reset_to_idle = [&]() {
        output_failed = !ReleaseTriggerTouch() || output_failed;
        g_control.trigger_state = TriggerState::Idle;
        g_control.trigger_state_ms = 0;
        g_control.trigger_had_hit = false;
        g_control.trigger_ads_stable_since_ms = 0;
        g_control.trigger_ads_weapon_id = 0;
    };

    const int click_mode = std::clamp(trigger.click_mode, 0, 2);
    const bool touch_click_enabled = click_mode != 2;

    if (!trigger.enabled || !trigger.auto_trigger) {
        reset_to_idle();
        return output_failed ? ETriggerBlockReason::TouchOutputFailed : ETriggerBlockReason::Disabled;
    }
    if (!touch_click_enabled) {
        reset_to_idle();
        return output_failed ? ETriggerBlockReason::TouchOutputFailed : ETriggerBlockReason::ClickModeOff;
    }

    if (trigger.stop_trigger && !LocalPlanarStopReady(drv, self)) {
        reset_to_idle();
        return output_failed ? ETriggerBlockReason::TouchOutputFailed : ETriggerBlockReason::StopTrigger;
    }

    if (trigger.no_spread_trigger && active_group == EWeaponAimGroup::Sniper) {
        if (!IsScopedForAim(self)) {
            reset_to_idle();
            return output_failed ? ETriggerBlockReason::TouchOutputFailed : ETriggerBlockReason::NoSpreadTrigger;
        }
        if (g_control.trigger_ads_stable_since_ms == 0 ||
            g_control.trigger_ads_weapon_id != self.WeaponId) {
            g_control.trigger_ads_stable_since_ms = now;
            g_control.trigger_ads_weapon_id = self.WeaponId;
        }
        const uint64_t stable_wait_ms = self.WeaponId == 10502 ? 200u : 20u;
        if (now - g_control.trigger_ads_stable_since_ms < stable_wait_ms) {
            output_failed = !ReleaseTriggerTouch() || output_failed;
            g_control.trigger_state = TriggerState::Idle;
            g_control.trigger_state_ms = 0;
            g_control.trigger_had_hit = false;
            return output_failed ? ETriggerBlockReason::TouchOutputFailed : ETriggerBlockReason::NoSpreadTrigger;
        }
    } else {
        g_control.trigger_ads_stable_since_ms = 0;
        g_control.trigger_ads_weapon_id = 0;
    }

    const auto backend_status = titan::driver::GetKernelDriverBackendStatus();
    if (!TouchPathReadyForTrigger(cfg.input.trigger, backend_status)) {
        static uint64_t s_last_trigger_warn_ms = 0;
        const uint64_t warn_now = GameState::NowMs();
        if (s_last_trigger_warn_ms == 0 || warn_now - s_last_trigger_warn_ms >= 2000) {
            s_last_trigger_warn_ms = warn_now;
            const char* mode_name = "?";
            switch (cfg.input.trigger) {
                case EInputChannelMode::DriverTouch: mode_name = "driver_touch"; break;
                case EInputChannelMode::WriteTouch:  mode_name = "write_touch"; break;
                case EInputChannelMode::Gyro:        mode_name = "gyro"; break;
                case EInputChannelMode::Auto:        mode_name = "auto"; break;
                case EInputChannelMode::Both:        mode_name = "both"; break;
                case EInputChannelMode::Disabled:    mode_name = "disabled"; break;
            }
            __android_log_print(ANDROID_LOG_WARN, "TitanTrigger",
                                "trigger disabled: input.trigger=%s touch_ready=%d sys_touch=%d kind=%d",
                                mode_name,
                                backend_status.touch_ready ? 1 : 0,
                                backend_status.system_touch_active ? 1 : 0,
                                static_cast<int>(backend_status.selected));
        }
        reset_to_idle();
        return output_failed ? ETriggerBlockReason::TouchOutputFailed : ETriggerBlockReason::TouchPathClosed;
    }

    const bool hit = decision.hit;
    auto sample_unit = [&]() {
        g_control.trigger_random_state = g_control.trigger_random_state * 1664525u + 1013904223u;
        return static_cast<float>(g_control.trigger_random_state & 0xFFFFu) / 65535.0f;
    };

    auto fire_jitter = [&](float& fx, float& fy) {
        ResolveTriggerFirePointPortrait(trigger, screen_w, screen_h, fx, fy);
        const float radius = std::max(0.0f, trigger.fire_random_radius);
        if (radius > 0.0f) {
            const float u = sample_unit();
            const float v = sample_unit();
            const float rr = radius * std::sqrt(u);
            const float theta = v * 6.2831853f;
            fx += std::cos(theta) * rr;
            fy += std::sin(theta) * rr;
        }
    };

    auto press_fire = [&]() -> bool {
        if (!touch_click_enabled) {
            return false;
        }
        if (g_control.trigger_touch_down && !ReleaseTriggerTouch()) {
            output_failed = true;
            return false;
        }
        float fx = 0.0f;
        float fy = 0.0f;
        fire_jitter(fx, fy);
        if (!titan::driver::KernelDriverTouchDownPortraitSlot(kTriggerTouchSlot, fx, fy)) {
            output_failed = true;
            return false;
        }
        g_control.trigger_touch_down = true;
        g_control.trigger_touch_x = fx;
        g_control.trigger_touch_y = fy;
        return true;
    };

    const uint64_t fire_dur = std::max<uint64_t>(1, trigger.fire_time_ms);
    const uint64_t cooldown = trigger.fire_interval_ms;
    const uint64_t arm_delay = static_cast<uint64_t>(trigger.trigger_delay_ms);
    const uint64_t elapsed = now - g_control.trigger_state_ms;

    switch (g_control.trigger_state) {
        case TriggerState::Idle: {
            if (hit) {
                g_control.trigger_had_hit = true;
                // Zero delay must not still cost one complete reader tick.
                // At the default 120 Hz the old Idle -> Arm transition added
                // about 8.3 ms before touch-down, which is visible on short
                // ultimate firing windows. Release-to-fire keeps its arm phase
                // because it needs the later hit -> miss edge.
                if (arm_delay == 0 && !trigger.release_to_fire) {
                    if (press_fire()) {
                        g_control.trigger_state = TriggerState::Fire;
                        g_control.trigger_state_ms = now;
                        g_control.trigger_had_hit = false;
                    } else {
                        reset_to_idle();
                    }
                } else {
                    g_control.trigger_state = TriggerState::Arm;
                    g_control.trigger_state_ms = now;
                }
            } else if (trigger.stop_trigger && g_control.trigger_touch_down) {
                output_failed = !ReleaseTriggerTouch() || output_failed;
                g_control.trigger_had_hit = false;
            }
            break;
        }
        case TriggerState::Arm: {
            if (hit) {
                g_control.trigger_had_hit = true;
            }
            if (trigger.release_to_fire) {
                if (!hit && g_control.trigger_had_hit && elapsed >= arm_delay) {
                    if (!press_fire()) {
                        reset_to_idle();
                        break;
                    }
                    g_control.trigger_state = TriggerState::Fire;
                    g_control.trigger_state_ms = now;
                    g_control.trigger_had_hit = false;
                    break;
                }
                if (!hit) {
                    g_control.trigger_state = TriggerState::Idle;
                    g_control.trigger_state_ms = 0;
                    g_control.trigger_had_hit = false;
                }
                break;
            }
            if (!hit) {
                g_control.trigger_state = TriggerState::Idle;
                g_control.trigger_state_ms = 0;
                g_control.trigger_had_hit = false;
                break;
            }
            if (elapsed >= arm_delay) {
                if (!press_fire()) {
                    reset_to_idle();
                    break;
                }
                g_control.trigger_state = TriggerState::Fire;
                g_control.trigger_state_ms = now;
                g_control.trigger_had_hit = false;
            }
            break;
        }
        case TriggerState::Fire: {
            if (trigger.stop_trigger && !hit && !trigger.release_to_fire) {
                output_failed = !ReleaseTriggerTouch() || output_failed;
                g_control.trigger_state = TriggerState::Cooldown;
                g_control.trigger_state_ms = now;
                g_control.trigger_had_hit = false;
                break;
            }
            if (elapsed >= fire_dur) {
                output_failed = !ReleaseTriggerTouch() || output_failed;
                g_control.trigger_state = TriggerState::Cooldown;
                g_control.trigger_state_ms = now;
                g_control.trigger_had_hit = false;
            }
            break;
        }
        case TriggerState::Cooldown: {
            if (elapsed >= cooldown) {
                if (hit) {
                    g_control.trigger_had_hit = false;
                    if (press_fire()) {
                        g_control.trigger_state = TriggerState::Fire;
                        g_control.trigger_state_ms = now;
                    } else {
                        reset_to_idle();
                    }
                } else {
                    g_control.trigger_state = TriggerState::Idle;
                    g_control.trigger_state_ms = 0;
                    g_control.trigger_had_hit = false;
                }
            }
            break;
        }
    }

    return output_failed ? ETriggerBlockReason::TouchOutputFailed : ETriggerBlockReason::None;
}

void ResetTouchRecoilLatch() {
    g_control.touch_recoil.Reset();
    g_control.touch_recoil_started_ms = 0;
    g_control.touch_recoil_delay_weapon_id = 0;
}

void ResetTouchAimLatch() {
    g_control.touch_aim_accum_x = 0.0f;
    g_control.touch_aim_accum_y = 0.0f;
    g_control.touch_aim_frac_x = 0.0f;
    g_control.touch_aim_frac_y = 0.0f;
    g_control.touch_target_key = 0;
    g_control.touch_target_part = -1;
}

void RunTouch(const CheatConfig& cfg,
              const FSelfData& self,
              const AimWeaponCheats& aim,
              bool full_circle,
              const RecoilWeaponCheats& recoil,
              const AimGateDecision& gate,
              float screen_x,
              float screen_y,
              float screen_w,
              float screen_h,
              uint64_t target_key,
              int target_part) {
    const TouchCheats& touch = cfg.touch;
    if (gate.aim_switch_delay_active) {
        ReleaseAimTouch();
        ResetTouchAimLatch();
        ResetTouchRecoilLatch();
        return;
    }
    const bool touch_aim_path_open = gate.touch_aim_path_open;
    const bool can_aim = touch_aim_path_open && gate.aim_target_effective;
    const float touch_recoil_delay = recoil.delay_ms;
    const bool recoil_path_ready =
        gate.touch_recoil_path_base && gate.effective_firing && self.bRecoilCorrectionValid &&
        (can_aim || touch.recoil_only);
    const uint64_t now_for_recoil = GameState::NowMs();
    if (recoil_path_ready) {
        if (g_control.touch_recoil_started_ms == 0 ||
            g_control.touch_recoil_delay_weapon_id != self.RecoilWeaponId) {
            g_control.touch_recoil.Reset();
            g_control.touch_recoil_started_ms = now_for_recoil;
            g_control.touch_recoil_delay_weapon_id = self.RecoilWeaponId;
        }
    } else {
        ResetTouchRecoilLatch();
    }
    const uint64_t touch_recoil_elapsed_ms =
        g_control.touch_recoil_started_ms != 0 && now_for_recoil >= g_control.touch_recoil_started_ms
            ? now_for_recoil - g_control.touch_recoil_started_ms
            : 0;
    const bool can_recoil = recoil_path_ready &&
        touch_recoil_elapsed_ms >= static_cast<uint64_t>(std::max(0.0f, touch_recoil_delay));
    // ZEN 自瞄输出引擎(sub_4104B6640)丢目标即停:全引擎不读任何时钟,无 grace 帧
    // 保持、无 last-delta 残余衰减(out.c:723 骨不可见即 JUMPOUT 干净退出不写)。
    // 已删 grace-hold + 指数衰减,丢目标立即 release。别再 sync 加回。
    if (!can_aim && !recoil_path_ready) {
        ReleaseAimTouch();
        ResetTouchAimLatch();
        ResetTouchRecoilLatch();
        return;
    }
    if (!can_aim && recoil_path_ready && !can_recoil) {
        ReleaseAimTouch();
        ResetTouchAimLatch();
        return;
    }

    float base_x = 0.0f;
    float base_y = 0.0f;
    ResolveTouchPointDisplay(touch, screen_w, screen_h, g_display_orientation, base_x, base_y);
    float target_x = base_x;
    float target_y = base_y;
    const float touch_aim_size = EffectiveTouchAimSize(touch);
    const float touch_aim_half = touch_aim_size * 0.5f;

    float recoil_step_x = 0.0f;
    float recoil_step_y = 0.0f;
    if (can_recoil) {
        const auto recoil_in = MakeRecoilInputs(cfg.weapon_sc, self);
        float recoil_x = 0.0f;
        float recoil_y = 0.0f;
        ::codv::aim::recoil::ComputeRecoilScreenOffset(
            recoil_in, true, false, self.Fov, screen_w * 0.5f, screen_h * 0.5f,
            recoil_x, recoil_y);
        float delta_recoil_x = 0.0f;
        float delta_recoil_y = 0.0f;
        g_control.touch_recoil.Update(recoil_x, recoil_y, self.RecoilWeaponId, delta_recoil_x, delta_recoil_y);
        const float strength_norm = RecoilStrengthScale(recoil);
        recoil_step_x = -delta_recoil_x * strength_norm;
        recoil_step_y = -delta_recoil_y * strength_norm;
        const float recoil_hard_cap = std::max(screen_w * 0.015f, 4.0f);
        recoil_step_x = std::clamp(recoil_step_x, -recoil_hard_cap, recoil_hard_cap);
        recoil_step_y = std::clamp(recoil_step_y, -recoil_hard_cap, recoil_hard_cap);
    }

    if (can_aim) {
        if (g_control.touch_target_key != target_key ||
            g_control.touch_target_part != target_part) {
            g_control.touch_target_key = target_key;
            g_control.touch_target_part = target_part;
        }
        float display_dx = screen_x - screen_w * 0.5f;
        float display_dy = screen_y - screen_h * 0.5f;
        if (touch.invert_x) display_dx = -display_dx;
        if (touch.invert_y) display_dy = -display_dy;
        // Zenith 触摸路径 @ 0x4BADA8..0x4BADE4 (IDA MCP):
        //   if (!flag) step = screen_err / max(200 - AimSpeed, 1);  // 0x43480000=200
        //   step *= AimMoveMultiplier(arg_D30);                     // 0x4BADCC..E4
        // 热路径未见 HipRadius 圆形 soft-cap、未见 touch.aim_speed、未见 EMA。
        // HipRadius/ScopeRadius 只参与选敌门控,不进步长公式。
        const float aim_speed = std::max(aim.aim_speed, 0.1f);
        // 360°自瞄绕开 200-AimSpeed 分母(live 分支),一帧直接吃满误差把视角转过去。
        const float zenith_div = full_circle ? 1.0f : std::max(200.0f - aim_speed, 1.0f);
        const float global_mult = std::isfinite(cfg.aim_weapon.global_aim_mult)
            ? cfg.aim_weapon.global_aim_mult
            : 1.0f;
        // ZEN 触摸步长不含 bezier 曲线:step = err/max(200-AimSpeed,1) * AimMoveMultiplier
        // (0x4BADA8..0x4BADE4)。BezierStrength/MinDist 运行态 0 xref,已删曲线增益。
        float aim_step_x = (display_dx / zenith_div) * global_mult;
        float aim_step_y = (display_dy / zenith_div) * global_mult;
        const float dx = aim_step_x + recoil_step_x;
        const float dy = aim_step_y + recoil_step_y;
        g_control.touch_aim_frac_x += dx;
        g_control.touch_aim_frac_y += dy;
        const float int_step_x = std::trunc(g_control.touch_aim_frac_x);
        const float int_step_y = std::trunc(g_control.touch_aim_frac_y);
        g_control.touch_aim_frac_x -= int_step_x;
        g_control.touch_aim_frac_y -= int_step_y;
        g_control.touch_aim_accum_x += int_step_x;
        g_control.touch_aim_accum_y += int_step_y;
        target_x += g_control.touch_aim_accum_x;
        target_y += g_control.touch_aim_accum_y;
    } else if (can_recoil) {
        g_control.touch_target_key = 0;
        g_control.touch_target_part = -1;

        g_control.touch_aim_frac_x += recoil_step_x;
        g_control.touch_aim_frac_y += recoil_step_y;
        const float int_step_x = std::trunc(g_control.touch_aim_frac_x);
        const float int_step_y = std::trunc(g_control.touch_aim_frac_y);
        g_control.touch_aim_frac_x -= int_step_x;
        g_control.touch_aim_frac_y -= int_step_y;
        g_control.touch_aim_accum_x += int_step_x;
        g_control.touch_aim_accum_y += int_step_y;
    }

    g_control.touch_aim_accum_x = std::clamp(g_control.touch_aim_accum_x, -touch_aim_half, touch_aim_half);
    g_control.touch_aim_accum_y = std::clamp(g_control.touch_aim_accum_y, -touch_aim_half, touch_aim_half);
    target_x = base_x + g_control.touch_aim_accum_x;
    target_y = base_y + g_control.touch_aim_accum_y;

    if (!g_control.aim_touch_down) {
        g_control.touch_x = base_x;
        g_control.touch_y = base_y;
        if (!titan::driver::KernelDriverTouchDownDisplaySlot(kAimTouchSlot, g_control.touch_x, g_control.touch_y)) {
            g_control.aim_touch_down = false;
            return;
        }
        g_control.aim_touch_down = true;
    }
    g_control.touch_x = target_x;
    g_control.touch_y = target_y;
    if (!titan::driver::KernelDriverTouchMoveDisplaySlot(kAimTouchSlot, g_control.touch_x, g_control.touch_y)) {
        ReleaseAimTouch();
        ResetTouchAimLatch();
        ResetTouchRecoilLatch();
    }
}

} // namespace

bool GetGlobalAimFullCircleEnabled() {
    return g_global_aim_full_circle.load(std::memory_order_relaxed);
}

void SetGlobalAimFullCircleEnabled(bool enabled) {
    g_global_aim_full_circle.store(enabled, std::memory_order_relaxed);
}

void SetControlDisplayOrientation(int orientation) {
    const int next_orientation = std::clamp(orientation, 0, 3);
    std::lock_guard<std::mutex> control_lock(g_control_mtx);
    if (g_display_orientation == next_orientation) {
        return;
    }
    g_display_orientation = next_orientation;
    ReleaseAllTouch();
    ResetTouchAimLatch();
    ResetTouchRecoilLatch();
}

namespace {

struct AimControlFrame {
    int aim_weapon_id = 0;
    int recoil_weapon_id = 0;
    EWeaponAimGroup active_aim_group = EWeaponAimGroup::Other;
    AimWeaponCheats runtime_aim{};
    RecoilWeaponCheats active_recoil{};
    TriggerCheats active_trigger{};
    AimDecision aim_decision{};
    TriggerDecision trigger_decision{};
    ETriggerBlockReason trigger_block = ETriggerBlockReason::Disabled;
    bool has_target = false;
    bool held_item_blocks_aim = false;
    bool known_non_aim_held_item = false;
    bool held_ultimate_weapon_mode = false;
    bool character_targets_enabled = false;
    bool world_skill_scan_enabled = false;
    // 运行态 360°自瞄有效值 = 全局开关 || 当前枪组(霰弹枪)的 shotgun_full_circle。
    bool full_circle = false;
    bool shotgun_mode = false;
    EWeaponAimGroup held_ultimate_aim_group = EWeaponAimGroup::Other;
    uint64_t now = 0;
    uint64_t firing_elapsed_ms = 0;
    AimGateDecision gate{};
    // 判定中心(屏幕中心 + 弹道偏移)。ComputeAimCenter 每拍只在 BuildAimControlFrame
    // 算一次:BuildFrameTargetEval 的 FOV 圆门与 PublishAimControlStatus 的自瞄圈偏移
    // 从这里取同一个数(以前两处各算一遍,输入相同、结果相同)。
    float aim_center_x = 0.0f;
    float aim_center_y = 0.0f;
};

constexpr bool TriggerEligibleHeldWeapon(bool runtime_gun,
                                         bool held_ultimate_weapon_mode) {
    return runtime_gun || held_ultimate_weapon_mode;
}

static_assert(TriggerEligibleHeldWeapon(true, false),
              "normal firearms must retain trigger support");
static_assert(TriggerEligibleHeldWeapon(false, true),
              "recognized ultimate weapons must support the ultimate trigger group");
static_assert(!TriggerEligibleHeldWeapon(false, false),
              "melee, spike, and ordinary abilities must remain blocked");

struct WorldSkillAimRoute {
    bool active_config = false;

    bool Enabled() const {
        return active_config;
    }
};

WorldSkillAimRoute ResolveWorldSkillAimRoute(bool runtime_gun,
                                             const AimWeaponCheats& active_aim) {
    WorldSkillAimRoute route{};
    // anonx sub_4D7988 的世界技能热路径由当前枪械配置的
    // AimDestroyableProp/AimBall 显式开启。武器 ID 读成 0、空手或手持技能时
    // 不得 fail-open 到 Other 组，否则释放技能的瞬间会错误吸附世界 actor。
    route.active_config = runtime_gun && HasWorldSkillAimCandidates(active_aim);
    return route;
}

bool AnyAimControlPathActive(const CheatConfig& config) {
    bool any_recoil_enabled = false;
    for (const auto& recoil : config.recoil_weapon.groups) {
        if (recoil.enabled) {
            any_recoil_enabled = true;
            break;
        }
    }

    return config.gyro.enabled ||
           config.touch.enabled ||
           AnyTriggerGroupEnabled(config) ||
           any_recoil_enabled;
}

void PublishInvalidSelfStatus() {
    UpdateControlRuntimeStatus([](ControlRuntimeStatus& status) {
        status.self_valid = false;
        status.has_target = false;
        status.effective_firing = false;
        status.aim_enabled = false;
        status.gyro_enabled = false;
        status.touch_enabled = false;
        status.aim_trigger_mode = static_cast<int>(EAimTriggerMode::FireOnly);
        status.aim_trigger_allowed = false;
        status.gyro_aim_path_open = false;
        status.touch_aim_path_open = false;
        status.recoil_enabled = false;
        status.trigger_enabled = false;
        status.trigger_block_reason = static_cast<int>(ETriggerBlockReason::Disabled);
        status.trigger_radius_px = 0.0f;
        status.trigger_hit = false;
        status.aiming_scoped = false;
        status.effective_aim_radius_px = 0.0f;
        status.aim_circle_offset_x = 0.0f;
        status.aim_circle_offset_y = 0.0f;
        status.last_update_ms = GameState::NowMs();
    });
}

void PublishInactiveControlStatus(float screen_w, float screen_h) {
    UpdateControlRuntimeStatus([&](ControlRuntimeStatus& status) {
        status.self_valid = true;
        status.has_target = false;
        status.effective_firing = false;
        status.aim_enabled = false;
        status.gyro_enabled = false;
        status.touch_enabled = false;
        status.aim_trigger_mode = static_cast<int>(EAimTriggerMode::FireOnly);
        status.aim_trigger_allowed = false;
        status.gyro_aim_path_open = false;
        status.touch_aim_path_open = false;
        status.recoil_enabled = false;
        status.trigger_enabled = false;
        status.trigger_block_reason = static_cast<int>(ETriggerBlockReason::Disabled);
        status.trigger_radius_px = 0.0f;
        status.trigger_hit = false;
        status.aiming_scoped = false;
        status.effective_aim_radius_px = 0.0f;
        status.aim_circle_offset_x = 0.0f;
        status.aim_circle_offset_y = 0.0f;
        status.target_screen_x = screen_w * 0.5f;
        status.target_screen_y = screen_h * 0.5f;
        status.last_update_ms = GameState::NowMs();
    });
}

void UpdateFiringLatch(const FSelfData& self, AimControlFrame& frame) {
    frame.now = GameState::NowMs();
    if (self.bFiring) {
        if (!g_control.firing_active) {
            g_control.firing_active = true;
            g_control.firing_started_ms = frame.now;
        }
    } else {
        g_control.firing_active = false;
        g_control.firing_started_ms = 0;
    }
    frame.firing_elapsed_ms =
        g_control.firing_active && frame.now >= g_control.firing_started_ms
            ? frame.now - g_control.firing_started_ms
            : 0;
}

AimControlFrame BuildAimControlFrame(BaseRW* drv,
                                     const FDataReader& reader,
                                     const CheatConfig& config,
                                     const FSelfData& self,
                                     float screen_w,
                                     float screen_h) {
    AimControlFrame frame{};
    // 单次持械分类(取代旧 IsRuntimeGunWeaponId + IsKnownNonAimHeldItemId 两张表)。
    // runtime_gun / known_non_aim / positively_non_aim / can_probe 全部从 held.kind 派生。
    const HeldWeaponClass held = ClassifyHeldWeapon(self.WeaponId);
    const bool runtime_gun = held.kind == EHeldWeaponKind::Gun;
    const bool known_non_aim_item = held.kind == EHeldWeaponKind::KnownNonAim;
    const bool ultimate_aim_enabled =
        GetActiveAimConfigForGroup(config, EWeaponAimGroup::Other).enabled;
    const bool ultimate_trigger_enabled =
        GetActiveTriggerConfigForGroup(config, EWeaponAimGroup::Other).enabled;
    frame.known_non_aim_held_item = known_non_aim_item;
    // runtime_gun ⟹ WeaponId!=0(0 不在武器梯子),故 aim_weapon_id 恒为 self.WeaponId;
    // 旧 (WeaponId!=0 ? WeaponId : RecoilWeaponId) 回退分支不可达,已折叠。
    frame.aim_weapon_id = self.WeaponId;
    frame.recoil_weapon_id = self.RecoilWeaponId != 0 ? self.RecoilWeaponId : self.WeaponId;
    EWeaponAimGroup held_ultimate_group = EWeaponAimGroup::Other;
    // Zenith checks pawn+0x450 before its WeaponID ladder. A non-zero signal
    // therefore wins even when the stale/current weapon id still names a gun.
    const bool signal_ultimate = self.bValid && self.bUltimateRouteSignal;
    // Names and Owner/Instigator evidence remain a conservative fallback when
    // the heuristic is zero. 探测条件是"手里不是枪"而不是"id 未知":技能/大招道具的
    // WeaponID 落在火器波段外,ClassifyHeldWeapon 把它们判成 KnownNonAim,只探 Unknown
    // 的话白名单里的人物大招会连同普通技能一起被 character_targets_enabled 挡死。
    const bool can_probe_held_ultimate =
        self.bValid &&
        (ultimate_aim_enabled || ultimate_trigger_enabled) &&
        held.kind != EHeldWeaponKind::Gun;
    frame.held_ultimate_weapon_mode = signal_ultimate;
    if (!frame.held_ultimate_weapon_mode && can_probe_held_ultimate) {
        frame.held_ultimate_weapon_mode =
            ResolveHeldUltimateWeaponMode(reader, self, held_ultimate_group);
    }
    if (signal_ultimate) {
        held_ultimate_group = EWeaponAimGroup::Other;
    }
    if (frame.held_ultimate_weapon_mode) {
        frame.held_ultimate_aim_group = held_ultimate_group;
        frame.active_aim_group = held_ultimate_group;
    } else {
        frame.active_aim_group = ResolveFrameAimGroup(held);
    }

    AimWeaponCheats active_aim =
        GetActiveAimConfigForGroup(config, frame.active_aim_group);
    if (!::codv::id_catalog::IsIsoHeroId(self.HeroId)) {
        active_aim.aim_iso_ball = false;
    }
    frame.runtime_aim = active_aim;
    frame.shotgun_mode = frame.active_aim_group == EWeaponAimGroup::Shotgun;
    // 全局位对全部枪械生效；每枪位只在霰弹枪组读取。
    frame.full_circle = GetGlobalAimFullCircleEnabled() ||
                        (frame.shotgun_mode && frame.runtime_aim.shotgun_full_circle);
    // fail-open：只有 kind==KnownNonAim(读到火器波段外的合理 id:刀、spike、技能/大招道具)
    // 才判定"非枪、挡角色自瞄"。天堂等驱动读不到武器 id 时 WeaponId==0 → kind==Unknown → 放行
    // 角色自瞄/陀螺/自瞄圈。别再用正向"是不是枪"分类门控 character_targets_enabled，否则
    // 读不到 id 就 fail-closed，held_item_blocks_aim 会级联掐死整条自瞄输出并让 draw 层
    // wants_aim_circle 一起消失。挡刀/挡技能由 ClassifyHeldWeapon 的波段判定(KnownNonAim)承担;
    // 手持技能时强锁档(ShouldStartAim(Force)恒真)就是靠这里断掉选目标,而不是去改 trigger 档。
    const bool positively_non_aim_item = known_non_aim_item;
    frame.character_targets_enabled =
        !positively_non_aim_item || frame.held_ultimate_weapon_mode;
    const WorldSkillAimRoute world_skill_route =
        ResolveWorldSkillAimRoute(runtime_gun, frame.runtime_aim);
    frame.world_skill_scan_enabled = world_skill_route.Enabled();
    frame.held_item_blocks_aim =
        !frame.character_targets_enabled && !frame.world_skill_scan_enabled;
    frame.active_recoil = GetActiveRecoilConfig(config, frame.recoil_weapon_id);
    frame.active_trigger = GetActiveTriggerConfigForGroup(config, frame.active_aim_group);
    const bool runtime_trigger_weapon =
        TriggerEligibleHeldWeapon(runtime_gun, frame.held_ultimate_weapon_mode);

    // 开火计时必须排在 BuildFrameTargetEval 之前:瞄点 Z 下压(ZEN 0x4FB0D8/0x4FB104)
    // 要用 frame.firing_elapsed_ms 判 RecoilDelay。UpdateFiringLatch 只依赖 self,
    // 与上面这段武器分类互不影响,提前调用等价。
    UpdateFiringLatch(self, frame);
    // ZEN 0x4104B4BA4/0x4104B4BB0:判定中心含弹道偏移。纯函数,与 held_item 分支无关,
    // 这里算一次供 BuildFrameTargetEval 与 PublishAimControlStatus 共用。
    ComputeAimCenter(config.weapon_sc, self, screen_w, screen_h,
                     frame.aim_center_x, frame.aim_center_y);

    if (frame.held_item_blocks_aim) {
        DisableAimControlsForHeldItem(frame.runtime_aim, frame.active_trigger, frame.active_recoil);
        // Item paths intentionally skip target evaluation and RunTrigger, but
        // they must still tear down a trigger press created by the previous
        // weapon. A failed Up is retained and retried on subsequent frames.
        ReleaseTriggerTouch();
        g_control.trigger_state = TriggerState::Idle;
        g_control.trigger_state_ms = 0;
        g_control.trigger_had_hit = false;
        g_control.trigger_ads_stable_since_ms = 0;
        g_control.trigger_ads_weapon_id = 0;
        frame.trigger_block = ETriggerBlockReason::HeldItem;
    } else {
        if (!runtime_trigger_weapon) {
            frame.active_trigger.enabled = false;
        }
        if (!runtime_gun) {
            frame.active_recoil.enabled = false;
        }
        BuildFrameTargetEval(drv,
                             reader,
                             config,
                             frame.runtime_aim,
                             frame.active_trigger,
                             frame.character_targets_enabled,
                             frame.world_skill_scan_enabled,
                             frame.full_circle,
                             frame.shotgun_mode,
                             ResolveAimPointRecoilDrop(frame.active_recoil,
                                                       self.bFiring,
                                                       frame.firing_elapsed_ms),
                             frame.aim_center_x,
                             frame.aim_center_y,
                             screen_w,
                             screen_h,
                             frame.aim_decision,
                             frame.trigger_decision);
        frame.has_target = frame.aim_decision.has_target;
        frame.trigger_block =
            RunTrigger(drv, config, frame.active_trigger, self, frame.active_aim_group,
                       frame.trigger_decision, screen_w, screen_h);
        // 手持非枪时 active_trigger.enabled 被上面强制清零,报"未开启"会误导——
        // 真正的原因是手上不是枪。
        if (!runtime_trigger_weapon &&
            frame.trigger_block == ETriggerBlockReason::Disabled) {
            frame.trigger_block = ETriggerBlockReason::HeldItem;
        }
    }

    const uint8_t target_kind =
        static_cast<uint8_t>(frame.aim_decision.target_key >> 56);
    // Zenith candidate+0x20 excludes its independent world-item path. Titan's
    // equivalent discriminator is kind==1 (character pawn); kind==2 is item.
    const bool ultimate_aim_fallback =
        frame.held_ultimate_weapon_mode && target_kind == 1;
    frame.gate = ComputeAimGate(config,
                                self,
                                frame.runtime_aim,
                                frame.active_recoil,
                                frame.has_target,
                                frame.active_trigger.magnetic_trigger,
                                ultimate_aim_fallback,
                                frame.firing_elapsed_ms);
    ApplyAimSwitchDelay(frame.runtime_aim, frame.aim_decision, g_control.switch_delay, frame.gate);
    return frame;
}

void PublishAimControlStatus(const CheatConfig& config,
                             const FSelfData& self,
                             const AimControlFrame& frame,
                             float screen_w,
                             float screen_h) {
#if defined(__ANDROID__)
    static uint64_t last_trigger_diag_ms = 0;
    if (frame.now - last_trigger_diag_ms >= 1000) {
        last_trigger_diag_ms = frame.now;
        const auto backend = titan::driver::GetKernelDriverBackendStatus();
        __android_log_print(ANDROID_LOG_INFO, "TitanTrigger",
            "driver=%s weapon=%d group=%d enabled=%d auto=%d input=%d click=%d "
            "hit=%d distance=%.1f radius=%.1f block=%d phase=%d ready=%d "
            "down=%llu/%llu up=%llu errno=%d firing=%d",
            titan::driver::DriverKindName(backend.selected),
            frame.aim_weapon_id, static_cast<int>(frame.active_aim_group),
            frame.active_trigger.enabled ? 1 : 0, frame.active_trigger.auto_trigger ? 1 : 0,
            static_cast<int>(config.input.trigger), frame.active_trigger.click_mode,
            frame.trigger_decision.hit ? 1 : 0, frame.trigger_decision.nearest_distance_px,
            frame.trigger_decision.radius_px, static_cast<int>(frame.trigger_block),
            static_cast<int>(g_control.trigger_state), backend.touch_ready ? 1 : 0,
            static_cast<unsigned long long>(backend.touch_down_successes),
            static_cast<unsigned long long>(backend.touch_down_attempts),
            static_cast<unsigned long long>(backend.touch_up_successes),
            backend.last_touch_errno, self.bFiring ? 1 : 0);
    }
#endif
    UpdateControlRuntimeStatus([&](ControlRuntimeStatus& status) {
        status.weapon_id = frame.aim_weapon_id;
        status.weapon_group = static_cast<int>(frame.active_aim_group);
        status.self_valid = self.bValid;
        status.has_target = frame.has_target;
        status.effective_firing = frame.gate.effective_firing;
        status.aim_enabled = frame.runtime_aim.enabled;
        status.gyro_enabled = !frame.held_item_blocks_aim && config.gyro.enabled;
        status.touch_enabled = !frame.held_item_blocks_aim && config.touch.enabled;
        status.aim_trigger_mode = static_cast<int>(frame.runtime_aim.aim_trigger);
        status.aim_trigger_allowed = frame.gate.aim_trigger_allow;
        status.gyro_aim_path_open = frame.gate.gyro_aim_path_open;
        status.touch_aim_path_open = frame.gate.touch_aim_path_open;
        status.recoil_enabled =
            frame.active_recoil.enabled &&
            (config.gyro.recoil_control || config.touch.recoil_control);
        status.trigger_enabled = frame.active_trigger.enabled;
        status.trigger_block_reason = static_cast<int>(frame.trigger_block);
        status.trigger_radius_px = frame.trigger_decision.radius_px;
        status.trigger_hit = frame.trigger_decision.hit;
        status.held_ultimate_weapon_mode = frame.held_ultimate_weapon_mode;
        // Only a positively classified, non-zero weapon id hides the circle.
        // A read failure (WeaponId==0) remains fail-open for the overlay.
        status.held_known_non_aim_item =
            frame.known_non_aim_held_item && self.WeaponId != 0;
        status.last_update_ms = frame.now;
        status.target_screen_x =
            frame.has_target ? frame.aim_decision.screen_x : screen_w * 0.5f;
        status.target_screen_y =
            frame.has_target ? frame.aim_decision.screen_y : screen_h * 0.5f;

        const bool aim_scoped = IsScopedForAim(self);
        const float requested_radius_px = aim_scoped
            ? (frame.runtime_aim.scope_radius > 1.0f
                   ? frame.runtime_aim.scope_radius
                   : frame.runtime_aim.range)
            : (frame.runtime_aim.hip_radius > 1.0f
                   ? frame.runtime_aim.hip_radius
                   : frame.runtime_aim.range);
        float eff_radius = 0.0f;
        if (status.gyro_enabled || status.touch_enabled) {
            eff_radius = std::max(1.0f, requested_radius_px);
        }
        status.aiming_scoped = aim_scoped;
        status.effective_aim_radius_px = eff_radius;

        // 自瞄圈弹道偏移：对齐 ZEN sub_4104B43C0 @0x4104B48E0 调用
        // sub_410465E3C 后的画法（圈中心 = dword_410DC0574/578 + 返回偏移）。
        // 复用压枪同一条 ComputeRecoilScreenOffset
        // 把 RecoilBaseData 投影成像素落点偏移，但取「绝对偏移」直接喂 draw 层（RunTouch 那边
        // 是取增量并取反做移动，这里不能取反）。压枪数据无效 → 归零，圈回到正中。
        // 直接读 BuildAimControlFrame 算好的判定中心反解偏移,保证画出来的圈与
        // BuildFrameTargetEval 的判定中心是**同一个数**(单一来源,每拍只算一遍)。
        status.aim_circle_offset_x = frame.aim_center_x - screen_w * 0.5f;
        status.aim_circle_offset_y = frame.aim_center_y - screen_h * 0.5f;
    });
}

struct GyroHiFreqState {
    bool active = false;
    bool refresh_camera_each_tick = false;
    // 与 refresh_camera_each_tick 对称: 相机现读了, 目标点也必须现读重算, 否则 2kHz 拍
    // 是拿"新相机 - 旧目标"算误差, 时间基准错位(同 feedback_physx_cover_camera_bone_time_skew)。
    bool refresh_target_each_tick = false;
    GyroSelfSnapshot self{};
    Vector3 raw_target_world{};
    Vector3 target_world{};
    Vector3 target_velocity{};
    bool target_velocity_valid = false;
    uintptr_t target_actor_address = 0;
    uintptr_t target_actor_entry_address = 0;
    uint8_t target_skill_kind = 0;
    bool target_is_blind_eye = false;
    bool target_is_bomb_car = false;
    GyroRuntimeConfig config{};
    AimWeaponCheats aim;
    bool full_circle = false;
    RecoilWeaponCheats recoil;
    AimGateDecision gate;
    uint64_t target_key = 0;
    int target_part = -1;
    float screen_w = 1.0f;
    uint64_t publish_ms = 0;
};

std::mutex g_gyro_hf_mtx;
std::condition_variable g_gyro_hf_cv;
GyroHiFreqState g_gyro_hf;
std::atomic<bool> g_gyro_hf_running{false};
// 背闪仍在 reader 线程计算。它接管时 HF 线程不得清零或覆盖其输出。
std::atomic<bool> g_gyro_reader_override{false};

struct GyroLiveFireLatch {
    uintptr_t pawn_address = 0;
    bool active = false;
    uint64_t started_ms = 0;

    void Reset() {
        pawn_address = 0;
        active = false;
        started_ms = 0;
    }
};

GyroLiveFireLatch g_gyro_live_fire;

// ZEN _Z6AimBotPv @0x4f5208 的 CSEL 两档:激活 500us(2kHz) / 空闲 50ms。
constexpr int kGyroActivePeriodUs = 500;
constexpr int kGyroIdlePeriodUs = 50000;

bool GyroHiFreqRunning() {
    return g_gyro_hf_running.load(std::memory_order_relaxed);
}

void PublishGyroHiFreqInactive() {
    std::lock_guard<std::mutex> lock(g_gyro_hf_mtx);
    g_gyro_hf.active = false;
    g_gyro_hf.refresh_camera_each_tick = false;
    g_gyro_hf.refresh_target_each_tick = false;
    g_gyro_hf.target_actor_address = 0;
    g_gyro_hf.target_actor_entry_address = 0;
    g_gyro_hf.target_skill_kind = 0;
    g_gyro_hf.target_is_blind_eye = false;
    g_gyro_hf.target_is_bomb_car = false;
    g_gyro_hf.target_key = 0;
    g_gyro_hf.target_part = -1;
    g_gyro_hf.publish_ms = GameState::NowMs();
    g_gyro_hf_cv.notify_one();
}

void PublishGyroHiFreqState(const GyroRuntimeConfig& config,
                            const GyroSelfSnapshot& self,
                            const AimControlFrame& frame,
                            float screen_w) {
    const bool aim_active = frame.gate.gyro_aim_path_open && frame.has_target;
    const bool recoil_active = frame.gate.gyro_recoil_path_base &&
                               frame.gate.effective_firing &&
                               self.recoil_correction_valid;
    // FireOnly 不能等 reader(默认 120Hz)先采到开火再唤醒。对方在 AimBot 循环内
    // 直接 read<uchar>(pawn+CachedWeaponState)，本地也要在已有候选目标时监视该字段。
    const bool fire_monitor =
        frame.gate.gyro_output_enabled &&
        frame.has_target &&
        AimTriggerUsesFiring(frame.runtime_aim.aim_trigger) &&
        UE4::Offsets::Address::IsValid(self.pawn_address);
    const bool active = config.gyro.enabled && (aim_active || recoil_active || fire_monitor);

    // 陀螺闸门诊断:陀螺开着却没有任何一条路激活时,每秒打一行完整闸门快照。
    // 这条存在的理由是 gyro 链路有 6 个串联条件,任何一个为假都表现为"完全没
    // 效果",而现有日志无法区分"闸门关着"和"玩家没瞄准"。锁上目标后 active
    // 变真,这行自动停止 —— 不会刷屏。
    if (config.gyro.enabled && !active) {
        static uint64_t last_gate_log_ms = 0;
        const uint64_t now_ms = GameState::NowMs();
        if (now_ms - last_gate_log_ms >= 1000) {
            last_gate_log_ms = now_ms;
            __android_log_print(ANDROID_LOG_WARN, "TitanGyroGate",
                                "gyro idle: out_en=%d(drv_ready gate) trig_allow=%d has_target=%d "
                                "aim_open=%d recoil_base=%d firing=%d recoil_valid=%d pawn=%p "
                                "=> aim=%d recoil=%d fire_mon=%d",
                                frame.gate.gyro_output_enabled ? 1 : 0,
                                frame.gate.aim_trigger_allow ? 1 : 0,
                                frame.has_target ? 1 : 0,
                                frame.gate.gyro_aim_path_open ? 1 : 0,
                                frame.gate.gyro_recoil_path_base ? 1 : 0,
                                frame.gate.effective_firing ? 1 : 0,
                                self.recoil_correction_valid ? 1 : 0,
                                reinterpret_cast<void*>(self.pawn_address),
                                aim_active ? 1 : 0,
                                recoil_active ? 1 : 0,
                                fire_monitor ? 1 : 0);
        }
    }

    std::unique_lock<std::mutex> lock(g_gyro_hf_mtx);
    const bool wake = active && !g_gyro_hf.active;
    g_gyro_hf.active = active;
    // Live anonx AimBot closes the camera loop on every active 500us tick.
    // All Titan backends expose the same BaseRW read interface, so driver gyro
    // must refresh the camera too; replaying a reader-rate error at 2kHz makes
    // Force lock look ineffective or oscillatory depending on the backend.
    g_gyro_hf.refresh_camera_each_tick = frame.gate.gyro_output_enabled && frame.has_target;
    g_gyro_hf.refresh_target_each_tick = frame.gate.gyro_output_enabled && frame.has_target;
    g_gyro_hf.publish_ms = GameState::NowMs();
    if (!active) {
        g_gyro_hf.target_actor_address = 0;
        g_gyro_hf.target_actor_entry_address = 0;
        g_gyro_hf.target_skill_kind = 0;
        g_gyro_hf.target_is_blind_eye = false;
        g_gyro_hf.target_is_bomb_car = false;
        g_gyro_hf.target_key = 0;
        g_gyro_hf.target_part = -1;
        lock.unlock();
        g_gyro_hf_cv.notify_one();
        return;
    }
    g_gyro_hf.self = self;
    g_gyro_hf.raw_target_world = frame.aim_decision.raw_target_world;
    g_gyro_hf.target_world = frame.aim_decision.target_world;
    g_gyro_hf.target_velocity = frame.aim_decision.target_velocity;
    g_gyro_hf.target_velocity_valid = frame.aim_decision.target_velocity_valid;
    g_gyro_hf.target_actor_address = frame.aim_decision.target_actor_address;
    g_gyro_hf.target_actor_entry_address =
        frame.aim_decision.target_actor_entry_address;
    g_gyro_hf.target_skill_kind = frame.aim_decision.target_skill_kind;
    g_gyro_hf.target_is_blind_eye = frame.aim_decision.target_is_blind_eye;
    g_gyro_hf.target_is_bomb_car = frame.aim_decision.target_is_bomb_car;
    g_gyro_hf.config = config;
    g_gyro_hf.aim = frame.runtime_aim;
    g_gyro_hf.full_circle = frame.full_circle;
    g_gyro_hf.recoil = frame.active_recoil;
    g_gyro_hf.gate = frame.gate;
    g_gyro_hf.target_key =
        frame.has_target ? frame.aim_decision.target_key : 0;
    g_gyro_hf.target_part =
        frame.has_target ? frame.aim_decision.target_part : -1;
    g_gyro_hf.screen_w = screen_w;
    lock.unlock();
    if (wake) {
        g_gyro_hf_cv.notify_one();
    }
}

void ExecuteAimOutputs(const CheatConfig& config,
                       const FSelfData& self,
                       const AimControlFrame& frame,
                       float screen_w,
                       float screen_h) {
    const uint64_t effective_target_key =
        frame.gate.aim_target_effective ? frame.aim_decision.target_key : 0;
    const int effective_target_part =
        frame.gate.aim_target_effective ? frame.aim_decision.target_part : -1;

    const GyroRuntimeConfig gyro_config = MakeGyroRuntimeConfig(config);
    const GyroSelfSnapshot gyro_self = MakeGyroSelfSnapshot(self);
    PublishGyroHiFreqState(gyro_config, gyro_self, frame, screen_w);
    if (!GyroHiFreqRunning()) {
        RunGyro(gyro_config,
                gyro_self,
                frame.runtime_aim,
                frame.full_circle,
                frame.active_recoil,
                frame.gate,
                frame.aim_decision.yaw_error,
                frame.aim_decision.pitch_error,
                effective_target_key,
                effective_target_part,
                screen_w);
    }

    RunTouch(config,
             self,
             frame.runtime_aim,
             frame.full_circle,
             frame.active_recoil,
             frame.gate,
             frame.has_target ? frame.aim_decision.screen_x : screen_w * 0.5f,
             frame.has_target ? frame.aim_decision.screen_y : screen_h * 0.5f,
             screen_w,
             screen_h,
             effective_target_key,
             effective_target_part);
}

} // namespace

void RunAimControls(BaseRW* drv,
                    const FDataReader& reader,
                    const CheatConfig& config,
                    float screen_w,
                    float screen_h) {
    std::lock_guard<std::mutex> control_lock(g_control_mtx);
    // HF 线程运行时它是唯一的自瞄写者；reader 线程不能在每个 120Hz 帧头再向驱动
    // 插入一次 stop，否则会和 2kHz 输出交错制造零窗口。背闪接管时通过 override
    // 暂停 HF，再由 reader 独占一整拍。
    const bool reader_owns_gyro = !GyroHiFreqRunning();
    if (reader_owns_gyro) {
        BeginGyroFrameLocked();
    }
    auto commit_reader_gyro = [&]() {
        if (reader_owns_gyro) {
            CommitGyroFrameLocked();
        }
    };
    const FSelfData& self = reader.GetSelfData();
    if (!self.bValid) {
        g_gyro_reader_override.store(false, std::memory_order_release);
        ResetAntiFlash();
        PublishInvalidSelfStatus();
        // Silence the independent 500us-2kHz GyroHiFreqLoop immediately.
        // ResetAimControlsLocked() only touches g_control; without this the
        // loop keeps steering toward the last enemy for up to 200ms (the
        // publish_ms staleness cutoff) after death / self-read loss.
        PublishGyroHiFreqInactive();
        ResetAimControlsLocked();
        commit_reader_gyro();
        return;
    }

    // 背闪先于自瞄。ZEN 侧两者共用同一个执行器与输出通道, 背闪一旦接管视角
    // 自瞄就让路(§4.6)。这里同样先跑背闪:它与持械/自瞄开关无关 —— 闪光弹来了
    // 就该躲, 所以放在 AnyAimControlPathActive 早退之前。
    if (config.anti_flash.enabled) {
        FCameraProjection af_camera{};
        BuildCameraProjection(self.CameraLocation, self.CameraRotation, self.Fov, af_camera);
        const AntiFlashSteer steer = AntiFlashTick(config.anti_flash,
                                                   reader.GetItems(),
                                                   self,
                                                   af_camera,
                                                   screen_w,
                                                   screen_h,
                                                   GameState::NowMs());
        if (steer.just_engaged) {
            g_gyro_reader_override.store(true, std::memory_order_release);
            // 接管第一帧清掉自瞄/压枪内部状态；下面的 engaged 分支负责暂停 HF 并写入
            // 本拍背闪量。
            ResetAimControlsLocked();
        }
        if (steer.engaged) {
            g_gyro_reader_override.store(true, std::memory_order_release);
            PublishGyroHiFreqInactive();
            BeginGyroFrameLocked();
            ApplyAntiFlashSteer(config, steer);
            CommitGyroFrameLocked();
            return;  // 背闪接管本帧视角,不跑自瞄链路
        }
        g_gyro_reader_override.store(false, std::memory_order_release);
        if (steer.released) {
            // 背闪放开:本帧起不再由背闪写入。帧复位已经把上一帧的转身量清掉,
            // 无需(也不应)在这里再写零 —— 本帧下面的自瞄链路若有目标会正常写入,
            // 提前写零反而多打一次 ioctl。
            ResetGyroRecoilLatch();
        }
    } else {
        g_gyro_reader_override.store(false, std::memory_order_release);
        ResetAntiFlash();
    }

    if (!AnyAimControlPathActive(config)) {
        PublishInactiveControlStatus(screen_w, screen_h);
        // Same invariant as above: all-aim-off must stop the hi-freq loop now,
        // not 200ms later, otherwise it overrides the zero-gyro just sent.
        PublishGyroHiFreqInactive();
        ResetAimControlsLocked();
        commit_reader_gyro();
        return;
    }

    AimControlFrame frame = BuildAimControlFrame(drv, reader, config, self, screen_w, screen_h);
    PublishAimControlStatus(config, self, frame, screen_w, screen_h);
    ExecuteAimOutputs(config, self, frame, screen_w, screen_h);
    commit_reader_gyro();
}

void ResetAimControls() {
    g_gyro_reader_override.store(false, std::memory_order_release);
    PublishGyroHiFreqInactive();
    std::lock_guard<std::mutex> control_lock(g_control_mtx);
    ResetAimControlsLocked();
}

void SetGyroHiFreqActive(bool running) {
    {
        // Change the predicate while holding the same mutex used by the waiter.
        // Otherwise stop can notify between the predicate check and wait(),
        // leaving Shutdown blocked in join() forever.
        std::lock_guard<std::mutex> lock(g_gyro_hf_mtx);
        g_gyro_hf_running.store(running, std::memory_order_relaxed);
        if (!running) {
            g_gyro_hf.active = false;
            g_gyro_hf.refresh_camera_each_tick = false;
            g_gyro_hf.refresh_target_each_tick = false;
        }
    }
    if (!running) {
        g_gyro_reader_override.store(false, std::memory_order_release);
        g_gyro_hf_cv.notify_all();
        std::lock_guard<std::mutex> control_lock(g_control_mtx);
        ZeroGyroOutputLocked();
        ResetGyroRecoilLatch();
    }
}

bool WaitForGyroHiFreqWork(bool active_last_tick) {
    std::unique_lock<std::mutex> lock(g_gyro_hf_mtx);
    // ZEN _Z6AimBotPv 循环节拍 @0x4f5208:
    //   MOV W9,#0x1F4 (500us) / MOV W8,#0xC350 (50000us) / CSEL W0,W9,W8,NE
    // 自瞄激活 500us(2kHz)、空闲 50ms —— 但**循环从不 park**。空闲那一拍照样
    // 执行帧复位 (0x4f618c), 这正是"没有目标就自动归零"的机制本身。
    //
    // Titan 旧实现在这里无限期 wait():目标消失 → 发布 inactive → 本线程是唯一
    // 的陀螺写者却就此挂起, 驱动侧永远停在最后一帧的非零注入量上。表现即用户报的
    // "没目标时视角被拖到最上方一直转圈, 挪屏幕无法恢复, 只有重新锁上目标(写入
    // 新值覆盖)才停"。改回 ZEN 的常转循环后, 空闲拍会把它清掉。
    //
    // 空闲拍的开销: CommitGyroFrameLocked 在归零已刷出后是纯布尔判断, 不打 ioctl。
    const auto period = std::chrono::microseconds(
        active_last_tick ? kGyroActivePeriodUs : kGyroIdlePeriodUs);
    g_gyro_hf_cv.wait_for(lock, period, [active_last_tick] {
        return !g_gyro_hf_running.load(std::memory_order_relaxed) ||
               (active_last_tick ? !g_gyro_hf.active : g_gyro_hf.active);
    });
    return g_gyro_hf_running.load(std::memory_order_relaxed);
}

// 非现读拍(目标点不重算时)按已发布速度做时间外推, 上限 50ms —— 发布点最多只有一个
// reader 周期那么旧, 超过就说明 reader 卡了, 再外推只会越推越离谱。
Vector3 ExtrapolateGyroTargetWorld(const GyroHiFreqState& s, uint64_t now_ms) {
    Vector3 target = s.target_world;
    if (!s.target_velocity_valid || !s.target_velocity.IsFinite() ||
        now_ms < s.publish_ms) {
        return target;
    }

    constexpr float kMaxExtrapolateSec = 0.050f;
    const float dt =
        std::min(static_cast<float>(now_ms - s.publish_ms) * 0.001f,
                 kMaxExtrapolateSec);
    if (dt <= 0.0f) {
        return target;
    }
    target.x += s.target_velocity.x * dt;
    target.y += s.target_velocity.y * dt;
    target.z += s.target_velocity.z * dt;
    return target.IsFinite() ? target : s.target_world;
}

bool ReadSystemGyroTargetVelocity(BaseRW* drv, uintptr_t actor, Vector3& out_velocity) {
    out_velocity = {};
    if (!drv || !UE4::Offsets::Address::IsValid(actor)) {
        return false;
    }
    // anonx sub_4D7988 0x4DB794..0x4DB7E0 / 0x4DE254..0x4DE29C。
    // 0x4D9B54 随后对 +0x158 返回向量求长度并用 <1 判断静止，证明该字段是
    // ComponentVelocity，而不是世界位置。
    const uintptr_t root_component = drv->read<uintptr_t>(
        actor + UE4::Offsets::AActor::RootComponent);
    if (!UE4::Offsets::Address::IsValid(root_component) ||
        !drv->readv(root_component + UE4::Offsets::USceneComponent::ComponentVelocity,
                    &out_velocity,
                    sizeof(out_velocity))) {
        out_velocity = {};
        return false;
    }
    constexpr float kMaxSaneVelocity = 500000.0f;
    return out_velocity.IsFinite() &&
           std::fabs(out_velocity.x) <= kMaxSaneVelocity &&
           std::fabs(out_velocity.y) <= kMaxSaneVelocity &&
           std::fabs(out_velocity.z) <= kMaxSaneVelocity;
}

// 每一拍在**原始**目标点上重算 predict-lead: 相机是现读的, 目标前置量也必须是现算的。
// 只重放 reader 那一刻算好的 target_world, 等于把一个几十毫秒前的预测点在 20~30 拍里
// 反复注入 —— 目标横移时误差是单向累积的, 表现就是"硬锁锁空气"。
Vector3 ResolveGyroTargetWorld(BaseRW* drv,
                               const GyroHiFreqState& s,
                               uint64_t now_ms) {
    if (!s.refresh_target_each_tick) {
        return ExtrapolateGyroTargetWorld(s, now_ms);
    }

    Vector3 velocity = s.target_velocity;
    bool velocity_valid = s.target_velocity_valid && velocity.IsFinite();
    // kind==1 才是 pawn(见 MakeAimTargetKey); 道具/大招目标没有 ComponentVelocity 可读。
    const uint8_t target_kind = static_cast<uint8_t>(s.target_key >> 56);
    if (target_kind == 1 && UE4::Offsets::Address::IsValid(s.target_actor_address)) {
        Vector3 live_velocity{};
        if (ReadSystemGyroTargetVelocity(drv, s.target_actor_address, live_velocity)) {
            velocity = live_velocity;
            velocity_valid = true;
        }
    }
    const Vector3 raw_target = s.raw_target_world.IsFinite()
        ? s.raw_target_world
        : s.target_world;
    return ApplyReferencePrediction(raw_target,
                                    s.self.position,
                                    velocity,
                                    velocity_valid,
                                    s.aim.predict);
}

bool RefreshGyroCamera(BaseRW* drv, GyroSelfSnapshot& self) {
    FSelfData live{};
    live.ControllerAddress = self.controller_address;
    live.Position = self.position;
    live.CameraLocation = self.camera_location;
    live.CameraManagerAddress = self.camera_manager_address;
    live.CameraYaw = self.camera_yaw;
    live.CameraPitch = self.camera_pitch;
    live.Fov = self.fov;
    live.bCameraValid = self.camera_valid;
    if (!FDataReader::RefreshRenderCamera(drv, live)) {
        return false;
    }
    self.camera_location = live.CameraLocation;
    self.camera_yaw = live.CameraYaw;
    self.camera_pitch = live.CameraPitch;
    self.fov = live.Fov;
    self.camera_valid = true;
    return true;
}

bool ReadGyroFiringState(BaseRW* drv,
                         uintptr_t pawn_address,
                         bool& out_firing) {
    out_firing = false;
    if (!drv || !UE4::Offsets::Address::IsValid(pawn_address)) {
        return false;
    }
    uint8_t state = 0;
    if (!drv->readv(pawn_address + UE4::Offsets::SGBaseCharacter::CachedWeaponState,
                    &state,
                    sizeof(state))) {
        return false;
    }
    out_firing =
        UE4::Offsets::AShooterCharacter::IsWeaponStateFiring(state);
    return true;
}

AimGateDecision ResolveGyroLiveFireGate(BaseRW* drv,
                                        const GyroHiFreqState& s,
                                        uint64_t now_ms) {
    AimGateDecision gate = s.gate;
    bool live_firing = false;
    const bool live_read =
        ReadGyroFiringState(drv, s.self.pawn_address, live_firing);
    if (live_read) {
        gate.effective_firing = live_firing;
    }

    if (gate.effective_firing) {
        if (!g_gyro_live_fire.active ||
            g_gyro_live_fire.pawn_address != s.self.pawn_address) {
            const uint64_t published_elapsed = s.gate.effective_firing
                ? s.gate.firing_elapsed_ms
                : 0;
            g_gyro_live_fire.active = true;
            g_gyro_live_fire.pawn_address = s.self.pawn_address;
            g_gyro_live_fire.started_ms = now_ms >= published_elapsed
                ? now_ms - published_elapsed
                : now_ms;
        }
        gate.firing_elapsed_ms = now_ms >= g_gyro_live_fire.started_ms
            ? now_ms - g_gyro_live_fire.started_ms
            : 0;
    } else {
        g_gyro_live_fire.Reset();
        gate.firing_elapsed_ms = 0;
    }

    // 与 aim_gate.cpp 里 ComputeAimGate 的过滤逻辑保持一致：magnetic_aim_fallback
    // 传的是磁扳机开关配置(bool)，不是运行时"磁扳机正在触发"，只在不看开火信号的
    // aim_trigger 档位下放行。否则 FireOnly + 磁扳机开关 = 持续锁定，与用户选择相悖。
    // 见 aim_gate.cpp 该分支的完整说明。
    const bool magnetic_fallback_active =
        gate.magnetic_aim_fallback && !AimTriggerUsesFiring(s.aim.aim_trigger);
    gate.aim_fire_gate = gate.effective_firing ||
                         magnetic_fallback_active ||
                         gate.ultimate_aim_fallback;
    const bool scoped = s.self.aiming ||
        (std::isfinite(s.self.fov) && s.self.fov > 1.0f && s.self.fov < 60.0f);
    gate.aim_trigger_allow = ShouldStartAim(s.aim.aim_trigger,
                                            scoped,
                                            s.self.crouched,
                                            gate.aim_fire_gate);
    if (s.aim.aim_trigger == EAimTriggerMode::ScopeOnly &&
        gate.ultimate_aim_fallback) {
        gate.aim_trigger_allow = true;
    }
    gate.aim_target_effective =
        gate.has_target && gate.aim_trigger_allow && !gate.aim_switch_delay_active;
    gate.gyro_aim_path_open =
        gate.gyro_output_enabled && gate.aim_trigger_allow;
    return gate;
}

bool IsIsoBallTargetLive(BaseRW* drv, const GyroHiFreqState& state) {
    if (state.target_skill_kind !=
        static_cast<uint8_t>(ESkillItemKind::IsoBall)) {
        return true;
    }
    return IsIsoBallActorLive(drv,
                              state.target_actor_address,
                              state.target_actor_entry_address);
}

bool IsBlindEyeTargetLive(BaseRW* drv, const GyroHiFreqState& state) {
    if (!state.target_is_blind_eye) {
        return true;
    }
    return IsBlindEyeActorLive(drv,
                               state.target_actor_address,
                               state.target_actor_entry_address);
}

bool IsBombCarTargetLive(BaseRW* drv, const GyroHiFreqState& state) {
    if (!state.target_is_bomb_car) {
        return true;
    }
    return IsBombCarActorLive(drv,
                              state.target_actor_address,
                              state.target_actor_entry_address);
}

bool RunGyroHiFreqTick(BaseRW* drv) {
    // ZEN 帧复位 @0x4F618C 只清本地 gyro 包；到 0x4FB69C/0x4FB878 才提交本拍
    // 最终状态。Titan 也在持有 control 锁后执行 Begin -> RunGyro -> Commit，保证连续
    // 锁定只写非零最终包，而无输出拍只写一次 disabled+zero。
    GyroHiFreqState s;
    {
        std::lock_guard<std::mutex> lock(g_gyro_hf_mtx);
        s = g_gyro_hf;
    }
    const uint64_t now = GameState::NowMs();
    const bool stale = now >= s.publish_ms && (now - s.publish_ms) > 200;
    const bool iso_ball_live = IsIsoBallTargetLive(drv, s);
    const bool blind_eye_live = IsBlindEyeTargetLive(drv, s);
    const bool bomb_car_live = IsBombCarTargetLive(drv, s);
    const bool active = s.active && !stale && drv != nullptr &&
                        iso_ball_live && blind_eye_live && bomb_car_live;

    if (s.active &&
        (stale || !iso_ball_live || !blind_eye_live || !bomb_car_live)) {
        std::lock_guard<std::mutex> lock(g_gyro_hf_mtx);
        if (g_gyro_hf.publish_ms == s.publish_ms) {
            g_gyro_hf.active = false;
            g_gyro_hf.refresh_camera_each_tick = false;
            g_gyro_hf.refresh_target_each_tick = false;
            g_gyro_hf.target_actor_address = 0;
            g_gyro_hf.target_actor_entry_address = 0;
            g_gyro_hf.target_skill_kind = 0;
            g_gyro_hf.target_is_blind_eye = false;
            g_gyro_hf.target_is_bomb_car = false;
            g_gyro_hf.target_key = 0;
            g_gyro_hf.target_part = -1;
        }
        g_gyro_hf_cv.notify_one();
    }

    if (g_gyro_reader_override.load(std::memory_order_acquire)) {
        g_gyro_live_fire.Reset();
        return false;
    }

    if (active) {
        GyroSelfSnapshot self = s.self;
        const AimGateDecision live_gate = ResolveGyroLiveFireGate(drv, s, now);
        const bool aim_effective =
            live_gate.gyro_aim_path_open && live_gate.aim_target_effective;
        bool camera_ready = !aim_effective || self.camera_valid;
        if (aim_effective && s.refresh_camera_each_tick) {
            // ZEN _Z6AimBotPv @0x4f4f0c 是独立线程，循环睡眠在 0x4f5208:
            // MOV W9,#0x1F4 / MOV W8,#0xC350 / CSEL W0,W9,W8,NE
            // → 自瞄激活 500us(2kHz)、空闲 50ms。每一拍在 mtx.unlock()(0x4f5ba4)
            // 之后把栈上 ViewInfo 清零(0x4f5bb8-0x4f5bd4)，再
            // driver::read(cam+0x1BE0, &local, 0x28) 现读 40 字节(0x4f5be8)，
            // 并把这个栈局部按引用传给 AimBotAuto(0x4fc66c，其唯一调用点)。
            // 即：相机不是复用已发布的全局，而是每拍现读。所以 2kHz 下也不能
            // 拿 render/reader 线程发布的相机凑数 —— 那是重复注入 120Hz 旧误差。
            camera_ready = RefreshGyroCamera(drv, self);
        }
        if (camera_ready) {
            float yaw_error = 0.0f;
            float pitch_error = 0.0f;
            if (aim_effective) {
                // 现读相机就必须配现算目标点, 两者时间基准要一致。
                const Vector3 target_world = ResolveGyroTargetWorld(drv, s, now);
                const FRotator target = VectorToRotator(target_world - self.camera_location);
                yaw_error = DeltaAngleDeg(target.Yaw, self.camera_yaw);
                pitch_error = DeltaAngleDeg(target.Pitch, self.camera_pitch);
            }
            std::lock_guard<std::mutex> control_lock(g_control_mtx);
            if (g_gyro_reader_override.load(std::memory_order_acquire)) {
                return false;
            }
            BeginGyroFrameLocked();
            RunGyro(s.config, self, s.aim, s.full_circle, s.recoil, live_gate,
                    yaw_error, pitch_error, s.target_key, s.target_part, s.screen_w);
            CommitGyroFrameLocked();
        } else {
            // 相机没读到 = 本帧不输出。帧复位已经把驱动侧清零, 这里只需复位后坐力
            // 闩(ZEN 空闲拍同样重置 aimcount @0x4f5224)。
            std::lock_guard<std::mutex> control_lock(g_control_mtx);
            if (g_gyro_reader_override.load(std::memory_order_acquire)) {
                return false;
            }
            BeginGyroFrameLocked();
            ResetGyroRecoilLatch();
            CommitGyroFrameLocked();
        }
    } else {
        // 空闲拍:帧复位已完成归零, 不再需要"写零直到成功"的重试 —— 归零是每拍
        // 的默认结果, 不是一次性事件。
        g_gyro_live_fire.Reset();
        std::lock_guard<std::mutex> control_lock(g_control_mtx);
        if (g_gyro_reader_override.load(std::memory_order_acquire)) {
            return false;
        }
        BeginGyroFrameLocked();
        ResetGyroRecoilLatch();
        CommitGyroFrameLocked();
    }
    return active;
}

} // namespace titan::codv
