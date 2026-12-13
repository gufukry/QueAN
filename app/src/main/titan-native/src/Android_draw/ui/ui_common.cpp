#include "ui_common.h"
#include "draw.h"
#include "runtime/overlay_config_state.h"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace UI {

ImVec2 GetUiDisplaySize() {
    ImVec2 size = ImGui::GetIO().DisplaySize;
    if (size.x <= 1.0f || size.y <= 1.0f) {
        size = ImVec2((float)::native_window_screen_x, (float)::native_window_screen_y);
    }
    if (size.x <= 1.0f || size.y <= 1.0f) {
        size = ImVec2((float)::displayInfo.width, (float)::displayInfo.height);
    }
    size.x = ImMax(size.x, 1.0f);
    size.y = ImMax(size.y, 1.0f);
    return size;
}

ImVec2 CalcStaticTextSizeCached(ImFont* font, float font_size, const char* text) {
    if (!font || !text || !text[0]) return ImVec2(0.0f, 0.0f);
    constexpr size_t kTextCacheCapacity = 1024;
    constexpr size_t kTextCacheTextLen = 96;
    const size_t len = std::strlen(text);
    if (len >= kTextCacheTextLen) {
        return font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, text);
    }
    struct Entry {
        ImGuiID hash = 0;
        ImFont* font = nullptr;
        int font_bucket = 0;
        uint16_t len = 0;
        char text[kTextCacheTextLen] = {};
        ImVec2 size = ImVec2(0.0f, 0.0f);
    };
    static Entry s_cache[kTextCacheCapacity];
    const int font_bucket = static_cast<int>(font_size * 64.0f + 0.5f);
    const ImGuiID hash = ImHashStr(text, len) ^
        static_cast<ImGuiID>(font_bucket * 0x9E3779B9u) ^
        static_cast<ImGuiID>((reinterpret_cast<uintptr_t>(font) >> 4) & 0xFFFFFFFFu);
    Entry& e = s_cache[hash & (IM_ARRAYSIZE(s_cache) - 1)];
    if (e.hash == hash &&
        e.font == font &&
        e.font_bucket == font_bucket &&
        e.len == len &&
        std::memcmp(e.text, text, len + 1) == 0) {
        return e.size;
    }
    e.hash = hash;
    e.font = font;
    e.font_bucket = font_bucket;
    e.len = static_cast<uint16_t>(len);
    std::memcpy(e.text, text, len + 1);
    e.size = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, text);
    return e.size;
}

float FrameDeltaTime(float max_dt) {
    float dt = ImGui::GetIO().DeltaTime;
    if (!std::isfinite(dt) || dt < 0.0f) {
        dt = 0.0f;
    }
    return ImClamp(dt, 0.0f, max_dt);
}

