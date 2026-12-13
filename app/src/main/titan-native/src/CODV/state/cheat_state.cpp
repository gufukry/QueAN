#include "cheat_state.h"
#include "cheat_state_schema.h"

#include <algorithm>
#include <cmath>
#include <tuple>

namespace {

bool Equals(const PlayerCheats& a, const PlayerCheats& b) {
    return titan::codv::schema::PlayerCheatsEquals(a, b);
}

bool Equals(const WorldCheats& a, const WorldCheats& b) {
    return std::tie(a.draw_spike, a.draw_spike_drop, a.draw_spike_status,
                    a.draw_spike_countdown, a.spike_icon, a.spike_distance,
                    a.spike_size, a.spike_panel_scale, a.spike_panel_x, a.spike_panel_y,
                    a.draw_throwable_projectile,
                    a.draw_material, a.draw_hack_pc, a.draw_code_door, a.debug_show_model,
                    a.debug_show_class, a.debug_model_refresh_ms) ==
           std::tie(b.draw_spike, b.draw_spike_drop, b.draw_spike_status,
                    b.draw_spike_countdown, b.spike_icon, b.spike_distance,
                    b.spike_size, b.spike_panel_scale, b.spike_panel_x, b.spike_panel_y,
                    b.draw_throwable_projectile,
                    b.draw_material, b.draw_hack_pc, b.draw_code_door, b.debug_show_model,
                    b.debug_show_class, b.debug_model_refresh_ms);
}

bool Equals(const MiscCheats& a, const MiscCheats& b) {
    return std::tie(a.debug_info, a.enable_esp, a.show_overlay_minimap, a.fps,
                    a.sniper_crosshair, a.dynamic_island,
                    a.dynamic_island_offset_y, a.early_warning, a.light_theme,
                    a.coordinate_decrypt_mode, a.coord_range) ==
           std::tie(b.debug_info, b.enable_esp, b.show_overlay_minimap, b.fps,
                    b.sniper_crosshair, b.dynamic_island,
                    b.dynamic_island_offset_y, b.early_warning, b.light_theme,
                    b.coordinate_decrypt_mode, b.coord_range);
}

bool Equals(const RadarCheats& a, const RadarCheats& b) {
    return std::tie(a.enabled, a.send_hz, a.web_fps,
                    a.radar_x, a.radar_y, a.radar_size, a.radar_scale,
                    a.small_map_mode, a.radar_agent_icon, a.radar_icon_size) ==
           std::tie(b.enabled, b.send_hz, b.web_fps,
                    b.radar_x, b.radar_y, b.radar_size, b.radar_scale,
                    b.small_map_mode, b.radar_agent_icon, b.radar_icon_size);
}

bool Equals(const RecoilWeaponCheats& a, const RecoilWeaponCheats& b) {
    return std::tie(a.enabled, a.strength, a.delay_ms) ==
           std::tie(b.enabled, b.strength, b.delay_ms);
}

bool Equals(const RecoilWeaponConfig& a, const RecoilWeaponConfig& b) {
    if (a.ui_group != b.ui_group) return false;
    for (size_t i = 0; i < kWeaponAimGroupCount; ++i) {
        if (!Equals(a.groups[i], b.groups[i])) return false;
    }
    return true;
}

bool Equals(const InputChannelConfig& a, const InputChannelConfig& b) {
    return std::tie(a.aim, a.recoil, a.trigger) ==
           std::tie(b.aim, b.recoil, b.trigger);
}

bool Equals(const AimResponseCurve& a, const AimResponseCurve& b) {
    if (a.enabled != b.enabled || a.bezier != b.bezier || a.bezier_handles != b.bezier_handles || a.order != b.order ||
        a.node_count != b.node_count) {
        return false;
    }
    for (int i = 0; i < a.node_count; ++i) {
        if (a.nodes_x[i] != b.nodes_x[i]) return false;
        if (a.nodes_y[i] != b.nodes_y[i]) return false;
    }
    return true;
}

bool Equals(const AimWeaponCheats& a, const AimWeaponCheats& b) {
    if (!(std::tie(a.enabled, a.range, a.aim_speed, a.aim_bone, a.aim_parts,
                    a.max_aim_distance,
                    a.aim_destroyable_props, a.aim_iso_ball, a.aim_ultimate_item,
                    a.hip_radius,
                    a.scope_radius, a.shotgun_max_dist, a.shotgun_full_circle,
                    a.aim_target_priority,
                    a.predict, a.switch_delay_ms, a.target_dropout_grace_ms, a.box_aim, a.aim_trigger,
                    a.show_aim_circle, a.stop_aim, a.draw_reticle,
                    a.draw_crosshair, a.draw_reticleline,
                    a.cover_no_aim) ==
           std::tie(b.enabled, b.range, b.aim_speed, b.aim_bone, b.aim_parts,
                    b.max_aim_distance,
                    b.aim_destroyable_props, b.aim_iso_ball, b.aim_ultimate_item,
                    b.hip_radius,
                    b.scope_radius, b.shotgun_max_dist, b.shotgun_full_circle,
                    b.aim_target_priority,
                    b.predict, b.switch_delay_ms, b.target_dropout_grace_ms, b.box_aim, b.aim_trigger,
                    b.show_aim_circle, b.stop_aim, b.draw_reticle,
                    b.draw_crosshair, b.draw_reticleline,
                    b.cover_no_aim))) {
        return false;
    }
    return Equals(a.response_curve, b.response_curve);
}

bool Equals(const AimWeaponConfig& a, const AimWeaponConfig& b) {
    if (std::tie(a.use_group_config, a.ui_group, a.gyro_sensitivity, a.global_aim_mult) !=
        std::tie(b.use_group_config, b.ui_group, b.gyro_sensitivity, b.global_aim_mult)) {
        return false;
    }
    for (size_t i = 0; i < kWeaponAimGroupCount; ++i) {
        if (!Equals(a.groups[i], b.groups[i])) return false;
    }
    return true;
}

bool Equals(const GyroCheats& a, const GyroCheats& b) {
    return std::tie(a.enabled, a.range, a.aim_speed, a.aim_bone,
                    a.max_aim_distance, a.fire_only_gyro, a.recoil_control,
                    a.invert_gyro_x, a.invert_gyro_y, a.gyro_orientation,
                    a.gyro_auto_orient, a.gyro_swap_xy) ==
           std::tie(b.enabled, b.range, b.aim_speed, b.aim_bone,
                    b.max_aim_distance, b.fire_only_gyro, b.recoil_control,
                    b.invert_gyro_x, b.invert_gyro_y, b.gyro_orientation,
                    b.gyro_auto_orient, b.gyro_swap_xy);
}

bool Equals(const TouchCheats& a, const TouchCheats& b) {
    return std::tie(a.enabled, a.show_touch_point, a.hide_touch_range_circle,
                    a.invert_x, a.invert_y, a.touch_x,
                    a.touch_y, a.touch_size, a.touch_range, a.aim_speed,
                    a.fire_only_touch, a.recoil_control,
                    a.recoil_only, a.max_step,
                    a.filter_strength) ==
           std::tie(b.enabled, b.show_touch_point, b.hide_touch_range_circle,
                    b.invert_x, b.invert_y, b.touch_x,
                    b.touch_y, b.touch_size, b.touch_range, b.aim_speed,
                    b.fire_only_touch, b.recoil_control,
                    b.recoil_only, b.max_step,
                    b.filter_strength);
}

bool Equals(const TriggerCheats& a, const TriggerCheats& b) {
    return std::tie(a.enabled, a.auto_trigger, a.magnetic_trigger, a.release_to_fire,
                    a.stop_trigger, a.no_spread_trigger, a.head_trigger,
                    a.click_mode, a.fire_x, a.fire_y, a.fire_random_radius,
                    a.trigger_radius_percent, a.head_radius_px, a.trigger_delay_ms,
                    a.fire_time_ms, a.fire_interval_ms, a.trigger_bone,
                    a.trigger_parts, a.bone_mask) ==
           std::tie(b.enabled, b.auto_trigger, b.magnetic_trigger, b.release_to_fire,
                     b.stop_trigger, b.no_spread_trigger, b.head_trigger,
                    b.click_mode, b.fire_x, b.fire_y, b.fire_random_radius,
                    b.trigger_radius_percent, b.head_radius_px, b.trigger_delay_ms,
                    b.fire_time_ms, b.fire_interval_ms, b.trigger_bone,
                    b.trigger_parts, b.bone_mask);
}

bool Equals(const TriggerWeaponConfig& a, const TriggerWeaponConfig& b) {
    if (a.use_group_config != b.use_group_config || a.ui_group != b.ui_group) return false;
    for (size_t i = 0; i < kWeaponAimGroupCount; ++i) {
        if (!Equals(a.groups[i], b.groups[i])) return false;
    }
    return true;
}

bool Equals(const PhysxCheats& a, const PhysxCheats& b) {
    return std::tie(a.enabled, a.use_line_of_sight, a.debug_hint,
                    a.refresh_interval_ms,
                    a.draw_debug_mesh, a.debug_mesh_radius_cm, a.dynamic_smoke) ==
           std::tie(b.enabled, b.use_line_of_sight, b.debug_hint,
                    b.refresh_interval_ms,
                    b.draw_debug_mesh, b.debug_mesh_radius_cm, b.dynamic_smoke);
}

bool Equals(const SkillCheats& a, const SkillCheats& b) {
    return std::tie(a.destroyable, a.flash, a.damage, a.utility, a.smoke, a.iso_ball,
                    a.exp_ball, a.pickup_weapon, a.text_size, a.destroyable_enemy_color,
                    a.destroyable_team_color, a.flash_enemy_color, a.flash_team_color,
                    a.damage_enemy_color, a.damage_team_color, a.utility_enemy_color,
                    a.utility_team_color, a.smoke_enemy_color, a.smoke_team_color,
                    a.iso_ball_enemy_color, a.iso_ball_team_color, a.exp_ball_enemy_color,
                    a.exp_ball_team_color, a.pickup_weapon_color) ==
           std::tie(b.destroyable, b.flash, b.damage, b.utility, b.smoke, b.iso_ball,
                    b.exp_ball, b.pickup_weapon, b.text_size, b.destroyable_enemy_color,
                    b.destroyable_team_color, b.flash_enemy_color, b.flash_team_color,
                    b.damage_enemy_color, b.damage_team_color, b.utility_enemy_color,
                    b.utility_team_color, b.smoke_enemy_color, b.smoke_team_color,
                    b.iso_ball_enemy_color, b.iso_ball_team_color, b.exp_ball_enemy_color,
                    b.exp_ball_team_color, b.pickup_weapon_color);
}

bool Equals(const AntiFlashCheats& a, const AntiFlashCheats& b) {
    return std::tie(a.enabled, a.skip_team, a.angle, a.speed, a.return_delay,
                    a.pitch_random, a.custom_timing, a.phoenix_timing, a.breach_timing,
                    a.yoru_timing, a.kayo_low_timing, a.kayo_high_timing,
                    a.kayo_collision_timing, a.skye_timing, a.vyse_timing) ==
           std::tie(b.enabled, b.skip_team, b.angle, b.speed, b.return_delay,
                    b.pitch_random, b.custom_timing, b.phoenix_timing, b.breach_timing,
                    b.yoru_timing, b.kayo_low_timing, b.kayo_high_timing,
                    b.kayo_collision_timing, b.skye_timing, b.vyse_timing);
}

bool Equals(const WeaponSensCorrection& a, const WeaponSensCorrection& b) {
    return std::tie(a.sc10103, a.sc10201, a.sc10202, a.sc10401, a.sc10403,
                    a.sc10404, a.sc10601, a.sc10602, a.sc10105, a.sc10402) ==
           std::tie(b.sc10103, b.sc10201, b.sc10202, b.sc10401, b.sc10403,
                    b.sc10404, b.sc10601, b.sc10602, b.sc10105, b.sc10402);
}

} // namespace

