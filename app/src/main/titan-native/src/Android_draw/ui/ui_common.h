#pragma once

#include "ImGui/imgui.h"
#include "ImGui/imgui_internal.h"

#include "state/cheat_state.h"

namespace UI {

inline constexpr const char* kTitanBrand   = "白细胞";
inline constexpr const char* kTitanVersion = "";

// Release-based activation lets a touch begin on a control and safely turn
// into a scroll gesture once the finger crosses the drag threshold.
inline constexpr ImGuiButtonFlags kTouchPressFlags =
    ImGuiButtonFlags_PressedOnClickRelease |
    ImGuiButtonFlags_NoFocus |
    ImGuiButtonFlags_NoNavFocus;

inline ImVec4 WithAlpha(const ImVec4& color, float alpha_mul) {
    return ImVec4(color.x, color.y, color.z, color.w * ImClamp(alpha_mul, 0.0f, 1.0f));
}

inline ImU32 ColorU32(const ImVec4& color, float alpha_mul = 1.0f) {
    return ImGui::ColorConvertFloat4ToU32(WithAlpha(color, alpha_mul));
}

// 参考菜单的填充/描边一律不透明(实色),透明度只在整窗淡入淡出时统一乘。
// 主题色自带的 w 分量(如 muted 0.94)在控件实体上会叠出雾感,这里强制打满。
inline ImVec4 Opaque(const ImVec4& color) {
    return ImVec4(color.x, color.y, color.z, 1.0f);
}

// 文字落点对齐到整像素。行内文字的 y 基本都是 (row_h - text_h)*0.5 算出来的,
// 十有八九带半个像素;ImGui 不会替你取整,半像素落点会让中文笔画糊成两层灰边
// (同一个字在相邻两行还会糊得不一样)。所有行内文字统一走这个再 AddText。
inline ImVec2 SnapText(const ImVec2& p) {
    // 自带 floor:IM_FLOOR/ImFloor 在 imgui_internal.h 里,这个头文件不该为了取整
    // 去拉内部头。
    auto fl = [](float v) {
        const float t = static_cast<float>(static_cast<int>(v));
        return (v < 0.0f && t != v) ? t - 1.0f : t;
    };
    return ImVec2(fl(p.x), fl(p.y));
}

ImVec2 GetUiDisplaySize();
ImVec2 CalcStaticTextSizeCached(ImFont* font, float font_size, const char* text);
float FrameDeltaTime(float max_dt = 0.10f);

inline float FitTextSize(ImFont* font,
                         const char* text,
                         float preferred_size,
                         float max_width,
                         float min_scale = 0.72f) {
    if (!font || !text || !text[0] || max_width <= 1.0f) return preferred_size;
    const float width = CalcStaticTextSizeCached(font, preferred_size, text).x;
    if (width <= max_width || width <= 1.0f) return preferred_size;
    return ImMax(preferred_size * min_scale, preferred_size * max_width / width);
}

struct Theme {
    // Mirror APK WbcWorkbenchTokens: RGB bytes keep the two palettes comparable.
    ImVec4 bg          = ImVec4(246/255.f, 248/255.f, 252/255.f, 1); // #F6F8FC
    ImVec4 surface     = ImVec4(250/255.f, 251/255.f, 253/255.f, 1);
    ImVec4 surface_alt = ImVec4(238/255.f, 243/255.f, 249/255.f, 1);
    ImVec4 card        = ImVec4(1, 1, 1, 1);
    ImVec4 track       = ImVec4(224/255.f, 231/255.f, 240/255.f, 1);
    ImVec4 edge        = ImVec4(224/255.f, 231/255.f, 240/255.f, 1);
    ImVec4 border      = ImVec4(204/255.f, 216/255.f, 230/255.f, 1);
    ImVec4 divider     = ImVec4(224/255.f, 231/255.f, 240/255.f, 1);
    ImVec4 text        = ImVec4( 38/255.f,  57/255.f,  79/255.f, 1);
    ImVec4 muted       = ImVec4( 96/255.f, 113/255.f, 134/255.f, 1);
    ImVec4 faint       = ImVec4(113/255.f, 129/255.f, 151/255.f, 1);
    ImVec4 accent      = ImVec4( 88/255.f, 120/255.f, 165/255.f, 1); // #5878A5
    ImVec4 accent_ink  = ImVec4(1, 1, 1, 1);
    ImVec4 accent_hov  = ImVec4(100/255.f, 134/255.f, 183/255.f, 1);
    ImVec4 accent_act  = ImVec4( 73/255.f, 106/255.f, 151/255.f, 1);
    ImVec4 accent_soft = ImVec4(233/255.f, 239/255.f, 248/255.f, 1);
    ImVec4 hover_soft  = ImVec4(240/255.f, 244/255.f, 250/255.f, 1);
    ImVec4 membrane    = ImVec4(120/255.f, 151/255.f, 196/255.f, 1);
    ImVec4 nucleus     = accent;
    ImVec4 blood       = ImVec4(170/255.f,  83/255.f,  96/255.f, 1);
    ImVec4 success     = ImVec4( 55/255.f, 119/255.f,  91/255.f, 1);
    ImVec4 warn        = ImVec4(147/255.f, 107/255.f,  50/255.f, 1);
    ImVec4 danger      = ImVec4(170/255.f,  83/255.f,  96/255.f, 1);
};
inline Theme T;

struct ThemeU32 {
    ImU32 text = 0;
    ImU32 muted = 0;
    ImU32 faint = 0;
    ImU32 surface_alt = 0;
    ImU32 accent = 0;
    ImU32 edge = 0;
    ImU32 border = 0;
    ImU32 border062 = 0;
    ImU32 border075 = 0;
    ImU32 accent095 = 0;
    ImU32 hover030 = 0;
    ImU32 hover032 = 0;
    ImU32 hover054 = 0;
};
inline ThemeU32 C;

void RefreshColorCache();

enum CellGlyph : int {
    CellGlyphVision = 0,
    CellGlyphLock,
    CellGlyphPulse,
    CellGlyphActivity,
    CellGlyphCore,
    CellGlyphSave,
    CellGlyphLibrary,
    CellGlyphPalette,
    CellGlyphPower,
    CellGlyphTheme
};

void DrawCellGlyph(ImDrawList* dl, const ImVec2& center, float size, CellGlyph glyph,
                   ImU32 color, float phase = 0.0f, float alpha = 1.0f);
void DrawCellularBackdrop(ImDrawList* dl, const ImVec2& min, const ImVec2& max,
                          float unit, float alpha = 1.0f);
void DrawMembranePanel(ImDrawList* dl, const ImVec2& min, const ImVec2& max,
                       float rounding, float alpha = 1.0f, bool header = true);

struct OverlayMetrics {
    float dpi_mult = 1.0f;
    float ui_scale = 1.1764706f;
    float unit = 1.0f;
    float menu_scale = 1.0f;
    ImVec2 window_size = ImVec2(1080.0f, 760.0f);
    ImVec2 collapsed_size = ImVec2(900.0f, 620.0f);
    // APK shape hierarchy, scaled by unit in CalcOverlayMetrics.
    float rounding = 20.0f;
    float r_panel = 20.0f;
    float panel_rounding = 20.0f;
    float r_ctl = 12.0f;
    float r_chip = 8.0f;
    float header_h = 78.0f;
    // 参考菜单结构:顶信息条 + 左侧二级栏 + 底部一级 Tab 条。
    float sidebar_w = 190.0f;
    float card_header_h = 34.0f;
    float gap = 16.0f;
    float footer_h = 82.0f;
    float row_h = 40.0f;
    float check_size = 30.0f;
    float color_swatch = 30.0f;
    float ref_frame_h = 40.0f;
    float row_pad_y = 8.0f;
    float track_h = 32.0f;
    float control_margin = 16.0f;
    float title_overhang = 14.0f;
    float panel_pad_x = 16.0f;
    float panel_pad_y = 12.0f;
    float row_text_scale = 1.28f;
};
inline OverlayMetrics g_overlay_metrics{};
inline float g_panel_control_width = 0.0f;

// 主题壳(31 色 + 13 style var);圆角/间距全部取自 g_overlay_metrics,随 DPI 线性缩放。
void PushTheme();
void PopTheme();
int PushOverlayColors(float alpha_mul);
void PopOverlayColors(int count);

inline void Spacer(float h)  { ImGui::Dummy(ImVec2(0.0f, h)); }

inline void SectionTitle(const char* title) {
    ImGui::PushStyleColor(ImGuiCol_Text, T.text);
    ImGui::TextUnformatted(title);
    ImGui::PopStyleColor();
}

inline void Caption(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, T.muted);
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
}

