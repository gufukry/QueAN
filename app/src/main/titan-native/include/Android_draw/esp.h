#ifndef ANDROID_DRAW_ESP_H
#define ANDROID_DRAW_ESP_H

#include "imgui.h"
#include <stdio.h>
#include <math.h>
#include <float.h>

namespace ESP {

enum Joint {
    JOINT_HEAD = 0,
    JOINT_NECK,
    JOINT_L_SHOULDER, JOINT_R_SHOULDER,
    JOINT_L_ELBOW,    JOINT_R_ELBOW,
    JOINT_L_WRIST,    JOINT_R_WRIST,
    JOINT_PELVIS,
    JOINT_L_HIP,      JOINT_R_HIP,
    JOINT_L_KNEE,     JOINT_R_KNEE,
    JOINT_L_ANKLE,    JOINT_R_ANKLE,
    JOINT_COUNT
};

struct Bone { int a; int b; };

static const Bone kDefaultBones[] = {
    { JOINT_HEAD,        JOINT_NECK },
    { JOINT_NECK,        JOINT_L_SHOULDER },
    { JOINT_NECK,        JOINT_R_SHOULDER },
    { JOINT_NECK,        JOINT_PELVIS },
    { JOINT_L_SHOULDER,  JOINT_L_ELBOW },
    { JOINT_L_ELBOW,     JOINT_L_WRIST },
    { JOINT_R_SHOULDER,  JOINT_R_ELBOW },
    { JOINT_R_ELBOW,     JOINT_R_WRIST },
    { JOINT_PELVIS,      JOINT_L_HIP },
    { JOINT_PELVIS,      JOINT_R_HIP },
    { JOINT_L_HIP,       JOINT_L_KNEE },
    { JOINT_L_KNEE,      JOINT_L_ANKLE },
    { JOINT_R_HIP,       JOINT_R_KNEE },
    { JOINT_R_KNEE,      JOINT_R_ANKLE },
};
static const int kDefaultBoneCount = (int)(sizeof(kDefaultBones) / sizeof(Bone));

struct Target {
    ImVec2      box_min       = ImVec2(0, 0);
    ImVec2      box_max       = ImVec2(0, 0);
    float       health        = 1.0f;          // 0..1
    float       armor         = 1.0f;          // 0..1
    int         ammo_cur      = 0;
    int         ammo_max      = 0;
    float       distance_m    = 0.0f;
    bool        covered       = false;
    bool        has_skeleton  = false;
    ImVec2      joints[JOINT_COUNT];
    uint16_t    joint_los_valid_mask = 0;
    uint16_t    joint_visible_mask = 0;
    bool        has_head_icon = false;
    ImTextureID head_icon_id  = 0;
    int         head_icon_w   = 0;
    int         head_icon_h   = 0;
    bool        has_weapon_icon = false;
    ImTextureID weapon_icon_id  = 0;
    int         weapon_icon_w   = 0;
    int         weapon_icon_h   = 0;
    const char* player_name   = nullptr;
    bool        is_ai         = false;
    const char* weapon_name   = nullptr;
    bool        has_spike     = false;
    bool        is_crouched   = false;
    bool        offscreen     = false;
    ImVec2      offscreen_pos = ImVec2(0, 0);
    float       offscreen_angle = 0.0f;
};

struct Settings {
    bool   enabled            = true;
    bool   box                = true;
    bool   skeleton           = true;
    bool   head_icon          = true;
    bool   health_bar         = true;
    bool   armor_bar          = true;
    bool   ammo               = false;
    bool   distance           = true;
    bool   snap_line          = true;
    bool   player_name        = true;
    bool   ai_label           = true;
    bool   weapon_icon        = true;
    bool   weapon_text        = false;
    bool   spike_marker       = true;
    bool   spike_carrier_red_name = true;
    bool   crouch_marker      = false;
    bool   offscreen_arrow    = true;
    bool   cover_color        = true;
    bool   bone_head_solid    = false;
    bool   bone_miss_hand_mode = false;
    bool   bone_point_show    = false;
    int    box_style          = 0; // 0=full, 1=corner, 2=edge
    int    player_name_pos    = 0; // 0=top, 1=right, 2=bottom
    int    weapon_icon_pos    = 0; // 0=top, 1=right, 2=bottom
    int    weapon_text_pos    = 1; // 0=top, 1=right, 2=bottom
    // 旧字段保留给现有配置兼容；绘制使用下方两个独立位置。
    int    bar_position       = 0;
    int    health_bar_position = 0; // 0=左, 1=上, 2=右, 3=下
    int    armor_bar_position  = 2;

    ImU32  color_box          = IM_COL32(250,  56,  92, 255);
    ImU32  color_skeleton     = IM_COL32(250,  56,  92, 255);
    ImU32  color_snap_line    = IM_COL32(250,  56,  92, 255);
    ImU32  color_cover_box    = IM_COL32(255, 150,  40, 255);   // 掩体后橙色
    ImU32  color_cover_skeleton = IM_COL32(255, 120, 40, 255);
    ImU32  color_cover_snap_line = IM_COL32(255, 150, 40, 255);
    ImU32  color_cover_health = IM_COL32(255, 150, 40, 255);
    ImU32  color_cover_armor  = IM_COL32(255, 120, 40, 255);
    ImU32  color_cover_info   = IM_COL32(255, 184, 82, 240);
    ImU32  color_health       = IM_COL32( 60, 220,  90, 255);   // 顶部绿色血条
    ImU32  color_health_bg    = IM_COL32( 20,  60,  30, 200);
    ImU32  color_armor        = IM_COL32( 60, 160, 255, 255);   // 左侧蓝色护甲
    ImU32  color_armor_bg     = IM_COL32( 20,  40,  80, 200);
    ImU32  color_ammo         = IM_COL32(230,  70,  70, 255);
    ImU32  color_distance     = IM_COL32(255, 255, 255, 240);
    ImU32  color_name         = IM_COL32(255, 255, 255, 220);
    ImU32  color_ai           = IM_COL32(255, 210,  60, 255);
    ImU32  color_weapon       = IM_COL32(255, 255, 255, 240);
    ImU32  color_offscreen    = IM_COL32(255, 200,  72, 255);

