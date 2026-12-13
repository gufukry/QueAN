#pragma once

#include "../state/cheat_state.h"

#include <cstdint>
#include <functional>

namespace titan::codv {

// 扳机为什么没在开火。RunTrigger 每帧沿它自己的闸门链依次判定并发布,
// UI 据此给一句话解释——以前这条链只往 logcat 打 WARN,用户在屏幕上什么都看不到,
// 表现就是"开了扳机点了没反应"。
enum class ETriggerBlockReason : int {
    None = 0,          // 闸门全通,扳机在跑
    Disabled,          // 未开启扳机 / 未开启自动扳机
    HeldItem,          // 手持非枪(刀 / spike / 技能道具),扳机被整帧停用
    ClickModeOff,      // 点击模式 = 不点击(click_mode==2)
    TouchPathClosed,   // 触摸输入通道未就绪(驱动触摸没起来,或通道被选成陀螺)
    StopTrigger,       // 仅急停扳机:人还在移动
    NoSpreadTrigger,   // 无扩散扳机:没开镜 / 开镜还没稳
    TouchOutputFailed, // 命中后驱动拒绝按下/抬起；不能显示为正在开火
};

struct ControlRuntimeStatus {
    int weapon_id = 0;
    int weapon_group = static_cast<int>(EWeaponAimGroup::Other);
    bool self_valid = false;
    bool has_target = false;
    bool effective_firing = false;
    bool aim_enabled = false;
    bool gyro_enabled = false;
    bool touch_enabled = false;
    int aim_trigger_mode = static_cast<int>(EAimTriggerMode::FireOnly);
    bool aim_trigger_allowed = false;
    bool gyro_aim_path_open = false;
    bool touch_aim_path_open = false;
    bool recoil_enabled = false;
    bool trigger_enabled = false;
    // 扳机闸门反馈(见 ETriggerBlockReason)。draw 层拿来在扳机页显示当前状态。
    int trigger_block_reason = static_cast<int>(ETriggerBlockReason::Disabled);
    // 扳机判定圈反馈:判定范围按目标距离缩放(远处敌人圈小、近处圈大),不是固定
    // 屏幕圈,所以这里发布的是"当前离准星最近的那个目标"当帧算出来的像素半径。
    // 场上没目标时为 0,draw 层此时不画圈。
    float trigger_radius_px = 0.0f;
    bool trigger_hit = false;
    // 手持大招/技能武器模式(治疗大招等，走 held_ultimate_weapon_mode 的角色自瞄)。
    // draw 层据此在 aim_circle_gun_only 下仍为大招绘制自瞄范围圈——大招不是空手近战，
    // 有真实瞄准辅助，用户需要看到它的吸附范围圈。
    bool held_ultimate_weapon_mode = false;
    // 手持"确定的近战/道具"(刀、spike 等已知非自瞄物,且 positively 读到了 id)。
    // draw 层据此在 aim_circle_gun_only 下隐藏自瞄圈——但只对确读到的黑名单 id 生效;
    // WeaponId==0/读不到时此值为 false,圈照常显示(fail-open,不做正向枪械分类门控)。
    bool held_known_non_aim_item = false;
    bool last_save_ok = false;
    uint64_t last_save_ms = 0;
    uint64_t last_update_ms = 0;
    // Reticleline 用：最近一次 BuildFrameTargetEval 选中目标在屏幕上的投影位置（像素）。
    // has_target=false 时这两个值无意义。
    float target_screen_x = 0.0f;
    float target_screen_y = 0.0f;
    // 自瞄圈半径反馈：BuildFrameTargetEval 实际 hard-gate 选敌用的屏幕像素半径，draw 层直接拿来
    // 画屏幕中心圈，做到「看到的圈 = 真正能吸的范围」。开镜取 scope_radius，腰射取 hip_radius。
    bool aiming_scoped = false;
    float effective_aim_radius_px = 0.0f;
    // 自瞄圈弹道落点偏移（像素，相对屏幕中心）。对齐 ZEN sub_4104B43C0
    // @0x4104B48E0：圈/准星画在「屏幕中心 + sub_410465E3C 返回偏移」。
    // 与压枪走同一条 ComputeRecoilScreenOffset（RecoilBaseData→像素），但取绝对偏移
    // （不取增量、不取反）。压枪数据无效/未持枪时归零 → 圈回到正中。
    float aim_circle_offset_x = 0.0f;
    float aim_circle_offset_y = 0.0f;
    // 实时调参反馈：当前生效的灵敏度链各级数值，UI 可以实时显示让用户调参时秒看。
};

ControlRuntimeStatus GetControlRuntimeStatusSnapshot();
void UpdateControlRuntimeStatus(const std::function<void(ControlRuntimeStatus&)>& update);
void UpdateControlRuntimeSaveStatus(bool ok, uint64_t save_ms);
void ResetControlRuntimeStatus(uint64_t update_ms);

} // namespace titan::codv