bool CheatConfigEquals(const CheatConfig& lhs, const CheatConfig& rhs) {
    return Equals(lhs.player, rhs.player) &&
           Equals(lhs.world, rhs.world) &&
           Equals(lhs.misc, rhs.misc) &&
           Equals(lhs.radar, rhs.radar) &&
           Equals(lhs.input, rhs.input) &&
           Equals(lhs.aim_weapon, rhs.aim_weapon) &&
           Equals(lhs.gyro, rhs.gyro) &&
           Equals(lhs.touch, rhs.touch) &&
           Equals(lhs.trigger, rhs.trigger) &&
           Equals(lhs.trigger_weapon, rhs.trigger_weapon) &&
           Equals(lhs.recoil_weapon, rhs.recoil_weapon) &&
           Equals(lhs.physx, rhs.physx) &&
           Equals(lhs.skill, rhs.skill) &&
           Equals(lhs.anti_flash, rhs.anti_flash) &&
           Equals(lhs.weapon_sc, rhs.weapon_sc) &&
           std::tie(lhs.show_aim_circle, lhs.aim_circle_gun_only, lhs.show_center_dot,
                    lhs.show_trigger_circle) ==
           std::tie(rhs.show_aim_circle, rhs.aim_circle_gun_only, rhs.show_center_dot,
                    rhs.show_trigger_circle);
}