    float  box_thickness      = 1.5f;
    float  skeleton_thickness = 1.45f;
    float  joint_radius       = 1.7f;
    float  bar_thickness      = 6.0f;
    float  bar_gap            = 4.0f;
    float  health_bar_thickness = 5.0f;
    float  armor_bar_thickness  = 5.0f;
    float  health_armor_gap     = 3.0f;
    float  head_icon_size     = 0.22f;   // 相对于框宽（圆形直径），仅 head_icon_fixed=false 时用
    bool   head_icon_fixed    = true;    // true=固定像素直径，不随距离缩放
    float  head_icon_px       = 24.0f;   // 固定模式直径（像素）
    float  player_name_size   = 14.0f;
    float  weapon_icon_scale  = 1.0f;   // 相对框宽的倍率（仅 weapon_icon_fixed=false 时用）
    bool   weapon_icon_fixed  = true;   // true=固定像素高度，不随距离缩放
    float  weapon_icon_px     = 22.0f;  // 固定模式下的图标高度（像素）
    float  weapon_text_size   = 13.0f;
    float  offscreen_arrow_size = 18.0f;
};

inline void ComputeHeadIconUv(int tex_w, int tex_h, ImVec2* uv_min, ImVec2* uv_max) {
    ImVec2 out_min(0.0f, 0.0f);
    ImVec2 out_max(1.0f, 1.0f);
    const float src_aspect = tex_h > 0 ? (float)tex_w / (float)tex_h : 1.0f;
    if (src_aspect > 1.0f) {
        const float pad = (1.0f - 1.0f / src_aspect) * 0.5f;
        out_min.x = pad;
        out_max.x = 1.0f - pad;
    } else if (src_aspect < 1.0f) {
        const float pad = (1.0f - src_aspect) * 0.5f;
        out_min.y = pad;
        out_max.y = 1.0f - pad;
    }

    // 当前 hero_avatars 已是方形脸部裁切,仅轻微内收去掉可能的 1px 边。
    // 旧 1.34 会裁掉帽子/下巴,远看像"脸被挤扁"。
    const float zoom = 1.06f;
    const ImVec2 center((out_min.x + out_max.x) * 0.5f, (out_min.y + out_max.y) * 0.5f);
    const ImVec2 span((out_max.x - out_min.x) / zoom, (out_max.y - out_min.y) / zoom);
    out_min = ImVec2(center.x - span.x * 0.5f, center.y - span.y * 0.5f);
    out_max = ImVec2(center.x + span.x * 0.5f, center.y + span.y * 0.5f);

    if (uv_min) *uv_min = out_min;
    if (uv_max) *uv_max = out_max;
}

// 头像直径。
// 固定模式(默认): 直接用配置的像素值,与框宽/距离完全无关 —— 用户反馈"越近越大越远
// 越小"就是下面比例模式的必然结果(直径和两道软钳位全部由框宽推出)。
// 比例模式: 保留旧行为(按框宽比例 + 软下限/上限), 想要"近大远小"的人可以关掉固定。
inline float HeadIconDiameter(float box_w, const Settings& s) {
    if (s.head_icon_fixed) {
        const float px = s.head_icon_px > 0.0f ? s.head_icon_px : 24.0f;
        return fmaxf(8.0f, fminf(px, 96.0f));
    }
    const float bw = fmaxf(1.0f, box_w);
    const float ratio = fmaxf(0.08f, fminf(s.head_icon_size > 0.0f ? s.head_icon_size : 0.22f, 0.50f));
    float d = bw * ratio;
    const float soft_min = fmaxf(10.0f, fminf(13.0f, bw * 0.42f));
    const float soft_max = fmaxf(soft_min, fminf(bw * 0.58f, 52.0f));
    if (d < soft_min) d = soft_min;
    if (d > soft_max) d = soft_max;
    if (bw < 16.0f) d = fminf(d, fmaxf(8.0f, bw * 0.85f));
    return d;
}

// 武器图标尺寸,与头像同理。比例模式下高度(bw*0.22)和最大宽度(bw*1.05)**两处**都由
// 框宽推出,所以必然"越近越大越远越小";固定模式直接用配置像素高度,按贴图真实宽高比
// 出宽度,不再引用框宽。原先 DrawHeaderIcons / DrawBottomWeaponIcon 各抄了一份完全
// 相同的算式,这里合并成单一来源,避免两处再走偏。
inline void WeaponIconSize(float box_w, int tex_w, int tex_h, const Settings& s,
                           float* out_w, float* out_h) {
    float aspect = (tex_h > 0) ? (float)tex_w / (float)tex_h : 2.0f;
    if (!(aspect > 0.0f)) aspect = 2.0f;
    float h, w;
    if (s.weapon_icon_fixed) {
        h = fmaxf(8.0f, fminf(s.weapon_icon_px > 0.0f ? s.weapon_icon_px : 22.0f, 96.0f));
        w = h * aspect;
    } else {
        const float bw = fmaxf(1.0f, box_w);
        h = fmaxf(16.0f, bw * 0.22f) * fmaxf(0.35f, s.weapon_icon_scale);
        w = h * aspect;
        const float max_w = bw * 1.05f;
        if (w > max_w) { const float k = max_w / w; w *= k; h *= k; }
    }
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
}

inline void DrawHeadIconPortrait(ImDrawList* dl,
                                 ImVec2 center,
                                 float radius,
                                 ImTextureID tex,
                                 int tex_w,
                                 int tex_h) {
    if (!dl || !tex || radius < 1.0f) return;
    ImVec2 icon_min(center.x - radius, center.y - radius);
    ImVec2 icon_max(center.x + radius, center.y + radius);
    ImVec2 uv_min(0.0f, 0.0f), uv_max(1.0f, 1.0f);
    ComputeHeadIconUv(tex_w, tex_h, &uv_min, &uv_max);
    // 外阴影 + 深色外环 + 浅色内环:亮/暗地图上都吃得住轮廓。
    dl->AddCircleFilled(center, radius + 2.0f, IM_COL32(0, 0, 0, 120), 0);
    dl->AddImageRounded(tex, icon_min, icon_max, uv_min, uv_max, IM_COL32_WHITE, radius);
    dl->AddCircle(center, radius + 1.15f, IM_COL32(0, 0, 0, 190), 0, 1.6f);
    dl->AddCircle(center, radius + 0.35f, IM_COL32(255, 255, 255, 110), 0, 1.1f);
}

// 唯一全局实例（定义在 draw_Gui.cpp）
extern Settings g_settings;

inline void DrawBox(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax, ImU32 color, float thick) {
    // 与角框一致:先深色描边再本色,亮色地图上完整框才不会"融进背景"。
    const float t = fmaxf(0.75f, thick);
    dl->AddRect(bmin, bmax, IM_COL32(0, 0, 0, 200), 0.0f, 0, t + 1.6f);
    dl->AddRect(bmin, bmax, color, 0.0f, 0, t);
}

inline void DrawCornerBox(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax, ImU32 color, float thick) {
    auto half_pixel = [](float value) { return floorf(value) + 0.5f; };
    const float left = half_pixel(bmin.x);
    const float top = half_pixel(bmin.y);
    const float right = half_pixel(bmax.x);
    const float bottom = half_pixel(bmax.y);
    const float arm_x = (right - left) * 0.25f;
    const float arm_y = (bottom - top) * 0.25f;
    const float outer_thickness = thick + 3.0f;
    const float inner_thickness = outer_thickness * 0.5f;
    const ImVec2 segments[][2] = {
        { ImVec2(left, top), ImVec2(half_pixel(left + arm_x), top) },
        { ImVec2(left, top), ImVec2(left, half_pixel(top + arm_y)) },
        { ImVec2(right, top), ImVec2(half_pixel(right - arm_x), top) },
        { ImVec2(right, top), ImVec2(right, half_pixel(top + arm_y)) },
        { ImVec2(left, bottom), ImVec2(half_pixel(left + arm_x), bottom) },
        { ImVec2(left, bottom), ImVec2(left, half_pixel(bottom - arm_y)) },
        { ImVec2(right, bottom), ImVec2(half_pixel(right - arm_x), bottom) },
        { ImVec2(right, bottom), ImVec2(right, half_pixel(bottom - arm_y)) },
    };
    for (const auto& segment : segments)
        dl->AddLine(segment[0], segment[1], IM_COL32(0, 0, 0, 255), outer_thickness);
    for (const auto& segment : segments)
        dl->AddLine(segment[0], segment[1], color, inner_thickness);
}

inline void DrawEdgeBox(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax, ImU32 color, float thick) {
    const float mid_x = (bmin.x + bmax.x) * 0.5f;
    const float mid_y = (bmin.y + bmax.y) * 0.5f;
    const float arm_x = fmaxf(7.0f, (bmax.x - bmin.x) * 0.18f);
    const float arm_y = fmaxf(7.0f, (bmax.y - bmin.y) * 0.11f);
    dl->AddLine(ImVec2(mid_x - arm_x, bmin.y), ImVec2(mid_x + arm_x, bmin.y), color, thick);
    dl->AddLine(ImVec2(mid_x - arm_x, bmax.y), ImVec2(mid_x + arm_x, bmax.y), color, thick);
    dl->AddLine(ImVec2(bmin.x, mid_y - arm_y), ImVec2(bmin.x, mid_y + arm_y), color, thick);
    dl->AddLine(ImVec2(bmax.x, mid_y - arm_y), ImVec2(bmax.x, mid_y + arm_y), color, thick);
}

// 血条 / 护甲条各自支持 4 个位置。
//   0=左侧(默认竖条), 2=右侧(竖条) —— 高度 = 整个 box 高度；
//   1=上方(横条),     3=下方(横条) —— 宽度 = 整个 box 宽度。
// 护甲条始终位于血条「更外侧」一格（左/右模式向更左/更右偏移；上/下模式向更上/更下偏移），
// 这样切换位置时两根条不会互相覆盖。
namespace bar_internal {
inline float ClampBarSize(float v, float fallback) {
    if (!(v > 0.0f)) v = fallback;
    return fmaxf(1.0f, fminf(v, 14.0f));
}

inline float HealthThickness(const Settings& s) {
    return ClampBarSize(s.health_bar_thickness, 6.0f);
}

inline float ArmorThickness(const Settings& s) {
    return ClampBarSize(s.armor_bar_thickness, 4.0f);
}

inline float BetweenGap(const Settings& s) {
    return fmaxf(1.0f, fminf(s.health_armor_gap, 10.0f));
}

inline float TopReservedHeight(const Settings& s) {
    constexpr float kGapToBox = 6.0f;
    float reserved = 0.0f;
    if (s.health_bar && s.health_bar_position == 1) {
        reserved = fmaxf(reserved, kGapToBox + HealthThickness(s));
    }
    if (s.armor_bar && s.armor_bar_position == 1) {
        const bool shared_lane = s.health_bar && s.health_bar_position == s.armor_bar_position;
        const float health_lane = shared_lane ? (HealthThickness(s) + BetweenGap(s)) : 0.0f;
        reserved = fmaxf(reserved, kGapToBox + health_lane + ArmorThickness(s));
    }
    return reserved;
}

inline float BottomReservedHeight(const Settings& s) {
    constexpr float kGapToBox = 6.0f;
    float reserved = 0.0f;
    if (s.health_bar && s.health_bar_position == 3)
        reserved = fmaxf(reserved, kGapToBox + HealthThickness(s));
    if (s.armor_bar && s.armor_bar_position == 3) {
        const bool shared_lane = s.health_bar && s.health_bar_position == s.armor_bar_position;
        const float health_lane = shared_lane ? (HealthThickness(s) + BetweenGap(s)) : 0.0f;
        reserved = fmaxf(reserved, kGapToBox + health_lane + ArmorThickness(s));
    }
    return reserved;
}

inline float RightReservedWidth(const Settings& s) {
    constexpr float kGapToBox = 6.0f;
    float reserved = 0.0f;
    if (s.health_bar && s.health_bar_position == 2)
        reserved = fmaxf(reserved, kGapToBox + HealthThickness(s));
    if (s.armor_bar && s.armor_bar_position == 2) {
        const bool shared_lane = s.health_bar && s.health_bar_position == s.armor_bar_position;
        const float health_lane = shared_lane ? (HealthThickness(s) + BetweenGap(s)) : 0.0f;
        reserved = fmaxf(reserved, kGapToBox + health_lane + ArmorThickness(s));
    }
    return reserved;
}

inline void ComputeBarRect(ImVec2 bmin, ImVec2 bmax, int pos, int lane,
                           float bar_w, float health_w, float between_gap,
                           float& x0, float& y0,
                           float& x1, float& y1, bool& vertical) {
    // lane: 0=内侧条(贴 box 一侧), 1=外侧条(外推一个 gap+health_w)
    constexpr float kGapToBox = 6.0f;   // 条到 box 的距离
    const float lane_offset = (lane == 0) ? kGapToBox
                                          : (kGapToBox + health_w + between_gap);
    switch (pos) {
        case 1: { // 上方横条
            vertical = false;
            const float yb = bmin.y - lane_offset;        // 下边
            const float yt = yb - bar_w;                  // 上边
            x0 = bmin.x; x1 = bmax.x; y0 = yt; y1 = yb;
            break;
        }
        case 2: { // 右侧竖条
            vertical = true;
            const float xl = bmax.x + lane_offset;        // 左边
            const float xr = xl + bar_w;
            x0 = xl; x1 = xr; y0 = bmin.y; y1 = bmax.y;
            break;
        }
        case 3: { // 下方横条
            vertical = false;
            const float yt = bmax.y + lane_offset;
            const float yb = yt + bar_w;
            x0 = bmin.x; x1 = bmax.x; y0 = yt; y1 = yb;
            break;
        }
        case 0:
        default: { // 左侧竖条
            vertical = true;
            const float xr = bmin.x - lane_offset;
            const float xl = xr - bar_w;
            x0 = xl; x1 = xr; y0 = bmin.y; y1 = bmax.y;
            break;
        }
    }
}

// 通用 bar 绘制：根据 vertical 选择从「下→上」还是「左→右」填充。
inline void DrawBar(ImDrawList* dl, float x0, float y0, float x1, float y1,
                    float ratio, bool vertical, ImU32 fill_col) {
    if (ratio < 0.0f) ratio = 0.0f; else if (ratio > 1.0f) ratio = 1.0f;
    const float thickness = fminf(x1 - x0, y1 - y0);
    const float rounding = fmaxf(1.0f, fminf(2.0f, thickness * 0.35f));
    dl->AddRectFilled(ImVec2(x0 - 1.0f, y0 - 1.0f), ImVec2(x1 + 1.0f, y1 + 1.0f),
                      IM_COL32(0, 0, 0, 230), rounding + 1.0f);
    dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), IM_COL32(12, 15, 20, 235), rounding);
    if (vertical) {
        const float fill_h = (y1 - y0) * ratio;
        if (fill_h > 0.5f)
            dl->AddRectFilled(ImVec2(x0, y1 - fill_h), ImVec2(x1, y1), fill_col, rounding);
    } else {
        const float fill_w = (x1 - x0) * ratio;
        if (fill_w > 0.5f)
            dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x0 + fill_w, y1), fill_col, rounding);
    }
    dl->AddRect(ImVec2(x0, y0), ImVec2(x1, y1), IM_COL32(255, 255, 255, 70), rounding, 0, 0.8f);
}
} // namespace bar_internal

