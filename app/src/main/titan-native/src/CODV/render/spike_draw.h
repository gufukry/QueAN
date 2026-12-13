#pragma once
#include "ImGui/imgui.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace codv::spike {

inline ImFont* IconFont = nullptr; // owned by the active ImGui atlas
inline constexpr const char* IconText = "\xef\xa4\x81"; // original U+F901

inline ImVec2 GlyphCenteredOrigin(ImFont* font, float size, ImVec2 center,
                                  ImWchar codepoint, const char* text,
                                  bool snap = false) {
    ImFontBaked* baked = font->GetFontBaked(size);
    if (const auto* glyph = baked->FindGlyphNoFallback(codepoint)) {
        const float scale = size / baked->Size;
        ImVec2 pos(center.x - (glyph->X0 + glyph->X1) * 0.5f * scale,
                   center.y - (glyph->Y0 + glyph->Y1) * 0.5f * scale);
        // Fuzz snaps only the center icon (RVA E3981C), not the warning '!'.
        if (snap) { pos.x = std::trunc(pos.x + .5f); pos.y = std::trunc(pos.y + .5f); }
        return pos;
    }
    const auto extent = font->CalcTextSizeA(size, FLT_MAX, 0.f, text);
    return ImVec2(center.x - extent.x * 0.5f, center.y - extent.y * 0.5f);
}

inline void DrawOutlinedCentered(ImDrawList* dl, ImFont* font, float size,
                                 ImVec2 top_center, ImU32 color, const char* text) {
    const auto extent = font->CalcTextSizeA(size, FLT_MAX, 0.f, text);
    const ImVec2 pos(top_center.x - extent.x * 0.5f, top_center.y);
    const ImU32 outline = color & IM_COL32_A_MASK;
    for (const ImVec2 off : {ImVec2(1,1), ImVec2(-1,-1), ImVec2(1,-1), ImVec2(-1,1)})
        dl->AddText(font, size, ImVec2(pos.x+off.x,pos.y+off.y), outline, text);
    dl->AddText(font, size, pos, color, text);
}

// Fuzz RVA E4BAB0: text (default mode), optional two-decimal timer, distance.
// Projection (root position plus 35/20 units) is performed by the caller.
inline void DrawWorldMarker(ImDrawList* dl, ImFont* font, ImVec2 anchor,
                            bool planted, bool timer_valid, bool show_timer,
                            float remaining, float distance_m, bool icon = false,
                            float configured_size = 30.f) {
    if (!dl || !font) return;
    const float main_size = std::clamp(std::isfinite(configured_size) ? configured_size : 30.f, 8.f, 60.f);
    const float detail_size = std::clamp(main_size * .75f, 8.f, 40.f);
    const float spacing = std::max(2.f, main_size * .12f);
    const bool timer = planted && timer_valid && show_timer;
    const bool distance = std::isfinite(distance_m) && distance_m >= 0.f;
    char countdown[32]{}, meters[32]{};
    std::snprintf(countdown, sizeof(countdown), "%.2fs", std::max(0.f,remaining));
    std::snprintf(meters, sizeof(meters), "%.0fm", distance_m);
    ImFont* marker_font = icon && IconFont ? IconFont : font;
    const char* marker_text = icon && IconFont ? IconText : "炸弹";
    const float main_height = marker_font->CalcTextSizeA(main_size,FLT_MAX,0.f,marker_text).y;
    const float timer_height = timer ? font->CalcTextSizeA(detail_size,FLT_MAX,0.f,countdown).y : 0.f;
    const float distance_height = distance ? font->CalcTextSizeA(detail_size,FLT_MAX,0.f,meters).y : 0.f;
    const float height = main_height + (timer ? spacing+timer_height : 0.f) +
                         (distance ? spacing+distance_height : 0.f);
    float y = anchor.y - height*0.5f;
    DrawOutlinedCentered(dl,marker_font,main_size,ImVec2(anchor.x,y),0xff6464ffu,marker_text);
    y += main_height;
    if (timer) {
        y += spacing;
        DrawOutlinedCentered(dl,font,detail_size,ImVec2(anchor.x,y),0xffffffffu,countdown);
        y += timer_height;
    }
    if (distance) DrawOutlinedCentered(dl,font,detail_size,ImVec2(anchor.x,y+spacing),0xffffffffu,meters);
}

struct PanelInput {
    bool active = false;
    bool defusing = false;
    float remaining = 0.f;
    float total = 45.f;
    float defuse_remaining = 0.f;
    uint8_t site = 0;
    float distance_m = -1.f;
};

// The panel owns no game state. Production injects the current WBC theme
// tokens so a palette change in the menu also changes this overlay.
struct PanelPalette {
    ImU32 shadow, card, border, soft, track, text, muted, accent, danger, warn;
};