inline bool PrimaryButton(const char* label, ImVec2 size = ImVec2(0, 0)) {
    const float u = g_overlay_metrics.unit;
    if (size.y > 0.0f) size.y = ImMax(size.y, 44.0f * u);
    ImGui::PushStyleColor(ImGuiCol_Button,        T.accent);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, T.accent_hov);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  T.accent_act);
    ImGui::PushStyleColor(ImGuiCol_Text,          ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Border,        T.accent_act);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, g_overlay_metrics.r_ctl);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,  ImVec2(12.0f * u, 10.0f * u));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
    ImGui::PushItemFlag(ImGuiItemFlags_NoFocus, true);
    bool r = ImGui::Button(label, size);
    ImGui::PopItemFlag();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(5);
    return r;
}

inline bool SecondaryButton(const char* label, ImVec2 size = ImVec2(0, 0)) {
    const float u = g_overlay_metrics.unit;
    if (size.y > 0.0f) size.y = ImMax(size.y, 44.0f * u);
    ImGui::PushStyleColor(ImGuiCol_Button,        T.surface_alt);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, T.hover_soft);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  T.accent_soft);
    ImGui::PushStyleColor(ImGuiCol_Text,          T.text);
    ImGui::PushStyleColor(ImGuiCol_Border,        Opaque(T.edge));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, g_overlay_metrics.r_ctl);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,  ImVec2(12.0f * u, 10.0f * u));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
    ImGui::PushItemFlag(ImGuiItemFlags_NoFocus, true);
    bool r = ImGui::Button(label, size);
    ImGui::PopItemFlag();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(5);
    return r;
}