// 血条和护甲条分别按各自位置选择左/上/右/下。
inline void DrawHealthBar(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax, float hp,
                          const Settings& s, ImU32 fill_col) {
    const float kBarW = bar_internal::HealthThickness(s);
    float x0, y0, x1, y1; bool vertical;
    bar_internal::ComputeBarRect(bmin, bmax, s.health_bar_position, 0, kBarW,
                                 kBarW, bar_internal::BetweenGap(s),
                                 x0, y0, x1, y1, vertical);
    const float span = vertical ? (y1 - y0) : (x1 - x0);
    if (span < 4.0f) return;
    bar_internal::DrawBar(dl, x0, y0, x1, y1, hp, vertical, fill_col);
}

// 护甲条贴在血条「更外侧」一格，粗细可调，跟血条同一种圆角。
inline void DrawArmorBar(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax, float ar,
                         const Settings& s, ImU32 fill_col) {
    const float kBarW = bar_internal::ArmorThickness(s);
    const float health_w = bar_internal::HealthThickness(s);
    const int lane = (s.health_bar && s.health_bar_position == s.armor_bar_position) ? 1 : 0;
    float x0, y0, x1, y1; bool vertical;
    bar_internal::ComputeBarRect(bmin, bmax, s.armor_bar_position, lane, kBarW,
                                 health_w, bar_internal::BetweenGap(s),
                                 x0, y0, x1, y1, vertical);
    const float span = vertical ? (y1 - y0) : (x1 - x0);
    if (span < 4.0f) return;
    bar_internal::DrawBar(dl, x0, y0, x1, y1, ar, vertical, fill_col);
}