inline void PanelText(ImDrawList* dl, ImFont* font, float size,
                      ImVec2 pos, ImU32 color, const char* value) {
    dl->AddText(font, size, ImVec2(std::floor(pos.x), std::floor(pos.y)), color, value);
}

// WBC card: one read-only presentation of the existing timer/defuse snapshot.
// Dimensions match spike_layout.h so the visual bounds and drag hitbox agree.
inline void DrawPanel(ImDrawList* dl, ImFont* font, const PanelInput& state,
                      ImVec2 pos, float scale, const PanelPalette& c) {
    if (!dl || !font || !state.active) return;
    scale = std::clamp(std::isfinite(scale) ? scale : .7f, .25f, 2.f);
    const float remaining = std::isfinite(state.remaining) ? std::max(0.f,state.remaining) : 0.f;
    const float defuse = std::isfinite(state.defuse_remaining) ? std::max(0.f,state.defuse_remaining) : 0.f;
    const bool too_late = remaining < defuse;
    const bool near = state.site != 0 && std::isfinite(state.distance_m) &&
                      state.distance_m >= 0.f && state.distance_m < 35.f;
    auto point = [&](float x,float y){return ImVec2(pos.x+x*scale,pos.y+y*scale);};
    dl->AddRectFilled(point(0,4),point(360,156),c.shadow,16.f*scale);
    dl->AddRectFilled(pos,point(360,156),c.card,16.f*scale);
    dl->AddRect(pos,point(360,156),c.border,16.f*scale);

    // Cellular mark mirrors the brand's membrane/nucleus motif without a
    // separate font atlas or a per-frame image allocation.
    const ImVec2 cell = point(31,30);
    dl->AddCircleFilled(cell,17.f*scale,c.soft,24);
    dl->AddCircle(cell,13.f*scale,c.accent,24,1.7f*scale);
    dl->AddCircleFilled(point(31,30),5.f*scale,c.accent,16);
    PanelText(dl,font,17.f*scale,point(56,13),c.text,"爆能器");
    PanelText(dl,font,12.f*scale,point(56,37),c.muted,"已安放 · 倒计时");

    const char* site = state.site==1 ? "A" : state.site==2 ? "B" : state.site==3 ? "C" : "?";
    dl->AddRectFilled(point(303,13),point(343,46),c.soft,10.f*scale);
    const float site_size = 20.f*scale;
    const float site_width = font->CalcTextSizeA(site_size,FLT_MAX,0.f,site).x;
    PanelText(dl,font,site_size,point(323.f-site_width/(2.f*scale),17),c.accent,site);
    dl->AddRectFilled(point(18,57),point(342,58),c.border,0.f);

    char timer[32]{}, defuse_text[64]{}, distance_text[48]{};
    std::snprintf(timer,sizeof(timer),"%.2f",remaining);
    std::snprintf(defuse_text,sizeof(defuse_text),state.defusing ? "拆除剩余 %.2f 秒" : "拆除需要 %.2f 秒",defuse);
    const float timer_size=43.f*scale;
    PanelText(dl,font,timer_size,point(18,66),too_late?c.danger:c.text,timer);
    const float timer_width=font->CalcTextSizeA(timer_size,FLT_MAX,0.f,timer).x;
    PanelText(dl,font,15.f*scale,ImVec2(pos.x+18.f*scale+timer_width+3.f*scale,pos.y+89.f*scale),c.muted,"秒");
    PanelText(dl,font,15.f*scale,point(213,68),too_late?c.danger:c.accent,
              too_late?"来不及拆除":state.defusing?"正在拆除":"可以拆除");
    PanelText(dl,font,13.f*scale,point(213,92),c.muted,defuse_text);
    if (std::isfinite(state.distance_m) && state.distance_m >= 0.f) {
        std::snprintf(distance_text,sizeof(distance_text),near?"近距离 %.0f 米":"距离 %.0f 米",state.distance_m);
        PanelText(dl,font,12.f*scale,point(213,113),near?c.warn:c.muted,distance_text);
    }

    const float total=std::isfinite(state.total) ? std::max(.01f,state.total) : 45.f;
    const float fraction=std::clamp(remaining/total,0.f,1.f);
    dl->AddRectFilled(point(18,137),point(342,143),c.track,3.f*scale);
    if (fraction > 0.f)
        dl->AddRectFilled(point(18,137),point(18.f+324.f*fraction,143),too_late?c.danger:c.accent,3.f*scale);
    const float threshold = std::clamp(defuse/total,0.f,1.f);
    const float mark_x = 18.f+324.f*threshold;
    dl->AddRectFilled(point(mark_x-1.f,134),point(mark_x+1.f,146),c.warn,1.f*scale);
}

} // namespace codv::spike