void DrawCellGlyph(ImDrawList* dl, const ImVec2& c, float size, CellGlyph glyph,
                   ImU32 color, float phase, float alpha) {
    if (!dl || size <= 1.0f || alpha <= 0.001f) return;
    const float r = size * 0.5f;
    const float pulse = 1.0f + 0.045f * std::sin(phase * 2.1f);
    const float lw = ImMax(1.2f, size * 0.075f);
    const ImU32 col = (color & 0x00FFFFFFu) |
        (static_cast<ImU32>(((color >> IM_COL32_A_SHIFT) & 0xFFu) * ImClamp(alpha, 0.0f, 1.0f)) << IM_COL32_A_SHIFT);

    switch (glyph) {
        case CellGlyphVision:
            dl->AddBezierCubic(ImVec2(c.x-r, c.y), ImVec2(c.x-r*0.45f,c.y-r*0.72f),
                               ImVec2(c.x+r*0.45f,c.y-r*0.72f), ImVec2(c.x+r,c.y), col, lw);
            dl->AddBezierCubic(ImVec2(c.x-r, c.y), ImVec2(c.x-r*0.45f,c.y+r*0.72f),
                               ImVec2(c.x+r*0.45f,c.y+r*0.72f), ImVec2(c.x+r,c.y), col, lw);
            dl->AddCircleFilled(c, r*0.28f*pulse, col, 20);
            break;
        case CellGlyphLock:
            dl->AddCircle(c, r*0.62f, col, 24, lw);
            dl->AddLine(ImVec2(c.x-r,c.y), ImVec2(c.x-r*0.48f,c.y), col, lw);
            dl->AddLine(ImVec2(c.x+r*0.48f,c.y), ImVec2(c.x+r,c.y), col, lw);
            dl->AddLine(ImVec2(c.x,c.y-r), ImVec2(c.x,c.y-r*0.48f), col, lw);
            dl->AddLine(ImVec2(c.x,c.y+r*0.48f), ImVec2(c.x,c.y+r), col, lw);
            dl->AddCircleFilled(c, r*0.16f, col, 16);
            break;
        case CellGlyphPulse:
            {
                const ImVec2 pulse_points[6] = {
                    ImVec2(c.x-r,c.y), ImVec2(c.x-r*0.42f,c.y),
                    ImVec2(c.x-r*0.15f,c.y-r*0.58f), ImVec2(c.x+r*0.12f,c.y+r*0.52f),
                    ImVec2(c.x+r*0.40f,c.y), ImVec2(c.x+r,c.y)
                };
                dl->AddPolyline(pulse_points, 6, col, 0, lw);
            }
            break;
        case CellGlyphActivity:
            for (int i = 0; i < 6; ++i) {
                const float a = phase * 0.25f + 1.04719755f * i;
                const ImVec2 p(c.x + std::cos(a)*r*0.62f, c.y + std::sin(a)*r*0.62f);
                dl->AddCircleFilled(p, r*(i%2 ? 0.13f : 0.18f), col, 14);
            }
            dl->AddCircle(c, r*0.34f, col, 20, lw);
            break;
        case CellGlyphCore:
            dl->AddCircle(c, r*0.92f*pulse, col, 28, lw);
            dl->AddCircleFilled(ImVec2(c.x-r*0.22f,c.y-r*0.10f), r*0.30f, col, 18);
            dl->AddCircleFilled(ImVec2(c.x+r*0.23f,c.y-r*0.12f), r*0.27f, col, 18);
            dl->AddCircleFilled(ImVec2(c.x,c.y+r*0.25f), r*0.29f, col, 18);
            break;
        case CellGlyphSave:
            dl->AddCircle(c, r*0.82f, col, 24, lw);
            dl->AddCircleFilled(c, r*0.22f, col, 16);
            dl->AddLine(ImVec2(c.x,c.y-r*0.78f), ImVec2(c.x,c.y-r*0.30f), col, lw);
            break;
        case CellGlyphLibrary:
            dl->AddCircle(ImVec2(c.x-r*0.28f,c.y), r*0.52f, col, 20, lw);
            dl->AddCircle(ImVec2(c.x+r*0.28f,c.y), r*0.52f, col, 20, lw);
            dl->AddLine(ImVec2(c.x-r*0.62f,c.y+r*0.42f), ImVec2(c.x+r*0.62f,c.y+r*0.42f), col, lw);
            break;
        case CellGlyphPalette:
            dl->AddCircle(c, r*0.86f, col, 24, lw);
            dl->AddCircleFilled(ImVec2(c.x-r*0.32f,c.y-r*0.20f), r*0.13f, col, 12);
            dl->AddCircleFilled(ImVec2(c.x+r*0.24f,c.y-r*0.31f), r*0.13f, col, 12);
            dl->AddCircleFilled(ImVec2(c.x+r*0.35f,c.y+r*0.18f), r*0.13f, col, 12);
            break;
        case CellGlyphPower:
            dl->PathArcTo(c, r*0.82f, -2.35f, 2.35f, 24);
            dl->PathStroke(col, 0, lw);
            dl->AddLine(ImVec2(c.x,c.y-r), ImVec2(c.x,c.y-r*0.18f), col, lw);
            break;
        case CellGlyphTheme:
            dl->AddCircle(c, r*0.82f, col, 24, lw);
            dl->AddCircleFilled(ImVec2(c.x+r*0.25f,c.y-r*0.12f), r*0.63f, col, 20);
            break;
    }
}