// 当前样本行为：骨线单遍绘制，普通关节点可选，头部在固定实心点与动态空心环之间切换。
// color_override != 0 时用它替代 s.color_skeleton(掩体着色)。
// 以前调用方为了换这一个颜色要整份 `Settings local = s;` 拷贝 200+ 字节,每个
// 开了掩体色的目标一次。
inline void DrawSkeleton(ImDrawList* dl, const ImVec2* joints, int joint_count,
                         const Bone* bones, int bone_count, const Settings& s,
                         ImU32 color_override = 0,
                         uint16_t los_valid_mask = 0,
                         uint16_t visible_mask = 0,
                         ImU32 visible_color = 0,
                         ImU32 covered_color = 0) {
    const float main_th = fmaxf(0.85f, s.skeleton_thickness);
    const ImU32 line_col = color_override ? color_override : s.color_skeleton;
    auto joint_color = [&](int joint) -> ImU32 {
        if (joint < 0 || joint >= 16 || (los_valid_mask & (uint16_t(1) << joint)) == 0) {
            return line_col;
        }
        return (visible_mask & (uint16_t(1) << joint)) != 0
            ? (visible_color ? visible_color : s.color_skeleton)
            : (covered_color ? covered_color : s.color_cover_skeleton);
    };

    auto valid = [](const ImVec2& p){ return !(p.x == 0.0f && p.y == 0.0f); };
    auto jvalid = [&](int j){ return j < joint_count && valid(joints[j]); };

    const float jr = fmaxf(1.1f, s.joint_radius);
    float head_ring = jr * 2.2f;
    if (jvalid(JOINT_HEAD) && jvalid(JOINT_NECK)) {
        const float vertical_span = fabsf(joints[JOINT_HEAD].y - joints[JOINT_NECK].y);
        // Keep the ring close to the projected head diameter instead of a small
        // marker above the character.
        if (vertical_span > 0.0f) head_ring = vertical_span * 0.65f;
    }
    // 远距离头颈跨度塌缩时,至少保持关节点可读,避免 1px 空心环。
    // Keep the projected ring close to the actual head size. The old
    // joint-radius cap made the circle visibly undersized on common
    // screen scales, where the head-to-neck span is a better size estimate.
    head_ring = fmaxf(jr * 1.8f, fminf(head_ring, jr * 20.0f));
    const float ring_th = fmaxf(1.2f, main_th);

    // 先画骨线；空心头环模式下跳过 HEAD→NECK,避免"棒棒糖"(线穿过圆环)。
    // bone_miss_hand_mode(只画头)在循环里是不变量,原来放在循环体内 = 整圈
    // bone_count 次迭代全跑完才逐次 continue。提到循环外,输出完全一致。
    // (下面第二个循环里的 `bone_miss_hand_mode && i != JOINT_HEAD` 是真正的
    //  逐关节判断,不是不变量,别动。)
    for (int i = 0; !s.bone_miss_hand_mode && i < bone_count; ++i) {
        int ai = bones[i].a, bi = bones[i].b;
        if (ai >= joint_count || bi >= joint_count) continue;
        if (!s.bone_head_solid &&
            ((ai == JOINT_HEAD && bi == JOINT_NECK) || (ai == JOINT_NECK && bi == JOINT_HEAD))) {
            continue;
        }
        const ImVec2& pa = joints[ai];
        const ImVec2& pb = joints[bi];
        if (!valid(pa) || !valid(pb)) continue;
        // A bone segment crosses the visibility boundary whenever either end
        // is exposed. Coloring only by the distal endpoint made a shoulder or
        // hip peeking around cover look fully hidden. Unknown LOS keeps the
        // existing fallback color; with two valid samples, either clear end
        // is enough to use the visible color.
        ImU32 segment_col = joint_color(bi);
        const uint16_t ai_bit = uint16_t(1u << ai);
        const uint16_t bi_bit = uint16_t(1u << bi);
        const bool endpoints_sampled =
            (los_valid_mask & ai_bit) != 0 && (los_valid_mask & bi_bit) != 0;
        const bool either_visible =
            (visible_mask & (ai_bit | bi_bit)) != 0;
        if (endpoints_sampled && either_visible) {
            segment_col = visible_color ? visible_color : s.color_skeleton;
        }
        dl->AddLine(pa, pb, segment_col, main_th);
    }

    for (int i = 0; i < joint_count; ++i) {
        const ImVec2& p = joints[i];
        if (!valid(p)) continue;
        if (s.bone_miss_hand_mode && i != JOINT_HEAD) continue;
        if (i == JOINT_HEAD) {
            const ImU32 point_col = joint_color(i);
            if (s.bone_head_solid) {
                // 实心用头环尺寸,比 jr 小点更自然。
                dl->AddCircleFilled(p, head_ring * 0.72f, point_col, 0);
            } else {
                dl->AddCircle(p, head_ring, point_col, 0, ring_th);
            }
            continue;
        }
        if (s.bone_point_show) dl->AddCircleFilled(p, jr, joint_color(i), 0);
    }
}

