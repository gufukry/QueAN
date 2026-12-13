#pragma once

// 背闪(AntiFlash) —— 移植自 ZEN。
// 检测敌方闪光弹 actor → 按英雄延迟 timing → 转身背对 → 保持 ReturnDelay → 插值回正。
//
// 权威依据: docs/antiflash/40_gyro_path_true_algorithm.md (陀螺路径逐指令订正)
//           docs/antiflash/20_SPEC_consolidated.md (配置/类名/UI; §4.2 只对触摸路径成立)
//   触发端 ZEN sub_410498CF0 @0x4104AC050-0x4104AC474 (ESP 巨函数 actor 循环)
//   执行端 ZEN sub_4104B43C0 (自瞄引擎主循环, 与自瞄共用输出通道)
//
// 【重要】ZEN 有三条输出路径 (dword_410DC2B78: 0=陀螺 / 1=天堂触摸 / 2=写入触摸),
// 算法**完全不同**。Titan 走陀螺, 因此本模块实现的是 loc_4104B4798 那条:
//   step = clamp_to(Speed*3) of (|delta| / FOV分档系数 * 3.0), 逐轴独立, 到位阈值 0.8°
// 而不是触摸路径 (loc_4104B4538) 的 delta/Speed + 向量等比夹紧 maxStep + 0.2° 阈值。
// 两者步长量级差约 20 倍 —— 误用触摸公式的表现就是"转得极慢、对不准"。
//
// 【本模块不碰驱动】只产出"本帧该注入多少" (已含 FOV 分档, 因为它参与步长公式)。
// 余下的 ×(100/GyroSens) 与 orientation 由 control_runtime 统一执行。
// ZEN 陀螺路径**没有** GlobalMult 这一乘。

#include "../game/types.h"
#include "../state/cheat_state.h"
#include "../utils/game_math.h"

#include <cstdint>
#include <unordered_map>

namespace titan::codv {

// 背闪状态机。ZEN §4.3 的 state 语义: 转向中 → 保持 → 回正。
enum class EAntiFlashState : uint8_t {
    Idle = 0,      // 无待处理闪光弹
    Pending = 1,   // 已识别闪光弹, 等待该英雄的 timing 延迟到点
    Turning = 2,   // 正在转向目标 yaw
    Holding = 3,   // 已到位, 保持 ReturnDelay 毫秒
    Returning = 4  // 插值回正到原始朝向
};

// 本帧的转向请求。已含 FOV 分档除法与 Speed*3 上限钳制(见 40_ §2.2),
// 调用方只需再乘 (100/GyroSens) 并做 orientation。
//
// 注意 engaged==true 且两个 step 都为 0 是**正常状态**(到位/保持期):
// ZEN 此时显式写 (0,0) 到驱动 —— 陀螺是持续注入量, 不写零就会一直转。
struct AntiFlashSteer {
    bool  engaged = false;      // 背闪是否接管本帧视角(自瞄应让路)
    bool  just_engaged = false; // 本帧刚接管 → 调用方停自瞄【一次】
    bool  released = false;     // 本帧刚放开 → 调用方需把驱动归零【一次】
    float yaw_step_deg = 0.f;   // 本帧 yaw 注入量
    float pitch_step_deg = 0.f; // 本帧 pitch 注入量
};

// 供 UI / 调试读取的运行态快照。
struct AntiFlashStatus {
    EAntiFlashState state = EAntiFlashState::Idle;
    int   hero_index = 0;   // 1..6, 0=无。见 §2 类名表
    float target_yaw = 0.f;
    float target_pitch = 0.f;
    float origin_yaw = 0.f;
    float origin_pitch = 0.f;
    uint64_t state_since_ms = 0;
    bool  active = false;
};

// 每帧驱动。返回本帧的注入请求。
//
// items   —— reader 的 KnownItems (ClassName/SkillKind/TeamSide/Position/Velocity/事件)
// camera  —— 已构建的投影(算闪光弹屏幕 X 定转身方向)
// now_ms  —— GameState::NowMs(), 与 FItemData::FirstSeenMs 同源
//
// 陀螺路径的步长公式不含帧率项(那是触摸路径的 fps*0.025), 故不再收 fps。
AntiFlashSteer AntiFlashTick(const AntiFlashCheats& cfg,
                             const std::unordered_map<uintptr_t, FItemData>& items,
                             const FSelfData& self,
                             const FCameraProjection& camera,
                             float screen_w,
                             float screen_h,
                             uint64_t now_ms);

// 复位(自机失效/死亡/功能关闭)。调用方随后应把驱动归零。
void ResetAntiFlash();

AntiFlashStatus GetAntiFlashStatus();
bool AntiFlashActive();

} // namespace titan::codv