AimWeaponCheats AimWeaponConfigFromGyro(const GyroCheats& gyro) {
    AimWeaponCheats out{};
    out.enabled = true;
    out.range = gyro.range;
    // 与 AimWeaponCheats::aim_speed 的 Titan 兼容默认一致；0/负值回落 40。
    out.aim_speed = (gyro.aim_speed > 0.001f) ? gyro.aim_speed : 40.0f;
    out.aim_bone = gyro.aim_bone;
    out.max_aim_distance = gyro.max_aim_distance;
    // 这里**不能**再硬钉 Force:本函数是 runtime_config.cpp:1386 给全部 9 组做的种子,
    // 硬钉会把 AimWeaponCheats::aim_trigger 的出厂档(ZEN LockMode 默认 0=开火)整个吃掉,
    // 让新装用户一律拿到强锁。留空 = 沿用 out{} 的 NSDMI 默认。
    return out;
}

const char* WeaponAimGroupKey(EWeaponAimGroup group) {
    switch (group) {
        case EWeaponAimGroup::Pistol: return "Pistol";
        case EWeaponAimGroup::Shotgun: return "Shotgun";
        case EWeaponAimGroup::SMG: return "SMG";
        case EWeaponAimGroup::LMG: return "LMG";
        case EWeaponAimGroup::Justice: return "Justice";
        case EWeaponAimGroup::Guardian: return "Guardian";
        case EWeaponAimGroup::Rifle: return "Rifle";
        case EWeaponAimGroup::Sniper: return "Sniper";
        case EWeaponAimGroup::Other: return "Other";
    }
    return "Other";
}