void DrawCellularBackdrop(ImDrawList* dl, const ImVec2& min, const ImVec2& max,
                          float unit, float alpha) {
    if (!dl) return;
    (void)unit;
    const float w = max.x - min.x;
    const float h = max.y - min.y;
    const float mid_y = min.y + h * 0.52f;
    const ImVec4 top = T.bg;
    const ImVec4 mid = ImLerp(T.bg, T.accent_soft, 0.42f);
    const ImVec4 bot = ImLerp(T.bg, T.surface_alt, 0.55f);
    dl->AddRectFilledMultiColor(min, ImVec2(max.x, mid_y),
                                ColorU32(top, alpha), ColorU32(top, alpha),
                                ColorU32(mid, alpha), ColorU32(mid, alpha));
    dl->AddRectFilledMultiColor(ImVec2(min.x, mid_y), max,
                                ColorU32(mid, alpha), ColorU32(mid, alpha),
                                ColorU32(bot, alpha), ColorU32(bot, alpha));

    auto draw_cell = [&](float fx, float fy, float radius, float phase, float direction) {
        (void)direction;
        const ImVec2 c(min.x + w * fx, min.y + h * fy);
        ImVec2 membrane_points[20];
        for (int i = 0; i < 20; ++i) {
            const float a = 6.2831853f * static_cast<float>(i) / 20.0f;
            const float wobble = 1.0f + 0.040f * std::sin(a * 3.0f + phase)
                                      + 0.018f * std::cos(a * 5.0f - phase);
            membrane_points[i] = ImVec2(c.x + std::cos(a) * radius * wobble,
                                        c.y + std::sin(a) * radius * wobble);
        }
        dl->AddConvexPolyFilled(membrane_points, 20,
                                ColorU32(T.surface, alpha * 0.10f));
        dl->AddPolyline(membrane_points, 20,
                        ColorU32(T.membrane, alpha * 0.18f),
                        ImDrawFlags_Closed, ImMax(1.0f, radius * 0.014f));

        const float lobe = radius * 0.235f;
        const ImU32 nucleus_deep = ColorU32(T.accent_act, alpha * 0.07f);
        const ImU32 nucleus = ColorU32(T.nucleus, alpha * 0.09f);
        const ImVec2 lobes[3] = {
            ImVec2(c.x-radius*0.18f,c.y-radius*0.10f),
            ImVec2(c.x+radius*0.09f,c.y-radius*0.17f),
            ImVec2(c.x+radius*0.17f,c.y+radius*0.11f)
        };
        for (const ImVec2& p : lobes) {
            dl->AddCircleFilled(p, lobe, nucleus_deep, 28);
            dl->AddCircleFilled(ImVec2(p.x+lobe*0.06f,p.y-lobe*0.04f),
                                lobe*0.73f, nucleus, 28);
        }
        for (int i = 0; i < 5; ++i) {
            const float a = phase + static_cast<float>(i) * 2.31f;
            const float orbit = radius * (0.42f + static_cast<float>(i%2) * 0.10f);
            dl->AddCircleFilled(ImVec2(c.x+std::cos(a)*orbit,c.y+std::sin(a)*orbit),
                                radius*(0.018f+static_cast<float>(i%2)*0.006f),
                                ColorU32(T.blood, alpha * 0.06f), 12);
        }
    };

    const float base = ImMin(w, h);
    draw_cell(0.06f, 0.18f, base*0.18f, 0.20f,  1.0f);
    draw_cell(0.93f, 0.35f, base*0.14f, 1.95f, -1.0f);
    draw_cell(0.17f, 0.88f, base*0.13f, 3.40f, -1.0f);
    draw_cell(0.83f, 0.91f, base*0.18f, 4.75f,  1.0f);
}

void DrawMembranePanel(ImDrawList* dl, const ImVec2& min, const ImVec2& max,
                       float rounding, float alpha, bool header) {
    if (!dl) return;
    DrawCutRectFilled(dl, min, max, ColorU32(Opaque(T.card), alpha), rounding);
    DrawCutRectOutline(dl, min, max, ColorU32(T.edge, alpha), rounding,
                       ImMax(1.0f, 1.0f*g_overlay_metrics.unit));
    if (header) {
        const float y = min.y + g_overlay_metrics.card_header_h;
        dl->AddLine(ImVec2(min.x+16.0f*g_overlay_metrics.unit,y),
                    ImVec2(max.x-16.0f*g_overlay_metrics.unit,y),
                    ColorU32(T.divider,alpha),ImMax(1.0f,g_overlay_metrics.unit));
    }
}