inline ImVec2 CalcTextSizeA(const char* text, float font_size) {
    ImFont* font = ImGui::GetFont();
    if (font && font_size > 0.0f) {
        return font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, text ? text : "");
    }
    return ImGui::CalcTextSize(text ? text : "");
}

inline void AddTextA(ImDrawList* dl, ImVec2 pos, ImU32 color, const char* text, float font_size) {
    if (!text || !text[0]) return;
    ImFont* font = ImGui::GetFont();
    if (font && font_size > 0.0f) {
        dl->AddText(font, font_size, pos, color, text);
    } else {
        dl->AddText(pos, color, text);
    }
}

inline ImU32 WithAlpha(ImU32 color, int alpha) {
    if (alpha < 0) alpha = 0;
    if (alpha > 255) alpha = 255;
    return (color & 0x00FFFFFFu) | ((ImU32)alpha << 24);
}

inline void AddOutlinedTextA(ImDrawList* dl, ImVec2 pos, ImU32 color, const char* text,
                             float font_size, ImU32 outline = IM_COL32(0, 0, 0, 210)) {
    if (!text || !text[0]) return;
    // 4 对角描边 + 1 本体 = 5 次,与 ZEN 的 ESP 文字助手 sub_41044AB18 一致
    // (esp_projection.cpp 的 DrawOutlinedLabelText 也是这个形状)。
    // 曾经的 8 方向版每个玩家的 名字/AI/武器/距离 各要 9 次 AddText,CJK 字形
    // 逐字建四边形,10 人局就是上千个多余四边形 —— 视觉上和 4 向几乎没差别。
    const float o = 1.0f;
    AddTextA(dl, ImVec2(pos.x + o, pos.y + o), outline, text, font_size);
    AddTextA(dl, ImVec2(pos.x - o, pos.y + o), outline, text, font_size);
    AddTextA(dl, ImVec2(pos.x + o, pos.y - o), outline, text, font_size);
    AddTextA(dl, ImVec2(pos.x - o, pos.y - o), outline, text, font_size);
    AddTextA(dl, pos, color, text, font_size);
}

inline void DrawHeadIcon(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax,
                         ImTextureID tex, int tex_w, int tex_h, const Settings& s) {
    if (!tex || tex_w <= 0 || tex_h <= 0) return;
    const float bw = bmax.x - bmin.x;
    const float diameter = HeadIconDiameter(bw, s);
    const float radius   = diameter * 0.5f;
    const float cx  = (bmin.x + bmax.x) * 0.5f;
    const float top = bmin.y - 8.0f;
    ImVec2 center(cx, top - radius);
    DrawHeadIconPortrait(dl, center, radius, tex, tex_w, tex_h);
}

// 头像（圆形）+ 武器图标。返回「框顶上方被图标占用的高度(px)」，调用方据此把玩家名字
// 上移，避免名字压在头像/武器图标上（旧版头像与名字、武器图标三者挤在框顶重叠，很难看）。
// 顶部模式(weapon_icon_pos==0)：头像 + 武器图标作为一个整体「水平居中」摆在框顶上方,
// 不再让武器歪在头像右上角；右(1)/下(2)模式照旧贴边,不占顶部空间。
inline float DrawHeaderIcons(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax,
                             const Target& t, const Settings& s,
                             float top_reserved,
                             float& bottom_cursor_y) {
    const bool has_head = s.head_icon && t.has_head_icon && t.head_icon_id &&
                          t.head_icon_w > 0 && t.head_icon_h > 0;
    const bool has_weapon = s.weapon_icon && t.has_weapon_icon && t.weapon_icon_id &&
                            t.weapon_icon_w > 0 && t.weapon_icon_h > 0;
    if (!has_head && !has_weapon) return 0.0f;

    const float bw = bmax.x - bmin.x;
    const float cx = (bmin.x + bmax.x) * 0.5f;
    const float top_gap = 10.0f;

    float head_d = 0.0f, head_r = 0.0f;
    if (has_head) {
        head_d = HeadIconDiameter(bw, s);
        head_r = head_d * 0.5f;
    }

    // 武器图标尺寸（按真实宽高比；固定模式不看框宽）
    float w_w = 0.0f, w_h = 0.0f;
    if (has_weapon) {
        WeaponIconSize(bw, t.weapon_icon_w, t.weapon_icon_h, s, &w_w, &w_h);
    }

    auto draw_weapon = [&](ImVec2 wmin) {
        ImVec2 wmax(wmin.x + w_w, wmin.y + w_h);
        // 白色剪影资源必须上色 + 暗色偏移,否则亮墙/天空上几乎看不见。
        const ImU32 tint = s.color_weapon ? s.color_weapon : IM_COL32(255, 255, 255, 240);
        const ImU32 shadow = IM_COL32(0, 0, 0, 160);
        const float o = 1.0f;
        dl->AddImage(t.weapon_icon_id, ImVec2(wmin.x + o, wmin.y + o), ImVec2(wmax.x + o, wmax.y + o),
                     ImVec2(0, 0), ImVec2(1, 1), shadow);
        dl->AddImage(t.weapon_icon_id, ImVec2(wmin.x - o, wmin.y), ImVec2(wmax.x - o, wmax.y),
                     ImVec2(0, 0), ImVec2(1, 1), shadow);
        dl->AddImage(t.weapon_icon_id, wmin, wmax, ImVec2(0, 0), ImVec2(1, 1), tint);
    };

    const bool weapon_on_top = has_weapon && s.weapon_icon_pos == 0;

    // 顶部居中簇：头像 +（可选）顶部武器图标，整体水平居中于框顶上方。
    float consumed_top = 0.0f;
    if (has_head || weapon_on_top) {
        float cluster_gap = (has_head && weapon_on_top) ? 6.0f : 0.0f;
        float cluster_w = (has_head ? head_d : 0.0f) + cluster_gap + (weapon_on_top ? w_w : 0.0f);
        // 簇宽超过框宽时优先缩武器,避免多人头顶互相叠在一起。
        // 固定像素模式下必须跳过这一步:cap 由框宽推出,远距离会把武器压成几个像素,
        // 等于绕过固定大小又变回"越远越小"。用户要的就是不随距离变。
        const float cluster_cap = fmaxf(bw * 1.08f, head_d + 4.0f);
        if (weapon_on_top && !s.weapon_icon_fixed && cluster_w > cluster_cap && w_w > 1.0f) {
            const float keep = fmaxf(0.0f, cluster_cap - (has_head ? head_d : 0.0f) - cluster_gap);
            const float k = keep / w_w;
            w_w *= k;
            w_h *= k;
            cluster_w = (has_head ? head_d : 0.0f) + cluster_gap + w_w;
        }
        const float band_h = fmaxf(has_head ? head_d : 0.0f, weapon_on_top ? w_h : 0.0f);
        const float band_top = bmin.y - top_reserved - top_gap - band_h;
        float curx = cx - cluster_w * 0.5f;

        if (has_head) {
            ImVec2 center(curx + head_r, band_top + band_h * 0.5f);
            DrawHeadIconPortrait(dl, center, head_r, t.head_icon_id, t.head_icon_w, t.head_icon_h);
            curx += head_d + cluster_gap;
        }
        if (weapon_on_top) {
            draw_weapon(ImVec2(curx, band_top + (band_h - w_h) * 0.5f));
        }
        consumed_top = top_reserved + top_gap + band_h + 4.0f;
    }

    // 右侧武器:贴中线;下方武器留给 DrawTarget 在名字/距离之后再画,避免名字被挤到最底。
    if (has_weapon && !weapon_on_top && s.weapon_icon_pos == 1) {
        const float mid_y = (bmin.y + bmax.y) * 0.5f;
        draw_weapon(ImVec2(bmax.x + bar_internal::RightReservedWidth(s) + 8.0f,
                           mid_y - w_h * 0.5f));
    }

    return consumed_top;
}

