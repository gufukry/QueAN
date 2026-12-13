#pragma once

#include "cheat_state.h"

#include <cstddef>

// PlayerCheats is the first schema slice. Keys are relative to native.visual.
// Reader metadata is ignored by writer/equality traversal. PhysX-derived cover
// mode and cross-field migrations remain explicit in the config codec.
#define CODV_PLAYER_FIELDS(X) \
    X(Bool, draw_box, "box", nullptr) \
    X(Bool, draw_bone, "bone", nullptr) \
    X(Bool, draw_head_icon, "headIcon", nullptr) \
    X(Bool, draw_weapon_icon, "weaponIcon", "native.visual.WeaponShowIcon", "WeaponShowIcon") \
    X(Bool, draw_weapon_text, "weaponText", "native.visual.WeaponShowText", "WeaponShowText") \
    X(Bool, draw_player_name, "playerName", "native.visual.ANameShowPlayerName", "ANameShowPlayerName") \
    X(Bool, draw_ai_label, "aiLabel", nullptr) \
    X(Bool, draw_blood, "health", nullptr) \
    X(Bool, draw_armor, "armor", nullptr) \
    X(Bool, draw_ammo, "ammo", nullptr) \
    X(Bool, draw_distance, "distance", nullptr) \
    X(Bool, draw_snap_line, "snapLine", "native.visual.line") \
    X(Bool, draw_spike_marker, "spikeMarker", nullptr) \
    X(Bool, spike_carrier_red_name, "spikeCarrierRedName", nullptr) \
    X(Bool, draw_crouch_marker, "crouchMarker", nullptr) \
    X(BoxStyle, box_style, "boxStyle", "native.visual.BoxStyle", "BoxStyle") \
    X(Bool, bone_head_solid, "boneHeadSolid", "native.visual.BoneHeadSolid", "BoneHeadSolid") \
    X(Bool, bone_miss_hand_mode, "boneMissHandMode", "native.visual.BoneMissHandMode", "BoneMissHandMode") \
    X(Bool, bone_point_show, "bonePointShow", "native.visual.BonePointShow", "BonePointShow") \
    X(Float, bone_thickness, "boneThickness", 0.5f, 8.0f, nullptr) \
    X(Float, bone_joint_radius, "jointRadius", 0.5f, 6.0f, nullptr) \
    X(Float, box_thickness, "boxThickness", 0.5f, 8.0f, "native.visual.BoxThickness", "BoxThickness") \
    X(Int, player_name_pos, "namePos", 0, 2, "native.visual.ANamePos", "ANamePos") \
    X(Float, player_name_size, "nameTextSize", 8.0f, 32.0f, "native.visual.ANameTextSize") \
    X(Float, head_icon_size, "headIconSize", 0.08f, 0.50f, "native.visual.HeadIconSize") \
    X(Bool, head_icon_fixed_size, "headIconFixedSize", nullptr) \
    X(Float, head_icon_px, "headIconPx", 10.0f, 64.0f, nullptr) \
    X(Int, weapon_icon_pos, "weaponIconPos", 0, 2, "native.visual.WeaponIconPos", "WeaponIconPos") \
    X(Float, weapon_icon_size, "weaponIconSize", 0.35f, 3.0f, "native.visual.WeaponIconSize") \
    X(Bool, weapon_icon_fixed_size, "weaponIconFixedSize", nullptr) \
    X(Float, weapon_icon_px, "weaponIconPx", 10.0f, 64.0f, nullptr) \
    X(Int, weapon_text_pos, "weaponTextPos", 0, 2, "native.visual.WeaponPos", "WeaponPos") \
    X(Float, weapon_text_size, "weaponTextSize", 8.0f, 32.0f, "native.visual.WeaponTextSize") \
    X(Deferred, bar_position, "barPosition", nullptr) \
    X(Deferred, health_bar_position, "healthBarPosition", nullptr) \
    X(Deferred, armor_bar_position, "armorBarPosition", nullptr) \
    X(Float, health_bar_thickness, "healthBarThickness", 1.0f, 14.0f, "native.visual.HealthBarThickness", "HealthBarThickness", "native.visual.barThickness", "BarThickness") \
    X(Float, armor_bar_thickness, "armorBarThickness", 1.0f, 14.0f, "native.visual.ArmorBarThickness", "ArmorBarThickness", "native.visual.barThickness", "BarThickness") \
    X(Float, health_armor_gap, "healthArmorGap", 1.0f, 10.0f, "native.visual.HealthArmorGap", "HealthArmorGap", "native.visual.barGap", "BarGap") \
    X(Rgb, box_color, "boxColor", &PlayerCheats::box_color, "PlayerColor", "native.visual.PlayerColor") \
    X(Rgb, bone_color, "boneColor", &PlayerCheats::bone_color, "PlayerBoneColor", "native.visual.PlayerBoneColor") \
    X(Rgb, snap_line_color, "snapLineColor", &PlayerCheats::box_color, "native.visual.lineColor") \
    X(Rgb, health_color, "healthColor", &PlayerCheats::health_color, "PlayerHealthColor", "native.visual.PlayerHealthColor") \
    X(Rgb, armor_color, "armorColor", &PlayerCheats::armor_color, "PlayerArmorColor", "native.visual.PlayerArmorColor") \
    X(Rgb, name_color, "nameColor", &PlayerCheats::name_color, "ANameColor", "native.visual.ANameColor") \
    X(Rgb, ai_color, "aiColor", &PlayerCheats::ai_color, nullptr) \
    X(Rgb, weapon_color, "weaponColor", &PlayerCheats::weapon_color, "WeaponColor", "native.visual.WeaponColor") \
    X(Rgb, distance_color, "distanceColor", &PlayerCheats::distance_color, "PlayerInfoColor", "native.visual.PlayerInfoColor") \
    X(Rgb, cover_box_color, "coverBoxColor", &PlayerCheats::cover_box_color, "VisibleEdgeColor", "native.visual.VisibleEdgeColor") \
    X(Rgb, cover_snap_line_color, "coverSnapLineColor", &PlayerCheats::cover_box_color, "native.visual.coverLineColor") \
    X(Rgb, cover_bone_color, "coverBoneColor", &PlayerCheats::cover_bone_color, "VisiblePlayerBoneColor", "native.visual.VisiblePlayerBoneColor") \
    X(Rgb, cover_health_color, "coverHealthColor", &PlayerCheats::cover_health_color, "VisiblePlayerHealthColor", "native.visual.VisiblePlayerHealthColor") \
    X(Rgb, cover_armor_color, "coverArmorColor", &PlayerCheats::cover_armor_color, "VisiblePlayerArmorColor", "native.visual.VisiblePlayerArmorColor") \
    X(Rgb, cover_info_color, "coverInfoColor", &PlayerCheats::cover_info_color, "VisiblePlayerInfoColor", "native.visual.VisiblePlayerInfoColor")