inline void Badge(const char* text, ImVec4 fg, ImVec4 bg) {
    const float u = g_overlay_metrics.unit;
    ImGui::PushStyleColor(ImGuiCol_Button,        bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  bg);
    ImGui::PushStyleColor(ImGuiCol_Text,          fg);
    ImGui::PushStyleColor(ImGuiCol_Border,        ImVec4(T.border.x, T.border.y, T.border.z, T.border.w * 0.75f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,  ImVec2(13.0f * u, 9.0f * u));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, g_overlay_metrics.r_chip);
    ImGui::SetWindowFontScale(1.08f);
    ImGui::Button(text);
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(5);
}

void ResetPanelControlWidth();
void EnsurePanelControlWidth();
float CalcPanelRowHeight(const char* label = nullptr);
// 紧凑单行滑条(标签 | 轨道 | 数值)与普通行等高,这里保留独立入口只是留出
// 将来再改行高的余地。
float CalcPanelSliderRowHeight(const char* label = nullptr);
float CalcPanelHeightUnits(float units);
// 卡片高度里的兜底余量,见 controls.cpp 里的说明。
float PanelHeightSlack();
float CalcPanelHeightDetailed(float row_units,
                              int section_titles = 0,
                              int separators = 0,
                              int large_buttons = 0,
                              int captions = 0,
                              int sliders = 0);
float ReferencePanelFrameHeight(float unit);
void CalcSplitPanelLayout(float body_w,
                          float body_h,
                          float* left_w,
                          float* right_w,
                          float* panel_h,
                          float* gap);

OverlayMetrics CalcOverlayMetrics(float screen_w, float screen_h, float requested_scale);

// Legacy names retained for callers; shapes now match APK RoundedCornerShape.
inline void DrawCutRectFilled(ImDrawList* dl,
                              const ImVec2& mn,
                              const ImVec2& mx,
                              ImU32 color,
                              float cut,
                              bool reverse = false) {
    if (!dl) return;
    (void)reverse;
    const float radius = ImClamp(cut, 0.0f,
        ImMax(0.0f, ImMin(mx.x - mn.x, mx.y - mn.y) * 0.5f));
    dl->AddRectFilled(mn, mx, color, radius);
}