const char* WeaponAimGroupDisplayName(EWeaponAimGroup group) {
    switch (group) {
        case EWeaponAimGroup::Pistol: return "手枪";
        case EWeaponAimGroup::Shotgun: return "霰弹枪";
        case EWeaponAimGroup::SMG: return "冲锋枪";
        case EWeaponAimGroup::LMG: return "机枪";
        case EWeaponAimGroup::Justice: return "正义";
        case EWeaponAimGroup::Guardian: return "戍卫";
        case EWeaponAimGroup::Rifle: return "步枪";
        case EWeaponAimGroup::Sniper: return "狙击枪";
        case EWeaponAimGroup::Other: return "大招";
    }
    return "大招";
}

EWeaponAimGroup ResolveWeaponAimGroup(int weapon_id) {
    switch (weapon_id) {
        case 10105: case 10107:
            return EWeaponAimGroup::Justice;
        // 分组按**弹道/自瞄手感**归类,不是游戏商店分类:
        //   短炮(10102) 是散射霰弹手枪 → 霰弹枪组(吃 ShotgunMaxDist / 全圆锁);
        //   狂怒(10103) 是全自动连发手枪 → 冲锋枪组。
        // 两者曾被误并进手枪组,导致它们吃错了一整套每枪参数。
        case 10101: case 10104: case 10109:
            return EWeaponAimGroup::Pistol;
        case 10102: case 10301: case 10302:
            return EWeaponAimGroup::Shotgun;
        case 10103: case 10201: case 10202:
            return EWeaponAimGroup::SMG;
        case 10601: case 10602:
            return EWeaponAimGroup::LMG;
        case 10402:
            return EWeaponAimGroup::Guardian;
        case 10401: case 10403: case 10404:
            return EWeaponAimGroup::Rifle;
        case 10501: case 10502: case 10503: case 10504:
            return EWeaponAimGroup::Sniper;
        default:
            return EWeaponAimGroup::Other;
    }
}

namespace {

// 火器 id 波段。梯子上的枪全部落在 101xx-106xx 六个前缀内(手枪/冲锋/霰弹/步枪/狙击/机枪),
// 已知的非火器 id 全部在波段外(刀 10901/10902、10905、spike 100001)。波段**内**但不在梯子上
// 的 id 当作"版本新增的枪"继续 fail-open,只有波段外才算确读到的非火器。
constexpr bool IsFirearmIdBand(int weapon_id) {
    return weapon_id >= 10100 && weapon_id < 10700;
}

// 合理 id 窗口。游戏内 id 都是 5 位 10xxx(spike 是 6 位 100001),撕裂/垃圾读出来的值远大于
// 这个量级。窗口外一律按"读不到"处理走 fail-open —— 一次坏读不能把整条自瞄掐死。
constexpr bool IsPlausibleWeaponId(int weapon_id) {
    return weapon_id > 0 && weapon_id < 1000000;
}

} // namespace