namespace titan::codv::schema {

inline constexpr std::size_t kPlayerFieldCount = [] {
    std::size_t count = 0;
#define CODV_PLAYER_COUNT(kind, member, key, ...) ++count;
    CODV_PLAYER_FIELDS(CODV_PLAYER_COUNT)
#undef CODV_PLAYER_COUNT
    return count;
}();

template <class Player, class Visitor>
void VisitPlayerFields(Player&& value, Visitor&& visitor) {
#define CODV_PLAYER_VISIT(kind, member, key, ...) visitor(value.member, key);
    CODV_PLAYER_FIELDS(CODV_PLAYER_VISIT)
#undef CODV_PLAYER_VISIT
}

template <class Visitor>
void VisitPlayerFieldPairs(const PlayerCheats& lhs,
                           const PlayerCheats& rhs,
                           Visitor&& visitor) {
#define CODV_PLAYER_PAIR(kind, member, key, ...) visitor(lhs.member, rhs.member, key);
    CODV_PLAYER_FIELDS(CODV_PLAYER_PAIR)
#undef CODV_PLAYER_PAIR
}

template <class Visitor>
void VisitPlayerConfigFields(PlayerCheats& value, Visitor&& visitor) {
#define CODV_PLAYER_CONFIG(kind, member, key, ...) visitor.kind(value.member, key, __VA_ARGS__);
    CODV_PLAYER_FIELDS(CODV_PLAYER_CONFIG)
#undef CODV_PLAYER_CONFIG
}

inline bool PlayerCheatsEquals(const PlayerCheats& lhs, const PlayerCheats& rhs) {
    bool equal = true;
    VisitPlayerFieldPairs(lhs, rhs,
                          [&](const auto& left, const auto& right, const char*) {
                              equal = equal && (left == right);
                          });
    return equal && lhs.cover_color_enabled == rhs.cover_color_enabled &&
           lhs.cover_render_mode == rhs.cover_render_mode;
}

} // namespace titan::codv::schema

#undef CODV_PLAYER_FIELDS