inline void DrawCutRectOutline(ImDrawList* dl,
                               const ImVec2& mn,
                               const ImVec2& mx,
                               ImU32 color,
                               float cut,
                               float thickness = 1.0f,
                               bool reverse = false) {
    if (!dl) return;
    (void)reverse;
    const float radius = ImClamp(cut, 0.0f,
        ImMax(0.0f, ImMin(mx.x - mn.x, mx.y - mn.y) * 0.5f));
    dl->AddRect(mn, mx, color, radius, 0, thickness);
}

// APK 同款圆角控件：淡色表面、轻描边，交互态由调用方提供。
inline void DrawControlFrame(ImDrawList* dl,
                             const ImVec2& mn,
                             const ImVec2& mx,
                             const ImVec4& fill,
                             float rounding,
                             float alpha_mul = 1.0f,
                             const ImVec4* edge_override = nullptr,
                             float thickness = 1.0f) {
    if (!dl) return;
    DrawCutRectFilled(dl, mn, mx, ColorU32(Opaque(fill), alpha_mul), rounding);
    DrawCutRectOutline(dl, mn, mx,
                       ColorU32(Opaque(edge_override ? *edge_override : T.edge), alpha_mul),
                       rounding, thickness);
}

// (原 DrawGradientFill:强调色竖向渐变填充。勾选框/开关/主按钮/二选一按钮全部
//  改成平涂强调色后没有调用方了,已删除。要"按下变深"就换一档强调色,别再叠渐变。)

// 卡片配方移植自参考菜单的 MenuChild:实底卡体 + 顶部标题条(仅上圆角) +
// 标题条下 1px 强调分隔线 + 一圈实色描边(不再内浅外深两层叠雾)。
struct PanelLayout {
    ImU32 fill_col = 0;
    ImU32 edge_col = 0;      // 单圈实色描边
    ImU32 header_col = 0;    // 标题条底
    ImU32 accent_col = 0;    // 标题条下的强调分隔线
    float header_h = 0.0f;   // 0 = 无标题条(纯卡体)

    void setColors(float alpha_mul = 1.0f) {
        fill_col   = ColorU32(Opaque(T.card),        alpha_mul);
        edge_col   = ColorU32(Opaque(T.edge),        alpha_mul);
        header_col = ColorU32(Opaque(T.surface_alt), alpha_mul);
        // 标题分隔线是结构线,不是交互态:压到 0.55 档,和顶条/页脚的强调线同权重。
        // 满不透明时它会和卡内的滑条填充/勾选框抢注意力(强调色只该标"活的东西")。
        accent_col = ColorU32(T.accent,              alpha_mul * 0.55f);
        header_h   = g_overlay_metrics.card_header_h;
    }

    void drawPanel(ImDrawList* dl, const ImVec2& origin, float w, float h, float rounding) const {
        if (!dl) return;
        DrawMembranePanel(dl, origin, ImVec2(origin.x + w, origin.y + h),
                          rounding, 1.0f, header_h > 1.0f);
    }

};

struct PanelHeightBuilder {
    float row_units = 0.0f;
    int section_titles = 0;
    int separators = 0;
    int large_buttons = 0;
    int captions = 0;
    int sliders = 0;
    bool no_slack = false;

    PanelHeightBuilder& toggle(int count = 1)    { row_units += static_cast<float>(count); return *this; }
    // 滑条已是紧凑单行(与普通行等高),差额恒为 0;计数保留给 CalcPanelHeightDetailed。
    PanelHeightBuilder& slider(int count = 1)    { row_units += static_cast<float>(count); sliders += count; return *this; }
    PanelHeightBuilder& combo(int count = 1)     { row_units += static_cast<float>(count); return *this; }
    PanelHeightBuilder& color(int count = 1)     { row_units += static_cast<float>(count); return *this; }
    PanelHeightBuilder& section(int count = 1)   { section_titles += count; return *this; }
    PanelHeightBuilder& separator(int count = 1) { separators     += count; return *this; }
    PanelHeightBuilder& button(int count = 1)    { large_buttons  += count; return *this; }
    PanelHeightBuilder& caption(int count = 1)   { captions       += count; return *this; }
    PanelHeightBuilder& spacer(float row_equiv = 0.30f) { row_units += row_equiv; return *this; }
    PanelHeightBuilder& custom(float units)             { row_units += units;     return *this; }
    // 竖排卡片专用:去掉每张卡的兜底余量。同一列上下两张卡各留一份余量时,
    // 两份加起来足以把下面那张卡整个顶出内容区(自瞄页压枪卡消失的原因之一)。
    PanelHeightBuilder& tight()                         { no_slack = true;        return *this; }