HeldWeaponClass ClassifyHeldWeapon(int weapon_id) {
    const EWeaponAimGroup group = ResolveWeaponAimGroup(weapon_id);  // 唯一数字梯子(= ZEN n7)
    if (group != EWeaponAimGroup::Other) {
        return {group, EHeldWeaponKind::Gun};  // 取代旧 IsRuntimeGunWeaponId 白名单
    }
    // 确读到一个非火器 id → KnownNonAim。旧实现只黑名单了 10901/10902/10905/100001
    // (刀 / spike / 爆能器),手持技能时读到的技能 WeaponID 不在名单上就落进 Unknown,
    // 于是 character_targets_enabled 放行、强锁档 ShouldStartAim 恒真 → 手持技能照样锁人。
    // 技能/大招在瓦里同样是一个 ASGBaseWeapon,WeaponID 非零且不在火器波段,故改判波段。
    // 白名单里的人物大招随后由 held_ultimate_weapon_mode(pawn+0x450 信号 / 名字 / 道具证据)
    // 重新放行,所以这里挡掉的只是"没登记权限的技能"。
    if (IsPlausibleWeaponId(weapon_id) && !IsFirearmIdBand(weapon_id)) {
        return {EWeaponAimGroup::Other, EHeldWeaponKind::KnownNonAim};
    }
    // WeaponId==0(天堂等驱动读不到)/ 垃圾读 / 波段内未登记的新枪 → fail-open。
    return {EWeaponAimGroup::Other, EHeldWeaponKind::Unknown};
}

EWeaponAimGroup ResolveFrameAimGroup(const HeldWeaponClass& held) {
    if (held.kind == EHeldWeaponKind::Gun) {
        return held.group;
    }
    // 未知 / 读不到 id 或已知非自瞄近战 → 默认枪械组 Rifle(fail-open)。近战最终会在
    // held_item_blocks_aim 处被 character_targets 门控挡掉,此处的组仅在放行时生效。
    return EWeaponAimGroup::Rifle;
}

const AimWeaponCheats& GetAimGroupConfig(const CheatConfig& config, EWeaponAimGroup group) {
    const int idx = static_cast<int>(group);
    if (idx < 0 || idx >= static_cast<int>(kWeaponAimGroupCount)) {
        return config.aim_weapon.groups[static_cast<size_t>(EWeaponAimGroup::Other)];
    }
    return config.aim_weapon.groups[static_cast<size_t>(group)];
}

AimWeaponCheats GetActiveAimConfig(const CheatConfig& config, int weapon_id) {
    AimWeaponCheats out;
    if (!config.aim_weapon.use_group_config) {
        out = AimWeaponConfigFromGyro(config.gyro);
    } else {
        out = GetAimGroupConfig(config, ResolveWeaponAimGroup(weapon_id));
    }
    out.aim_bone = SelectedAimBone(out);
    if (SelectedAimParts(out) == 0) out.enabled = false;
    out.aim_speed = std::clamp(out.aim_speed, 0.1f, 200.0f);
    return out;
}

const RecoilWeaponCheats& GetRecoilGroupConfig(const CheatConfig& config, EWeaponAimGroup group) {
    const int idx = static_cast<int>(group);
    if (idx < 0 || idx >= static_cast<int>(kWeaponAimGroupCount)) {
        return config.recoil_weapon.groups[static_cast<size_t>(EWeaponAimGroup::Other)];
    }
    return config.recoil_weapon.groups[static_cast<size_t>(group)];
}

RecoilWeaponCheats GetActiveRecoilConfig(const CheatConfig& config, int weapon_id) {
    const EWeaponAimGroup group = ResolveWeaponAimGroup(weapon_id);
    return GetRecoilGroupConfig(config, group);
}

TriggerCheats MergeTriggerConfigForGroup(const TriggerCheats& base, const TriggerCheats& group) {
    TriggerCheats out = group;
    out.click_mode = base.click_mode;
    out.fire_x = base.fire_x;
    out.fire_y = base.fire_y;
    out.fire_random_radius = base.fire_random_radius;
    return out;
}

const TriggerCheats& GetTriggerGroupConfig(const CheatConfig& config, EWeaponAimGroup group) {
    const int idx = static_cast<int>(group);
    if (idx < 0 || idx >= static_cast<int>(kWeaponAimGroupCount)) {
        return config.trigger_weapon.groups[static_cast<size_t>(EWeaponAimGroup::Other)];
    }
    return config.trigger_weapon.groups[static_cast<size_t>(group)];
}

TriggerCheats GetActiveTriggerConfig(const CheatConfig& config, int weapon_id) {
    TriggerCheats out = config.trigger_weapon.use_group_config
        ? MergeTriggerConfigForGroup(config.trigger, GetTriggerGroupConfig(config, ResolveWeaponAimGroup(weapon_id)))
        : config.trigger;
    if (SelectedTriggerBones(out) == 0) out.enabled = false;
    return out;
}