void PushTheme() {
    const OverlayMetrics& m = g_overlay_metrics;
    const float u = m.unit > 0.05f ? m.unit : 1.0f;

    ImGui::PushStyleColor(ImGuiCol_WindowBg,             Opaque(T.bg));
    ImGui::PushStyleColor(ImGuiCol_ChildBg,              Opaque(T.surface));
    // 弹层直接盖在游戏画面上,半透明底 = 磨砂感。全局默认也改实底。
    ImGui::PushStyleColor(ImGuiCol_PopupBg,              Opaque(T.surface));
    // 边框走 edge(实色单圈,参考菜单 #292929);半透明 border 只留给外壳大轮廓。
    ImGui::PushStyleColor(ImGuiCol_Border,               Opaque(T.edge));
    ImGui::PushStyleColor(ImGuiCol_BorderShadow,         ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_Text,                 T.text);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled,         T.muted);
    ImGui::PushStyleColor(ImGuiCol_FrameBg,              Opaque(T.track));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,       Opaque(T.hover_soft));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive,        Opaque(T.accent_soft));
    ImGui::PushStyleColor(ImGuiCol_Button,               Opaque(T.surface_alt));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,        Opaque(T.hover_soft));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,         Opaque(T.accent_soft));
    // Header = 下拉列表里的选中行底。半透明会把游戏画面透进弹层,必须实底。
    ImGui::PushStyleColor(ImGuiCol_Header,               Opaque(T.accent_soft));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,        T.hover_soft);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive,         Opaque(T.accent_soft));
    ImGui::PushStyleColor(ImGuiCol_CheckMark,            T.accent);
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,           T.accent);
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive,     T.accent_act);
    ImGui::PushStyleColor(ImGuiCol_Separator,            T.divider);
    ImGui::PushStyleColor(ImGuiCol_SeparatorHovered,     T.border);
    ImGui::PushStyleColor(ImGuiCol_SeparatorActive,      T.accent);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg,          ImVec4(0, 0, 0, 0));
    // grab 用 muted 半透明,比 divider 发丝边更易辨认(溢出页用户才知道可滚动)。
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab,        WithAlpha(T.muted, 0.48f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, WithAlpha(T.muted, 0.72f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive,  WithAlpha(T.text, 0.70f));
    ImGui::PushStyleColor(ImGuiCol_Tab,                  ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_TabHovered,           T.hover_soft);
    ImGui::PushStyleColor(ImGuiCol_TabSelected,          T.surface);
    ImGui::PushStyleColor(ImGuiCol_TabDimmed,            ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_TabDimmedSelected,    T.surface);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,    m.rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding,     m.panel_rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,     m.r_ctl);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding,      m.r_ctl);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding,     m.r_ctl);
    ImGui::PushStyleVar(ImGuiStyleVar_TabRounding,       m.r_chip);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 4.0f * u);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize,     10.0f * u);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,  0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,   1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize,   1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,       ImVec2(12.0f * u, 12.0f * u));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,      ImVec2(17.0f * u, 13.0f * u));
}

void PopTheme() {
    ImGui::PopStyleVar(13);
    ImGui::PopStyleColor(31);
}

int PushOverlayColors(float alpha_mul) {
    const float u = g_overlay_metrics.unit > 0.05f ? g_overlay_metrics.unit : 1.0f;
    auto scaled = [&](ImVec4 c) {
        ImVec4 out = c;
        out.w *= alpha_mul;
        return out;
    };
    ImGui::PushStyleColor(ImGuiCol_TitleBg,              scaled(T.surface));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive,        scaled(T.surface));
    ImGui::PushStyleColor(ImGuiCol_TitleBgCollapsed,     scaled(T.bg));
    ImGui::PushStyleColor(ImGuiCol_MenuBarBg,            scaled(T.surface));
    ImGui::PushStyleColor(ImGuiCol_PlotLines,            scaled(T.accent));
    ImGui::PushStyleColor(ImGuiCol_PlotLinesHovered,     scaled(T.accent_hov));
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram,        scaled(T.accent));
    ImGui::PushStyleColor(ImGuiCol_PlotHistogramHovered, scaled(T.accent_hov));
    ImGui::PushStyleColor(ImGuiCol_DragDropTarget,       scaled(T.accent));
    ImGui::PushStyleColor(ImGuiCol_NavHighlight,         scaled(T.accent));
    ImGui::PushStyleColor(ImGuiCol_ResizeGrip,           scaled(T.divider));
    ImGui::PushStyleColor(ImGuiCol_ResizeGripHovered,    scaled(T.border));
    ImGui::PushStyleColor(ImGuiCol_ResizeGripActive,     scaled(T.muted));
    ImGui::PushStyleColor(ImGuiCol_TabSelectedOverline,  scaled(T.accent));
    ImGui::PushStyleColor(ImGuiCol_TextSelectedBg,       scaled(T.accent_soft));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 6.0f * u));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(6.0f * u, 6.0f * u));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
    return 15;
}

void PopOverlayColors(int count) {
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(count);
}

void RefreshColorCache() {
    C.text = ColorU32(T.text);
    C.muted = ColorU32(T.muted);
    C.faint = ColorU32(T.faint);
    C.surface_alt = ColorU32(T.surface_alt);
    C.accent = ColorU32(T.accent);
    C.edge = ColorU32(Opaque(T.edge));
    C.border = ColorU32(T.border);
    C.border062 = ColorU32(T.border, 0.62f);
    C.border075 = ColorU32(T.border, 0.75f);
    C.accent095 = ColorU32(T.accent, 0.95f);
    C.hover030 = ColorU32(T.hover_soft, 0.30f);
    C.hover032 = ColorU32(T.hover_soft, 0.32f);
    C.hover054 = ColorU32(T.hover_soft, 0.54f);
}

bool IsDynamicIslandEnabled() {
    return titan::codv::GetOverlayConfigSnapshotRef().misc.dynamic_island;
}

float DynamicIslandOffsetY() {
    return ImClamp(titan::codv::GetOverlayConfigSnapshotRef().misc.dynamic_island_offset_y,
                   -120.0f,
                   240.0f);
}

}  // namespace UI