// 底部武器图标(独立于顶部簇),由 DrawTarget 在文字堆叠后调用。
inline void DrawBottomWeaponIcon(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax,
                                 const Target& t, const Settings& s,
                                 float& bottom_cursor_y) {
    if (!s.weapon_icon || s.weapon_icon_pos != 2) return;
    if (!t.has_weapon_icon || !t.weapon_icon_id || t.weapon_icon_w <= 0 || t.weapon_icon_h <= 0) return;
    const float bw = bmax.x - bmin.x;
    const float cx = (bmin.x + bmax.x) * 0.5f;
    float w_w = 0.0f, w_h = 0.0f;
    WeaponIconSize(bw, t.weapon_icon_w, t.weapon_icon_h, s, &w_w, &w_h);
    ImVec2 wmin(cx - w_w * 0.5f, bottom_cursor_y);
    ImVec2 wmax(wmin.x + w_w, wmin.y + w_h);
    const ImU32 tint = s.color_weapon ? s.color_weapon : IM_COL32(255, 255, 255, 240);
    const ImU32 shadow = IM_COL32(0, 0, 0, 160);
    const float o = 1.0f;
    dl->AddImage(t.weapon_icon_id, ImVec2(wmin.x + o, wmin.y + o), ImVec2(wmax.x + o, wmax.y + o),
                 ImVec2(0, 0), ImVec2(1, 1), shadow);
    dl->AddImage(t.weapon_icon_id, ImVec2(wmin.x - o, wmin.y), ImVec2(wmax.x - o, wmax.y),
                 ImVec2(0, 0), ImVec2(1, 1), shadow);
    dl->AddImage(t.weapon_icon_id, wmin, wmax, ImVec2(0, 0), ImVec2(1, 1), tint);
    bottom_cursor_y += w_h + 6.0f;
}

// 弹药/蹲伏这类附属文字统一跟随玩家名字大小,和 AI(×0.92)、距离(×0.88) 一套逻辑。
inline float AmmoFontSize(const Settings& s) {
    return fmaxf(9.0f, (s.player_name_size > 0.0f ? s.player_name_size : 14.0f) * 0.85f);
}

// 参考实现的实战标签更接近描边文字：保留可读性，但去掉大块半透明底板，减少遮挡。
// known_width >= 0 时直接用调用方已经量好的宽度。四个调用方(顶栏/底栏/弹药/
// 自由摆放)全都为了排版先量了一次,进来又量一次 —— CalcTextSizeA 是逐码点解
// UTF-8 + 逐字查字形,中文玩家名尤其贵,一局十人下来每帧白量几十次。
inline void DrawTextPill(ImDrawList* dl, ImVec2 pos, const char* text, ImU32 color, float font_size = 0.0f,
                         float known_width = -1.0f) {
    if (!text || !text[0]) return;
    const float fs = font_size > 0.0f ? font_size : ImGui::GetFontSize();
    const float w = known_width >= 0.0f ? known_width : CalcTextSizeA(text, fs).x;
    ImVec2 text_pos(pos.x - w * 0.5f, pos.y);
    AddOutlinedTextA(dl, text_pos, color, text, fs);
}

inline void DrawTopStackText(ImDrawList* dl,
                             ImVec2 bmin,
                             ImVec2 bmax,
                             const char* text,
                             ImU32 color,
                             float font_size,
                             float& cursor_y) {
    if (!text || !text[0]) return;
    const float fs = fmaxf(8.0f, font_size);
    const ImVec2 ts = CalcTextSizeA(text, fs);
    cursor_y -= ts.y;
    DrawTextPill(dl, ImVec2((bmin.x + bmax.x) * 0.5f, cursor_y), text, color, fs, ts.x);
    cursor_y -= 6.0f;
}

inline void DrawBottomStackText(ImDrawList* dl,
                                ImVec2 bmin,
                                ImVec2 bmax,
                                const char* text,
                                ImU32 color,
                                float font_size,
                                float& cursor_y) {
    if (!text || !text[0]) return;
    const float fs = fmaxf(8.0f, font_size);
    const ImVec2 ts = CalcTextSizeA(text, fs);
    DrawTextPill(dl, ImVec2((bmin.x + bmax.x) * 0.5f, cursor_y), text, color, fs, ts.x);
    cursor_y += ts.y + 6.0f;
}

inline void DrawAmmo(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax,
                     int cur, int mx, const Settings& s) {
    if (mx <= 0) return;
    char buf[32];
    snprintf(buf, sizeof(buf), "%d/%d", cur, mx);
    // 弹药字号跟随玩家名字大小(和 AI ×0.92 / 距离 ×0.88 同一套), 原来直接用菜单字号,
    // 名字调大后整排信息里只有弹药还是小的。
    const float fs = AmmoFontSize(s);
    const ImVec2 ts = CalcTextSizeA(buf, fs);
    DrawTextPill(dl, ImVec2(bmax.x + bar_internal::RightReservedWidth(s) + 6.0f + ts.x * 0.5f,
                            bmin.y + 4.0f),
                 buf, s.color_ammo, fs, ts.x);
}

inline void DrawDistance(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax,
                         float dist_m, ImU32 color, float& bottom_cursor_y) {
    if (dist_m <= 0.0f) return;
    char buf[32];
    snprintf(buf, sizeof(buf), "%dm", (int)dist_m);
    DrawBottomStackText(dl, bmin, bmax, buf, color, ImGui::GetFontSize(), bottom_cursor_y);
}

inline void DrawSnapLine(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax, ImU32 color,
                         float thick = 1.35f, float top_offset = 0.0f) {
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    if (display.x <= 1.0f || display.y <= 1.0f) return;
    const ImVec2 origin(display.x * 0.5f, 0.0f);
    // 终点落在头像/顶栏文字下方,避免射线穿过特工头像。
    const ImVec2 target((bmin.x + bmax.x) * 0.5f, bmin.y - fmaxf(0.0f, top_offset));
    const float th = fmaxf(0.75f, thick);
    dl->AddLine(origin, target, WithAlpha(color, 175), th);
}

