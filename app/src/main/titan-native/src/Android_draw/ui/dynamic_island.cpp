#include "ui_common.h"
#include "draw.h"
#include "render/esp_assets.h"
#include "runtime/codv_runtime.h"
#include "runtime/overlay_config_state.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>

extern std::atomic<bool> g_menu_visible;

namespace UI {

ImVec2 g_di_bounds_min(0.0f, 0.0f);
ImVec2 g_di_bounds_max(0.0f, 0.0f);
float  g_di_draw_alpha = 1.0f;

namespace {

struct IslandBounds {
    ImVec2 min;
    ImVec2 max;
};

struct IslandVisualState {
    float width = 0.0f;
    float height = 0.0f;
    float label_alpha = 0.0f;
    float response_phase = 1.0f;
    bool initialized = false;
};

static IslandVisualState s_visual;

struct WeaponStatusVisualState {
    int weapon_id = 0;
    int ammo_cur = 0;
    int ammo_max = 0;
    int ammo_reserve = 0;
    int previous_weapon_id = 0;
    int previous_ammo_cur = 0;
    int previous_ammo_max = 0;
    int previous_ammo_reserve = 0;
    bool firing = false;
    bool active = false;
    bool initialized = false;
    bool switching = false;
    double show_until = 0.0;
    float alpha = 0.0f;
    float switch_t = 1.0f;
};

static WeaponStatusVisualState s_weapon;

struct SpikeCountdownVisualState {
    bool active = false;
    bool initialized = false;
    int color_zone = 0;
    float remaining = 0.0f;
    float fill = 0.0f;
    float alpha = 0.0f;
    ImVec4 color = ImVec4(0.20f, 0.84f, 0.40f, 1.0f);
};

static SpikeCountdownVisualState s_spike;

static IslandBounds MakeIslandBounds(float cx,
                                     float cy,
                                     float island_w,
                                     float island_h,
                                     float press_t,
                                     float jelly_x,
                                     float jelly_y) {
    const float press_x = 1.0f - 0.026f * press_t;
    const float press_y = 1.0f - 0.036f * press_t;
    const float bx_scale = ImClamp(press_x + jelly_x, 0.90f, 1.16f);
    const float by_scale = ImClamp(press_y + jelly_y, 0.84f, 1.18f);
    const float draw_w = island_w * bx_scale;
    const float draw_h = island_h * by_scale;
    return {
        ImVec2(cx - draw_w * 0.5f, cy - draw_h * 0.5f),
        ImVec2(cx + draw_w * 0.5f, cy + draw_h * 0.5f),
    };
}

static IslandBounds MakeIslandHitBounds(const IslandBounds& visual,
                                        const ImVec2& disp,
                                        float hit_slop) {
    IslandBounds out{
        ImVec2(visual.min.x - hit_slop, visual.min.y - hit_slop),
        ImVec2(visual.max.x + hit_slop, visual.max.y + hit_slop),
    };
    out.min.x = ImClamp(out.min.x, 0.0f, ImMax(1.0f, disp.x - 1.0f));
    out.min.y = ImClamp(out.min.y, 0.0f, ImMax(1.0f, disp.y - 1.0f));
    out.max.x = ImClamp(out.max.x, out.min.x + 1.0f, ImMax(out.min.x + 1.0f, disp.x));
    out.max.y = ImClamp(out.max.y, out.min.y + 1.0f, ImMax(out.min.y + 1.0f, disp.y));
    return out;
}

static float Approach(float current, float target, float speed, float dt) {
    if (!std::isfinite(current) || current <= 0.0f) {
        return target;
    }
    const float step = ImClamp(speed * dt, 0.0f, 1.0f);
    return current + (target - current) * step;
}

static void UpdateWeaponStatusVisual(float dt) {
    const titan::codv::SelfWeaponStatusSnapshot input =
        titan::codv::GetSelfWeaponStatusSnapshot();
    const double now = ImGui::GetTime();

    if (input.valid && input.weapon_id > 0) {
        const bool weapon_changed = !s_weapon.initialized || input.weapon_id != s_weapon.weapon_id;
        const bool ammo_changed = s_weapon.initialized && !weapon_changed &&
            (input.ammo_cur != s_weapon.ammo_cur ||
             input.ammo_max != s_weapon.ammo_max ||
             input.ammo_reserve != s_weapon.ammo_reserve);
        const bool firing_stopped = s_weapon.firing && !input.firing;

        if (weapon_changed) {
            if (s_weapon.initialized) {
                s_weapon.previous_weapon_id = s_weapon.weapon_id;
                s_weapon.previous_ammo_cur = s_weapon.ammo_cur;
                s_weapon.previous_ammo_max = s_weapon.ammo_max;
                s_weapon.previous_ammo_reserve = s_weapon.ammo_reserve;
                s_weapon.switch_t = 0.0f;
                s_weapon.switching = s_weapon.previous_weapon_id > 0;
            }
            s_weapon.active = true;
            s_weapon.show_until = now + 1.8;
            s_visual.response_phase = 0.0f;
        }
        if (input.firing || ammo_changed) {
            s_weapon.active = true;
            s_weapon.show_until = std::max(s_weapon.show_until, now + 1.0);
        } else if (firing_stopped) {
            s_weapon.active = true;
            s_weapon.show_until = std::max(s_weapon.show_until, now + 1.0);
        }

        s_weapon.weapon_id = input.weapon_id;
        s_weapon.ammo_cur = input.ammo_cur;
        s_weapon.ammo_max = input.ammo_max;
        s_weapon.ammo_reserve = input.ammo_reserve;
        s_weapon.firing = input.firing;
        s_weapon.initialized = true;
    } else {
        s_weapon.firing = false;
    }

    if (s_weapon.switching) {
        s_weapon.switch_t = ImMin(1.0f, s_weapon.switch_t + dt / 0.34f);
        if (s_weapon.switch_t >= 1.0f) {
            s_weapon.switching = false;
            s_weapon.previous_weapon_id = 0;
        }
    }

    if (s_weapon.active && !s_weapon.firing && now >= s_weapon.show_until) {
        s_weapon.active = false;
    }
    const float target_alpha = s_weapon.active ? 1.0f : 0.0f;
    const float speed = s_weapon.active ? 18.0f : 7.0f;
    s_weapon.alpha += (target_alpha - s_weapon.alpha) * ImClamp(speed * dt, 0.0f, 1.0f);
    if (!s_weapon.active && s_weapon.alpha < 0.002f) {
        s_weapon.alpha = 0.0f;
    }
}

static ImVec4 SpikeCountdownTargetColor(float remaining) {
    if (remaining < 3.5f) {
        return ImVec4(0.98f, 0.20f, 0.25f, 1.0f);
    }
    if (remaining < 7.0f) {
        return ImVec4(1.00f, 0.56f, 0.14f, 1.0f);
    }
    return ImVec4(0.20f, 0.84f, 0.40f, 1.0f);
}

static int SpikeCountdownColorZone(float remaining) {
    return remaining < 3.5f ? 2 : (remaining < 7.0f ? 1 : 0);
}

static void UpdateSpikeCountdownVisual(float dt) {
    const auto& world = titan::codv::GetOverlayConfigSnapshotRef().world;
    // The original-style panel replaces the old island countdown. Retain the
    // island fallback when the panel is disabled, without double drawing.
    const bool enabled = world.draw_spike_countdown && !world.draw_spike_status;
    const titan::codv::SpikeCountdownSnapshot input =
        titan::codv::GetSpikeCountdownSnapshot();
    const bool active = enabled && input.active && input.remaining_seconds > 0.0f;

    if (active) {
        const float total = ImMax(0.01f, input.total_seconds);
        const float remaining = ImClamp(input.remaining_seconds, 0.0f, total);
        const int zone = SpikeCountdownColorZone(remaining);
        const ImVec4 target_color = SpikeCountdownTargetColor(remaining);
        if (!s_spike.initialized) {
            s_spike.remaining = remaining;
            s_spike.fill = remaining / total;
            s_spike.color = target_color;
            s_spike.color_zone = zone;
            s_spike.initialized = true;
        } else if (zone != s_spike.color_zone) {
            s_spike.color_zone = zone;
            s_visual.response_phase = 0.0f;
        }
        if (!s_spike.active) {
            s_visual.response_phase = 0.0f;
        }
        s_spike.remaining = remaining;
        s_spike.fill = Approach(s_spike.fill, remaining / total, 16.0f, dt);
        const float color_t = 1.0f - std::exp(-7.5f * dt);
        s_spike.color.x += (target_color.x - s_spike.color.x) * color_t;
        s_spike.color.y += (target_color.y - s_spike.color.y) * color_t;
        s_spike.color.z += (target_color.z - s_spike.color.z) * color_t;
    }

    s_spike.active = active;
    const float target_alpha = active ? 1.0f : 0.0f;
    const float alpha_speed = active ? 16.0f : 8.0f;
    s_spike.alpha += (target_alpha - s_spike.alpha) *
                     ImClamp(alpha_speed * dt, 0.0f, 1.0f);
    if (!active && s_spike.alpha < 0.002f) {
        s_spike.alpha = 0.0f;
        s_spike.initialized = false;
    }
}

}  // namespace

void TickDynamicIsland(bool handle_hit) {
    if (!IsDynamicIslandEnabled()) {
        handle_hit = false;
    }
    static float anim_t        = 0.0f;
    static float press_t       = 0.0f;
    static float jelly_t       = -1.0f;
    static float jelly_power   = 0.0f;
    static bool  prev_visible  = true;
    const float kSlideDur = 0.75f;
    const float kAlphaDur = 0.40f;

    const float dt = FrameDeltaTime(1.0f / 30.0f);
    anim_t += dt;
    s_visual.response_phase = ImMin(1.0f, s_visual.response_phase + dt / 0.58f);
    UpdateWeaponStatusVisual(dt);
    UpdateSpikeCountdownVisual(dt);

    const bool cur_visible = g_menu_visible.load();
    if (cur_visible != prev_visible) {
        jelly_t = 0.0f;
        jelly_power = 0.72f;
        s_visual.response_phase = 0.0f;
        prev_visible = cur_visible;
    }

    const float p_slide = ImClamp(anim_t / kSlideDur, 0.0f, 1.0f);
    const float p_alpha = ImClamp(anim_t / kAlphaDur, 0.0f, 1.0f);
    g_di_draw_alpha = p_alpha;

    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    const float dx = p_slide - 1.0f;
    const float ease = 1.0f + c3 * dx * dx * dx + c1 * dx * dx;

    const ImVec2 disp = GetUiDisplaySize();
    const float disp_w = disp.x;
    const float disp_min_side = ImMin(disp.x, disp.y);
    ImFont* font = ImGui::GetFont();
    const float font_sz = ImGui::GetFontSize() * 0.92f;
    const ImVec2 brand_ts = CalcStaticTextSizeCached(font, font_sz, kTitanBrand);

    // 方角信息卡(参考 Zenith 顶部信息岛):两行文字(品牌 + 状态)撑起高度,
    // 收起态更方正;左侧再留一个正方形品牌图标块。比旧的横向药丸更高、更"方"。
    const float base_h = ImMax(52.0f, brand_ts.y * 2.0f + 22.0f);
    const float text_col_w = ImMax(brand_ts.x, base_h * 1.9f);
    const float closed_w = ImClamp(base_h * 0.60f + text_col_w + base_h * 0.9f,
                                   base_h * 2.6f,
                                   ImMax(base_h * 2.6f, disp_w * 0.24f));
    const float open_w = ImClamp(base_h * 0.60f + brand_ts.x + base_h * 0.7f,
                                 base_h * 2.1f,
                                 ImMax(base_h * 2.1f, disp_w * 0.18f));
    const float closed_t = cur_visible ? 0.0f : 1.0f;

    const float target_h = base_h;
    const float normal_target_w = open_w + (closed_w - open_w) * closed_t;
    const bool weapon_transition_visible = s_weapon.active || s_weapon.alpha > 0.01f;
    const bool spike_transition_visible = s_spike.active || s_spike.alpha > 0.01f;
    const float weapon_target_w = ImMin(disp_w * 0.34f, base_h * 4.65f);
    const float spike_target_w = ImMin(disp_w * 0.42f, base_h * 5.35f);
    const float combined_target_w = ImMin(disp_w * 0.62f, base_h * 8.20f);
    const float target_w = spike_transition_visible && weapon_transition_visible
        ? ImMax(normal_target_w, combined_target_w)
        : (spike_transition_visible
        ? ImMax(normal_target_w, spike_target_w)
        : (weapon_transition_visible
            ? ImMax(normal_target_w, weapon_target_w)
            : normal_target_w));
    // The compact state has no safe text column. Fade labels out completely
    // before the width finishes collapsing instead of squeezing/clipping them.
    const float target_label_alpha = closed_t;
    if (!s_visual.initialized) {
        s_visual.width = target_w;
        s_visual.height = target_h;
        s_visual.label_alpha = target_label_alpha;
        s_visual.initialized = true;
    } else {
        s_visual.width = Approach(s_visual.width, target_w, 12.0f, dt);
        s_visual.height = Approach(s_visual.height, target_h, 12.0f, dt);
        s_visual.label_alpha = Approach(s_visual.label_alpha, target_label_alpha, 20.0f, dt);
    }

    const float island_h = ImMax(base_h, s_visual.height);
    const float island_w = ImMax(island_h * 1.9f, s_visual.width);
    // 手游常在顶部 0..100px 绘制健康公告、聊天条或刘海安全区。信标若贴顶会
    // 被游戏 UI 完全盖住，用户既看不见也无法点开主菜单。
    const float top_pad = ImMax(112.0f, disp_min_side * 0.090f);

    const float start_y = -island_h - 20.0f;
    // 「灵动岛上下」偏移(-120~240)拖到极端值会把整块岛推出屏幕顶部/底部,
    // 表现就是「灵动岛消失」。这里把稳态位置钳制回可视区(顶部留 4px、底部留岛高+4px),
    // 让偏移只在屏内滑动而永远推不出画面。入场动画起点 start_y 仍在屏外,滑入不受影响。
    float target_y = top_pad + DynamicIslandOffsetY();
    {
        const float min_y = 4.0f;
        const float max_y = ImMax(min_y, disp.y - island_h - 4.0f);
        target_y = ImClamp(target_y, min_y, max_y);
    }
    const float y = start_y + (target_y - start_y) * ease;
    const float cx = disp_w * 0.5f;
    const float cy = y + island_h * 0.5f;

    float jelly_x = 0.0f;
    float jelly_y = 0.0f;
    if (jelly_t >= 0.0f) {
        jelly_t += dt;
        const float dur = 0.82f;
        if (jelly_t > dur) {
            jelly_t = -1.0f;
            jelly_power = 0.0f;
        } else {
            const float phase = ImClamp(jelly_t / dur, 0.0f, 1.0f);
            const float wave = std::sin(phase * IM_PI) * (1.0f - phase);
            jelly_x = jelly_power * wave * 0.024f;
            jelly_y = -jelly_power * wave * 0.018f;
        }
    }

    const IslandBounds visual_for_hit =
        MakeIslandBounds(cx, cy, island_w, island_h, press_t, jelly_x, jelly_y);

    if (handle_hit) {
        const float hit_slop = ImClamp(island_h * 0.68f, 20.0f, 38.0f);
        const IslandBounds hit = MakeIslandHitBounds(visual_for_hit, disp, hit_slop);
        const ImVec2 hit_size(hit.max.x - hit.min.x, hit.max.y - hit.min.y);
        ImGui::SetNextWindowPos(hit.min, ImGuiCond_Always);
        ImGui::SetNextWindowSize(hit_size, ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGuiWindowFlags fl = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize
                            | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings
                            | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse
                            | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoNav
                            | ImGuiWindowFlags_NoFocusOnAppearing;
        ImGui::Begin("##island_hit", nullptr, fl);
        const bool clicked = ImGui::InvisibleButton("##island_btn", hit_size, kTouchPressFlags);
        const bool held = ImGui::IsItemActive();
        ImGui::End();
        ImGui::PopStyleVar(3);

        const float press_target = held ? 1.0f : 0.0f;
        press_t += (press_target - press_t) * ImClamp(dt * 24.0f, 0.0f, 1.0f);
        if (clicked) {
            g_menu_visible.store(!g_menu_visible.load());
            jelly_t = 0.0f;
            jelly_power = 1.0f;
            s_visual.response_phase = 0.0f;
        }
    }

    const IslandBounds visual =
        MakeIslandBounds(cx, cy, island_w, island_h, press_t, jelly_x, jelly_y);
    g_di_bounds_min = visual.min;
    g_di_bounds_max = visual.max;
}

float MenuMorphT(float anim) {
    if (anim <= 0.0f) return 0.0f;
    if (anim >= 1.0f) return 1.0f;
    // A monotonic membrane spread avoids the old overshoot snap at the end.
    const float t = ImClamp(anim, 0.0f, 1.0f);
    const float smooth = t * t * (3.0f - 2.0f * t);
    return ImClamp(smooth + std::sin(t * IM_PI) * 0.018f, 0.0f, 1.0f);
}

void DrawDynamicIsland() {
    if (!IsDynamicIslandEnabled()) {
        return;
    }
    const ImVec2 p_min = g_di_bounds_min;
    const ImVec2 p_max = g_di_bounds_max;
    const float p_alpha = ImClamp(g_di_draw_alpha, 0.0f, 1.0f);
    if (p_alpha <= 0.004f) {
        return;
    }
    const float draw_w = p_max.x - p_min.x;
    const float draw_h = p_max.y - p_min.y;
    if (draw_w <= 1.0f || draw_h <= 1.0f) {
        return;
    }
    const float cy = (p_min.y + p_max.y) * 0.5f;
    const float now = static_cast<float>(ImGui::GetTime());
    ImFont* font = ImGui::GetFont();
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const float cut = ImClamp(draw_h * 0.17f, 6.0f, 22.0f);
    const float stroke = ImMax(1.0f, draw_h * 0.018f);
    const float response = ImClamp(s_visual.response_phase, 0.0f, 1.0f);
    const float response_glow = (1.0f - response) * (1.0f - response);
    const float spike_alpha = ImClamp(s_spike.alpha, 0.0f, 1.0f) * p_alpha;
    const float weapon_alpha = ImClamp(s_weapon.alpha, 0.0f, 1.0f) * p_alpha;
    const float normal_alpha = 1.0f - ImMax(ImClamp(s_spike.alpha, 0.0f, 1.0f),
                                            ImClamp(weapon_alpha, 0.0f, 1.0f));

    DrawCutRectFilled(dl, ImVec2(p_min.x + 1.5f, p_min.y + 3.0f),
                      ImVec2(p_max.x + 1.5f, p_max.y + 3.0f),
                      ColorU32(ImVec4(0.02f, 0.01f, 0.04f, 1.0f), 0.12f * p_alpha), cut);
    DrawCutRectFilled(dl, p_min, p_max, ColorU32(T.track, 0.22f * p_alpha), cut);
    DrawCutRectOutline(dl, p_min, p_max,
                       ColorU32(T.accent, (0.66f + response_glow * 0.28f) * p_alpha),
                       cut, stroke);

    const ImVec2 core(p_min.x + draw_h * 0.48f, cy);
    const float core_r = draw_h * 0.255f;
    const float ring_a = now * 0.52f;
    dl->PathArcTo(core, core_r, ring_a, ring_a + IM_PI * 1.18f, 20);
    dl->PathStroke(ColorU32(T.accent, 0.82f * p_alpha), 0, stroke * 1.15f);
    dl->PathArcTo(core, core_r * 0.78f, -ring_a * 0.72f,
                  -ring_a * 0.72f + IM_PI * 0.92f, 16);
    dl->PathStroke(ColorU32(T.nucleus, 0.72f * p_alpha), 0, stroke);
    DrawCellGlyph(dl, core, draw_h * 0.46f, CellGlyphCore,
                  ColorU32(T.membrane, 0.98f * p_alpha), now * 0.35f, p_alpha);

    const float divider_x = p_min.x + draw_h * 0.86f;
    dl->AddLine(ImVec2(divider_x, p_min.y + draw_h * 0.20f),
                ImVec2(divider_x, p_max.y - draw_h * 0.20f),
                ColorU32(T.edge, 0.78f * p_alpha), stroke);

    const float node_zone_w = draw_h * 0.72f;
    const float text_x = divider_x + draw_h * 0.16f;
    const float text_right = ImMax(text_x + 8.0f, p_max.x - node_zone_w);
    const float text_w = ImMax(8.0f, text_right - text_x - draw_h * 0.08f);
    const float label_alpha = ImClamp(s_visual.label_alpha, 0.0f, 1.0f) * p_alpha * normal_alpha;
    if (label_alpha > 0.01f) {
        const char* title = "WBC SIGNAL";
        char info[48];
        std::snprintf(info, sizeof(info), "%s / %.0f FPS",
                      g_menu_visible.load() ? "PANEL OPEN" : "CORE READY",
                      static_cast<double>(ImGui::GetIO().Framerate));
        const float title_fs = FitTextSize(font, title, ImGui::GetFontSize() * 0.82f, text_w);
        const float sub_fs = FitTextSize(font, info, ImGui::GetFontSize() * 0.54f, text_w);
        const ImVec2 title_sz = CalcStaticTextSizeCached(font, title_fs, title);
        const ImVec2 sub_sz = CalcStaticTextSizeCached(font, sub_fs, info);
        const float row_gap = ImMax(2.0f, draw_h * 0.045f);
        const float text_y = cy - (title_sz.y + row_gap + sub_sz.y) * 0.5f;
        dl->PushClipRect(ImVec2(text_x, p_min.y + stroke),
                         ImVec2(text_right, p_max.y - stroke), true);
        dl->AddText(font, title_fs, SnapText(ImVec2(text_x, text_y)),
                    ColorU32(T.text, 0.98f * label_alpha), title);
        dl->AddText(font, sub_fs, SnapText(ImVec2(text_x, text_y + title_sz.y + row_gap)),
                    ColorU32(T.muted, 0.88f * label_alpha), info);
        dl->PopClipRect();
    }

    if (spike_alpha > 0.01f) {
        const bool show_weapon = weapon_alpha > 0.01f && s_weapon.weapon_id > 0;
        const float content_right = p_max.x - cut * 0.70f;
        const float split_x = text_x + (content_right - text_x) * 0.60f;
        const float content_left = show_weapon ? split_x + draw_h * 0.18f : text_x;
        const ImU32 countdown_color = ColorU32(s_spike.color, spike_alpha);
        const float info_left = content_left;
        const float info_width = ImMax(8.0f, content_right - info_left);
        char countdown_text[24];
        if (s_spike.remaining < 10.0f) {
            const float tenths = ImMin(9.9f, std::floor(s_spike.remaining * 10.0f) * 0.1f);
            std::snprintf(countdown_text, sizeof(countdown_text), "%.1fs",
                          static_cast<double>(ImMax(0.0f, tenths)));
        } else {
            std::snprintf(countdown_text, sizeof(countdown_text), "%ds",
                          static_cast<int>(std::ceil(s_spike.remaining)));
        }

        const char* spike_title = "爆能器";
        const float title_fs = FitTextSize(font, spike_title,
                                            ImGui::GetFontSize() * 0.58f,
                                            info_width * 0.52f);
        const float time_fs = FitTextSize(font, countdown_text,
                                           ImGui::GetFontSize() * 0.88f,
                                           info_width * 0.42f);
        const ImVec2 time_size = CalcStaticTextSizeCached(font, time_fs, countdown_text);
        const float text_y = p_min.y + draw_h * 0.17f;
        if (show_weapon) {
            dl->AddLine(ImVec2(split_x, p_min.y + draw_h * 0.20f),
                        ImVec2(split_x, p_max.y - draw_h * 0.20f),
                        ColorU32(T.edge, 0.72f * spike_alpha), stroke);
        }
        dl->PushClipRect(ImVec2(info_left, p_min.y + stroke),
                         ImVec2(content_right, p_max.y - stroke), true);
        dl->AddText(font, title_fs, SnapText(ImVec2(info_left, text_y)),
                    ColorU32(T.muted, 0.92f * spike_alpha), spike_title);
        dl->AddText(font, time_fs,
                    SnapText(ImVec2(content_right - time_size.x, text_y - time_size.y * 0.10f)),
                    countdown_color, countdown_text);

        const float bar_y = p_max.y - draw_h * 0.23f;
        const float bar_h = ImClamp(draw_h * 0.095f, 3.0f, 7.0f);
        const ImVec2 bar_min(info_left, bar_y);
        const ImVec2 bar_max(content_right, bar_y + bar_h);
        const float bar_rounding = bar_h * 0.5f;
        dl->AddRectFilled(bar_min, bar_max, ColorU32(T.edge, 0.52f * spike_alpha),
                          bar_rounding);
        const float fill_right = bar_min.x + (bar_max.x - bar_min.x) *
                                 ImClamp(s_spike.fill, 0.0f, 1.0f);
        if (fill_right > bar_min.x + 0.5f) {
            dl->AddRectFilled(bar_min, ImVec2(fill_right, bar_max.y),
                              countdown_color, bar_rounding);
        }
        dl->PopClipRect();
    }

    if (weapon_alpha > 0.01f && s_weapon.weapon_id > 0) {
        const float all_right = p_max.x - cut * 0.70f;
        const float split_x = text_x + (all_right - text_x) * 0.60f;
        const float weapon_right = spike_alpha > 0.01f
            ? split_x - draw_h * 0.18f
            : all_right;
        const float switch_t = s_weapon.switching
            ? ImClamp(s_weapon.switch_t, 0.0f, 1.0f)
            : 1.0f;
        const float switch_ease = switch_t * switch_t * (3.0f - 2.0f * switch_t);
        const float weapon_content_alpha = weapon_alpha * switch_ease;
        const float weapon_left = text_x + draw_h * 0.22f * (1.0f - switch_ease);
        const float content_w = ImMax(1.0f, weapon_right - weapon_left);
        const float weapon_h = ImMin(draw_h * 0.84f, draw_h - stroke * 2.0f);
        const float icon_box_w = ImClamp(content_w * 0.52f,
                                         weapon_h * 1.18f,
                                         content_w * 0.60f);
        const ImVec2 icon_center(weapon_right - icon_box_w * 0.5f, cy);
        const ImVec2 icon_min(icon_center.x - icon_box_w * 0.5f,
                              icon_center.y - weapon_h * 0.5f);
        const ImVec2 icon_max(icon_center.x + icon_box_w * 0.5f,
                              icon_center.y + weapon_h * 0.5f);
        const titan::codv::EspTextureAsset* icon =
            titan::codv::EspAssetManager::instance().GetWeaponIcon(s_weapon.weapon_id);
        if (icon != nullptr && icon->valid()) {
            // Fit the source bitmap inside the icon box without stretching either axis.
            const float scale = ImMin(icon_box_w / ImMax(1.0f, icon->width),
                                      weapon_h / ImMax(1.0f, icon->height));
            const float draw_w = ImMax(1.0f, icon->width * scale);
            const float draw_h = ImMax(1.0f, icon->height * scale);
            const ImVec2 draw_min(icon_center.x - draw_w * 0.5f,
                                  icon_center.y - draw_h * 0.5f);
            const ImVec2 draw_max(icon_center.x + draw_w * 0.5f,
                                  icon_center.y + draw_h * 0.5f);
            dl->AddImageRounded((ImTextureID)icon->texture_id, draw_min, draw_max,
                                ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f),
                                ColorU32(T.text, weapon_content_alpha), ImMin(draw_w, draw_h) * 0.16f);
        } else {
            DrawCellGlyph(dl, icon_center, weapon_h * 0.72f, CellGlyphLibrary,
                          ColorU32(T.accent, weapon_content_alpha), now * 0.28f,
                          weapon_content_alpha);
        }

        const char* weapon_name =
            titan::codv::EspAssetManager::instance().GetWeaponName(s_weapon.weapon_id);
        if (!weapon_name || !weapon_name[0]) weapon_name = "WEAPON";
        char ammo_text[32];
        if (s_weapon.ammo_max > 0) {
            std::snprintf(ammo_text, sizeof(ammo_text), "%d / %d",
                          s_weapon.ammo_cur, s_weapon.ammo_reserve);
        } else {
            std::snprintf(ammo_text, sizeof(ammo_text), "%s", "MELEE");
        }
        const float weapon_text_x = weapon_left;
        const float weapon_text_right = icon_min.x - draw_h * 0.10f;
        const float weapon_text_w = ImMax(8.0f, weapon_text_right - weapon_text_x);
        const float weapon_name_fs = FitTextSize(font, weapon_name,
                                                  ImGui::GetFontSize() * 0.68f,
                                                  weapon_text_w);
        const float weapon_ammo_fs = FitTextSize(font, ammo_text,
                                                  ImGui::GetFontSize() * 0.92f,
                                                  weapon_text_w);
        const ImVec2 weapon_name_sz = CalcStaticTextSizeCached(font, weapon_name_fs, weapon_name);
        const ImVec2 weapon_ammo_sz = CalcStaticTextSizeCached(font, weapon_ammo_fs, ammo_text);
        const float weapon_gap = ImMax(1.0f, draw_h * 0.035f);
        const float weapon_text_y = cy - (weapon_name_sz.y + weapon_gap + weapon_ammo_sz.y) * 0.5f;
        dl->PushClipRect(ImVec2(weapon_text_x, p_min.y + stroke),
                         ImVec2(weapon_text_right, p_max.y - stroke), true);
        dl->AddText(font, weapon_name_fs, SnapText(ImVec2(weapon_text_x, weapon_text_y)),
                    ColorU32(T.muted, 0.88f * weapon_content_alpha), weapon_name);
        dl->AddText(font, weapon_ammo_fs,
                    SnapText(ImVec2(weapon_text_x, weapon_text_y + weapon_name_sz.y + weapon_gap)),
                    ColorU32(s_weapon.firing ? T.accent : T.text,
                             0.98f * weapon_content_alpha), ammo_text);
        dl->PopClipRect();
    }

    const float nodes_x0 = p_max.x - node_zone_w * 0.74f;
    const float nodes_x1 = p_max.x - node_zone_w * 0.20f;
    dl->AddLine(ImVec2(nodes_x0, cy), ImVec2(nodes_x1, cy),
                ColorU32(T.edge, 0.70f * p_alpha * normal_alpha), stroke);
    const float travelling = std::fmod(now * 0.34f, 1.0f);
    for (int i = 0; i < 3; ++i) {
        const float t = static_cast<float>(i) * 0.5f;
        const float x = nodes_x0 + (nodes_x1 - nodes_x0) * t;
        const float d = std::fabs(travelling - t);
        const float activity = ImClamp(1.0f - ImMin(d, 1.0f - d) * 3.2f, 0.16f, 1.0f);
        dl->AddCircleFilled(ImVec2(x, cy), draw_h * (0.035f + activity * 0.018f),
                            ColorU32(i == 1 ? T.nucleus : T.accent,
                                     (0.32f + activity * 0.52f) * p_alpha * normal_alpha), 14);
    }

    const float rail_y = p_max.y - ImMax(3.0f, draw_h * 0.075f);
    const float rail_min_x = divider_x + draw_h * 0.12f;
    const float rail_max_x = p_max.x - cut * 0.70f;
    dl->AddLine(ImVec2(rail_min_x, rail_y), ImVec2(rail_max_x, rail_y),
                ColorU32(T.edge, 0.52f * p_alpha * normal_alpha), stroke);
    const float scan_x = rail_min_x + (rail_max_x - rail_min_x) * travelling;
    dl->AddLine(ImVec2(ImMax(rail_min_x, scan_x - draw_h * 0.18f), rail_y),
                ImVec2(scan_x, rail_y),
                ColorU32(T.accent, 0.94f * p_alpha * normal_alpha), stroke * 1.35f);

    if (response < 1.0f) {
        const float wave_x = p_min.x + draw_w * response;
        dl->AddLine(ImVec2(wave_x, p_min.y + cut * 0.72f),
                    ImVec2(wave_x, p_max.y - cut * 0.72f),
                    ColorU32(T.membrane, response_glow * p_alpha), stroke * 1.6f);
    }
}

}  // namespace UI