    float build() const {
        const float h = CalcPanelHeightDetailed(row_units, section_titles, separators,
                                                large_buttons, captions, sliders);
        return no_slack ? h - PanelHeightSlack() : h;
    }
};

inline constexpr float kReferenceMainFontSize = 22.0f;
inline constexpr float kReferenceIconFontSize = 21.0f;

extern float g_subtab_page_offset;
extern float g_subtab_page_alpha;

extern ImVec2 g_di_bounds_min;
extern ImVec2 g_di_bounds_max;
extern float  g_di_draw_alpha;

bool IsDynamicIslandEnabled();
float DynamicIslandOffsetY();
void TickDynamicIsland(bool handle_hit);
float MenuMorphT(float anim);
void DrawDynamicIsland();

bool DrawStartupDriverGate(bool* main_thread_flag);

bool DrawStartupSplash(float screen_w, float screen_h);
bool IsStartupSplashActive();

void RequestTitanOverlayExit(bool* main_thread_flag);

bool BeginCompactCard(const char* id, const char* title, const char* icon, ImVec2 size);
void EndCompactCard();

float PanelRowFontSize(const OverlayMetrics& m, float scale_mul = 1.0f);
float PanelSharedControlWidth(const OverlayMetrics& m, float width_ratio = 0.45f);
float PanelTrackHeight(const OverlayMetrics& m, float row_h);

bool MiniToggle(const char* label, bool* value);
bool MiniSlider(const char* label, float* value, float vmin, float vmax, const char* fmt);
bool MiniSliderStep(const char* label, float* value, float vmin, float vmax, const char* fmt, float step);
bool MiniIntSlider(const char* label, int* value, int vmin, int vmax);
bool MiniCombo(const char* label, int* current, const char* const items[], int count);
bool MiniComboStacked(const char* label, int* current, const char* const items[], int count);
bool MiniColor(const char* label, float col[3]);

bool PanelCheckbox(const char* label, bool* value, bool block_click = false);
bool PanelSliderFloat(const char* label, float* value, float vmin, float vmax, const char* fmt, float step = 0.0f);
bool PanelActionRow(const char* id, const char* icon, const char* label, const char* value, bool danger = false, bool boxed_icon = true);
bool PanelToggleSwitch(const char* row_label, const char* left, const char* right, bool* value,
                       float label_scale = 1.0f, ImU32 label_color = 0, float control_scale = 1.0f);
bool PanelCombo(const char* label, int* current, const char* const items[], int count);
bool PanelColor(const char* label, float col[3]);
bool PanelColorPair(const char* label, float primary_col[3], float secondary_col[3] = nullptr,
                    float row_height = 0.0f);

bool DrawColorSwatch(const char* id,
                     float col[3],
                     float size,
                     bool* row_enabled = nullptr,
                     ImVec2 hit_size = ImVec2(0.0f, 0.0f));
bool DenseColorSquare(const char* id, float col[3], float size = 0.0f);
bool DrawDenseVisualGearPopup(const char* label,
                              bool* enabled,
                              float primary_col[3],
                              float secondary_col[3],
                              const ImVec2& popup_pos,
                              float unit);
bool DenseVisualRow(const char* label,
                    bool* enabled,
                    float primary_col[3] = nullptr,
                    float secondary_col[3] = nullptr);

bool WorldListRow(const char* label,
                  bool* enabled,
                  float primary_col[3] = nullptr,
                  float secondary_col[3] = nullptr);
bool WorldPlainToggleRow(const char* label, bool* value);
bool WorldCompactSlider(const char* label, float* value, float vmin, float vmax, const char* fmt);

void BeginCardGrid(float* half_w, float* full_w, float* row_h, float* gap);
void BeginPageContentTransition(int page_key, bool animate = true);
void EndPageContentTransition();

int AimBoneToIndex(EAimBone bone);
int AimTriggerToIndex(EAimTriggerMode value);
int BoxStyleToIndex(EBoxStyle style);

EAimBone        IndexToAimBone(int index);
EAimTriggerMode IndexToAimTrigger(int index);
EBoxStyle       IndexToBoxStyle(int index);

}  // namespace UI