inline void DrawPlacedText(ImDrawList* dl,
                           ImVec2 bmin,
                           ImVec2 bmax,
                           const char* text,
                           ImU32 color,
                           int pos_mode,
                           float font_size,
                           float stack_index,
                           const Settings& s,
                           float top_occupied = 0.0f) {
    if (!text || !text[0]) return;
    const float fs = fmaxf(8.0f, font_size);
    ImVec2 ts = CalcTextSizeA(text, fs);
    const ImVec2 pad(6.0f, 3.0f);
    ImVec2 anchor;
    if (pos_mode == 1) {
        anchor = ImVec2(bmax.x + bar_internal::RightReservedWidth(s) + 10.0f + ts.x * 0.5f + pad.x,
                        bmin.y + stack_index * (fs + 8.0f));
    } else if (pos_mode == 2) {
        // 避开下方血/甲条占用区。
        anchor = ImVec2((bmin.x + bmax.x) * 0.5f,
                        bmax.y + bar_internal::BottomReservedHeight(s) + 10.0f +
                            stack_index * (fs + 8.0f));
    } else {
        // 避开上方血条/头像占用区。
        const float top_base = bmin.y - fmaxf(top_occupied, bar_internal::TopReservedHeight(s)) - 8.0f;
        anchor = ImVec2((bmin.x + bmax.x) * 0.5f,
                        top_base - (stack_index + 1.0f) * (fs + 8.0f));
    }
    DrawTextPill(dl, anchor, text, color, fs, ts.x);
}

inline void DrawInfoPill(ImDrawList* dl, ImVec2& pos, const char* text, ImU32 text_col, ImU32 bg_col) {
    if (!text || !text[0]) return;
    const ImVec2 pad(4.0f, 1.5f);
    const ImVec2 ts = ImGui::CalcTextSize(text);
    ImVec2 min(pos.x, pos.y);
    ImVec2 max(pos.x + ts.x + pad.x * 2.0f, pos.y + ts.y + pad.y * 2.0f);
    dl->AddRectFilled(min, max, bg_col, 4.0f);
    dl->AddRect(min, max, IM_COL32(255, 255, 255, 45), 4.0f, 0, 0.8f);
    dl->AddText(ImVec2(min.x + pad.x, min.y + pad.y), text_col, text);
    pos.y = max.y + 3.0f;
}

inline void DrawSpikeCarrierIcon(ImDrawList* dl, ImVec2& pos, float box_h) {
    const float radius = fmaxf(5.0f, fminf(8.0f, box_h * 0.075f));
    const ImVec2 center(pos.x + radius + 2.0f, pos.y + radius + 3.0f);
    const ImU32 body = IM_COL32(255, 88, 100, 242);

    dl->AddCircleFilled(center, radius + 1.5f, IM_COL32(20, 8, 12, 175), 16);
    dl->AddCircleFilled(center, radius, body, 16);
    dl->AddCircle(center, radius, IM_COL32(255, 220, 224, 220), 16, 1.0f);

    const ImVec2 fuse_base(center.x + radius * 0.35f, center.y - radius * 0.70f);
    const ImVec2 fuse_tip(center.x + radius * 0.78f, center.y - radius * 1.28f);
    dl->AddLine(fuse_base, fuse_tip, IM_COL32(255, 218, 146, 235), 1.4f);
    dl->AddCircleFilled(fuse_tip, 1.7f, IM_COL32(255, 239, 172, 245), 8);

    pos.y += radius * 2.0f + 6.0f;
}

inline void DrawOffscreenArrow(ImDrawList* dl, const Target& t, const Settings& s) {
    if (!s.offscreen_arrow) return;
    const ImVec2 dir(cosf(t.offscreen_angle), sinf(t.offscreen_angle));
    const ImVec2 perp(-dir.y, dir.x);
    const float scale = fmaxf(0.75f, s.offscreen_arrow_size / 18.0f);
    const ImVec2 base(t.offscreen_pos.x - dir.x * (18.0f * scale),
                      t.offscreen_pos.y - dir.y * (18.0f * scale));
    const ImVec2 tip(t.offscreen_pos.x + dir.x * (4.0f * scale),
                     t.offscreen_pos.y + dir.y * (4.0f * scale));
    const ImVec2 points[3] = {
        ImVec2(base.x - perp.x * (10.0f * scale), base.y - perp.y * (10.0f * scale)),
        tip,
        ImVec2(base.x + perp.x * (10.0f * scale), base.y + perp.y * (10.0f * scale)),
    };
    const bool highlight_spike = s.spike_marker && t.has_spike;
    const ImU32 col = WithAlpha(highlight_spike ? IM_COL32(255, 70, 86, 255) : s.color_offscreen, 225);
    const float th = fmaxf(1.2f, fminf(s.box_thickness, 1.8f));
    dl->AddLine(points[0], points[1], IM_COL32(0, 0, 0, 135), th + 1.2f);
    dl->AddLine(points[1], points[2], IM_COL32(0, 0, 0, 135), th + 1.2f);
    dl->AddLine(points[2], points[0], IM_COL32(0, 0, 0, 110), th + 1.0f);
    dl->AddLine(points[0], points[1], col, th);
    dl->AddLine(points[1], points[2], col, th);
    dl->AddLine(points[2], points[0], WithAlpha(col, 160), fmaxf(0.9f, th - 0.2f));
}

inline void DrawStatusPills(ImDrawList* dl, ImVec2 bmin, ImVec2 bmax, const Target& t, const Settings& s, ImU32 info_col) {
    if ((!s.spike_marker || !t.has_spike) &&
        (!s.crouch_marker || !t.is_crouched) &&
        (!s.weapon_text || s.weapon_text_pos != 1 || !t.weapon_name || !t.weapon_name[0])) {
        return;
    }
    ImVec2 pos(bmax.x + bar_internal::RightReservedWidth(s) + s.bar_gap + 4.0f, bmin.y);
    // 给右侧已有的弹药、名字和 AI 行让位，携带标记不能盖住这些信息。
    float occupied_h = 0.0f;
    if (s.ammo && t.ammo_max > 0) {
        occupied_h = AmmoFontSize(s) + 5.0f;
    }
    if (s.player_name && s.player_name_pos == 1 && t.player_name && t.player_name[0]) {
        occupied_h = fmaxf(occupied_h, fmaxf(8.0f, s.player_name_size) + 8.0f);
    }
    if (s.ai_label && s.player_name_pos == 1 && t.is_ai) {
        const float ai_size = fmaxf(10.0f, s.player_name_size * 0.92f);
        occupied_h = fmaxf(occupied_h, 2.0f * (ai_size + 8.0f));
    }
    pos.y += occupied_h;
    if (s.spike_marker && t.has_spike) {
        DrawSpikeCarrierIcon(dl, pos, bmax.y - bmin.y);
    }
    if (s.crouch_marker && t.is_crouched) {
        DrawInfoPill(dl, pos, "蹲伏", info_col, IM_COL32(10, 32, 42, 205));
    }
    if (s.weapon_text && s.weapon_text_pos == 1 && t.weapon_name && t.weapon_name[0]) {
        DrawInfoPill(dl, pos, t.weapon_name, s.color_weapon, IM_COL32(18, 20, 24, 188));
    }
}

inline void DrawTarget(ImDrawList* dl, const Target& t, const Settings& s) {
    if (!s.enabled) return;
    // 旧版每个目标都 `Settings draw_s = s;` 整体拷贝 200+ 字节，N 个玩家就 N 次拷贝。
    // 实际只有 cover_color && t.covered 时改两个颜色，用两个局部变量即可。
    const bool use_cover = s.cover_color && t.covered;
    const ImU32 box_color = use_cover ? s.color_cover_box : s.color_box;
    const ImU32 skel_color = use_cover ? s.color_cover_skeleton : s.color_skeleton;
    const ImU32 snap_line_color = use_cover ? s.color_cover_snap_line : s.color_snap_line;
    const ImU32 health_color = use_cover ? s.color_cover_health : s.color_health;
    const ImU32 armor_color = use_cover ? s.color_cover_armor : s.color_armor;
    const ImU32 info_color = use_cover ? s.color_cover_info : s.color_distance;

    if (t.offscreen) {
        DrawOffscreenArrow(dl, t, s);
        return;
    }

    if (s.box) {
        if (s.box_style == 1) {
            DrawCornerBox(dl, t.box_min, t.box_max, box_color, s.box_thickness);
        } else if (s.box_style == 2) {
            DrawEdgeBox(dl, t.box_min, t.box_max, box_color, s.box_thickness);
        } else {
            DrawBox(dl, t.box_min, t.box_max, box_color, s.box_thickness);
        }
    }

    if (s.health_bar)
        DrawHealthBar(dl, t.box_min, t.box_max, t.health, s, health_color);

    // 无甲为 0 时不画空轨道,少挡右侧信息/头像旁空间。
    if (s.armor_bar && t.armor > 0.01f)
        DrawArmorBar(dl, t.box_min, t.box_max, t.armor, s, armor_color);

    if (s.skeleton && t.has_skeleton) {
        DrawSkeleton(dl, t.joints, JOINT_COUNT, kDefaultBones, kDefaultBoneCount, s,
                     use_cover ? skel_color : 0,
                     t.joint_los_valid_mask, t.joint_visible_mask,
                     s.color_skeleton, s.color_cover_skeleton);
    }

    const float top_bar_reserved = bar_internal::TopReservedHeight(s);
    float bottom_cursor_y = t.box_max.y + bar_internal::BottomReservedHeight(s) + 10.0f;
    float header_top = 0.0f;
    if ((s.head_icon && t.has_head_icon) || (s.weapon_icon && t.has_weapon_icon))
        header_top = DrawHeaderIcons(dl, t.box_min, t.box_max, t, s,
                                     top_bar_reserved, bottom_cursor_y);

    if (s.ammo)
        DrawAmmo(dl, t.box_min, t.box_max, t.ammo_cur, t.ammo_max, s);

    const float top_occupied = fmaxf(header_top, top_bar_reserved);
    float top_text_cursor_y = t.box_min.y - top_occupied - 8.0f;

    // 先名字/武器文字,后距离:底部堆叠时名字贴框,距离在更外侧(更符合阅读习惯)。
    if (s.player_name && t.player_name && t.player_name[0]) {
        ImU32 name_col = s.color_name;
        if (s.spike_carrier_red_name && t.has_spike) {
            name_col = IM_COL32(255, 70, 86, 245);
        }
        if (s.player_name_pos == 0) {
            DrawTopStackText(dl, t.box_min, t.box_max, t.player_name, name_col,
                             s.player_name_size, top_text_cursor_y);
        } else if (s.player_name_pos == 2) {
            DrawBottomStackText(dl, t.box_min, t.box_max, t.player_name, name_col,
                                s.player_name_size, bottom_cursor_y);
        } else {
            DrawPlacedText(dl, t.box_min, t.box_max, t.player_name, name_col,
                           s.player_name_pos, s.player_name_size, 0.0f, s, top_occupied);
        }
    }
    // AI 标签:不限名字位置;人机常无玩家名,否则右侧/下方模式下完全看不出是 AI。
    if (s.ai_label && t.is_ai) {
        const float ai_size = fmaxf(10.0f, s.player_name_size * 0.92f);
        if (s.player_name_pos == 2) {
            DrawBottomStackText(dl, t.box_min, t.box_max, "AI", s.color_ai,
                                ai_size, bottom_cursor_y);
        } else if (s.player_name_pos == 1) {
            DrawPlacedText(dl, t.box_min, t.box_max, "AI", s.color_ai,
                           1, ai_size, 1.0f, s, top_occupied);
        } else {
            DrawTopStackText(dl, t.box_min, t.box_max, "AI", s.color_ai,
                             ai_size, top_text_cursor_y);
        }
    }
    if (s.weapon_text && s.weapon_text_pos != 1 && t.weapon_name && t.weapon_name[0]) {
        if (s.weapon_text_pos == 0) {
            DrawTopStackText(dl, t.box_min, t.box_max, t.weapon_name, s.color_weapon,
                             s.weapon_text_size, top_text_cursor_y);
        } else if (s.weapon_text_pos == 2) {
            DrawBottomStackText(dl, t.box_min, t.box_max, t.weapon_name, s.color_weapon,
                                s.weapon_text_size, bottom_cursor_y);
        } else {
            DrawPlacedText(dl, t.box_min, t.box_max, t.weapon_name, s.color_weapon,
                           s.weapon_text_pos, s.weapon_text_size, 0.0f, s, top_occupied);
        }
    }

    if (s.distance) {
        // 距离字号跟随名字,比固定菜单字号更协调。
        const float dist_fs = fmaxf(10.0f, s.player_name_size * 0.88f);
        if (t.distance_m > 0.0f) {
            char buf[32];
            snprintf(buf, sizeof(buf), "%dm", (int)t.distance_m);
            DrawBottomStackText(dl, t.box_min, t.box_max, buf, info_color, dist_fs, bottom_cursor_y);
        }
    }

    // 底部武器放在名字/距离之后,阅读顺序:框 → 名 → 距离 → 武器。
    DrawBottomWeaponIcon(dl, t.box_min, t.box_max, t, s, bottom_cursor_y);

    if (s.snap_line)
        DrawSnapLine(dl, t.box_min, t.box_max, snap_line_color,
                     fmaxf(0.8f, s.box_thickness * 0.55f), top_occupied);

    DrawStatusPills(dl, t.box_min, t.box_max, t, s, info_color);
}

inline void DrawTargets(const Target* targets, int count,
                        const Settings& s, ImDrawList* dl = nullptr) {
    if (!s.enabled || count <= 0 || !targets) return;
    if (!dl) dl = ImGui::GetForegroundDrawList();
    for (int i = 0; i < count; ++i) DrawTarget(dl, targets[i], s);
}

inline void DrawTargets(const Target* targets, int count) {
    DrawTargets(targets, count, g_settings, nullptr);
}

} // namespace ESP

#endif // ANDROID_DRAW_ESP_H
