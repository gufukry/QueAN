// Titan Overlay · UI 控件库
//   Header 装饰 / CompactCard / 度量小工具 / Mini*·Panel*·World* 控件 /
//   网格·转场 / 枚举映射。

#include "ui_common.h"
#include "draw.h"

#include "kernel_driver.h"
#include "runtime/control_runtime.h"
#include "runtime_config.h"
#include "render/esp_assets.h"
#include "game/game_state.h"

#include "My_font/fontawesome-brands.h"
#include "My_font/fontawesome-regular.h"
#include "My_font/fontawesome-solid.h"
#include "My_font/gui_icon.h"

#include "AndroidImgui.h"
#include "my_imgui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace UI {

// 转场状态 g_subtab_page_offset/alpha 是 external linkage（ui_common.h 中 extern 暴露）。

static ImVec2 InflateRectMin(ImVec2 p, float slop_x, float slop_y) {
    return ImVec2(p.x - slop_x, p.y - slop_y);
}

static ImVec2 InflateRectMax(ImVec2 p, float slop_x, float slop_y) {
    return ImVec2(p.x + slop_x, p.y + slop_y);
}

static float TouchHitSlop(float unit, float visual_size) {
    return ImClamp(ImMax(unit * 8.0f, visual_size * 0.30f), 8.0f, 22.0f);
}

void ResetPanelControlWidth() {
    g_panel_control_width = 0.0f;
}

void EnsurePanelControlWidth() {
    if (g_panel_control_width <= 1.0f) {
        g_panel_control_width = ImGui::GetContentRegionAvail().x;
    }
}

// 卡内控件都用 InvisibleButton(w, CalcPanelRowHeight()) 自绘，真实
// row_step = CalcPanelRowHeight() + ItemSpacing.y；section/separator/button/caption 按真实像素结算。
// 卡片高度的兜底余量(防止个别行 label 折行 / spacer 算偏)。
// 竖排两张卡的列(自瞄页右列)每张都吃这份余量,累计起来就会把下面那张卡顶出
// 内容区,那种场合用 PanelHeightBuilder::tight() 去掉它。
float PanelHeightSlack() {
    return 28.0f * g_overlay_metrics.unit;
}

float CalcPanelHeightUnits(float units) {
    const OverlayMetrics& m = g_overlay_metrics;
    const float row_step = CalcPanelRowHeight(nullptr) + ImGui::GetStyle().ItemSpacing.y;
    return m.title_overhang + m.panel_pad_y * 2.0f + row_step * units + PanelHeightSlack();
}

float CalcPanelHeightDetailed(float row_units,
                              int section_titles,
                              int separators,
                              int large_buttons,
                              int captions,
                              int sliders) {
    float h = CalcPanelHeightUnits(row_units);
    // 滑条按普通行计过一次(row_units)。紧凑单行滑条与普通行等高,这里补的那一截
    // 已经是 0;保留计算是为了将来滑条行高再变时不用回头改各页的 builder。
    if (sliders > 0) {
        const float extra = ImMax(0.0f, CalcPanelSliderRowHeight(nullptr) - CalcPanelRowHeight(nullptr));
        h += (float)sliders * extra;
    }
    const float spacing_y = ImGui::GetStyle().ItemSpacing.y;
    // SectionTitle 是 ImGui::TextUnformatted，占 GetTextLineHeight + ItemSpacing.y。
    const float text_step = ImGui::GetTextLineHeight() + spacing_y;
    h += section_titles * text_step;
    // ImGui::Separator() = 1px 线 + 上下 ItemSpacing.y * 2 区间。
    h += separators * (spacing_y * 2.0f + 1.0f);
    // 卡内 large button 实际尺寸最常用 ImVec2(0, 38*unit) / (0, 44*unit)；按 44*unit 兜底。
    const float unit = g_overlay_metrics.unit > 0.05f ? g_overlay_metrics.unit : 1.0f;
    h += large_buttons * (44.0f * unit + spacing_y);
    // Caption 跟 SectionTitle 一样是 TextUnformatted。
    h += captions * text_step;
    return h;
}

float ReferencePanelFrameHeight(float unit) {
    return (kReferenceMainFontSize + 18.0f) * unit;
}

float CalcPanelRowHeight(const char* label) {
    const OverlayMetrics& m = g_overlay_metrics;
    ImFont* font = ImGui::GetFont();
    //   字号 = unit * (基准字号 * 1.45)，对 unit 线性。
    // 我方 GetFontSize() 已含 FontGlobalScale(=ui_scale=unit*1.1764706)，
    // 故只需 / 1.1764706 即得 unit*基准*1.45；旧代码多乘了一个 unit → 随 DPI 平方放大，
    // 是 DPI>1.0 时排版被撑大/拥挤的根因。这里去掉多余的 *unit。
    const float font_sz = ImGui::GetFontSize() * m.row_text_scale / 1.1764706f;
    float text_h = font_sz;
    if (label && label[0]) {
        text_h = CalcStaticTextSizeCached(font, font_sz, label).y;
    }
    return ImMax(text_h, m.check_size) + m.row_pad_y * 2.0f;
}

// 滑条 = 单行三段(标签 | 轨道 | 数值),行高与开关/下拉行完全一致。
// 旧版是"上标签 + 下满宽轨道"的两段式,每条比普通行高出 ~11u:一张 5~6 条滑条
// 的卡就多撑 60~70u,把同列下方的卡片顶出内容区 —— 自瞄页"压枪卡看不见"的根因。
float CalcPanelSliderRowHeight(const char* label) {
    return CalcPanelRowHeight(label);
}

OverlayMetrics CalcOverlayMetrics(float screen_w, float screen_h, float requested_scale) {
    OverlayMetrics m;
    // 白细胞工作台:窄细胞器轨道 + 横向膜片标签 + 紧凑状态带。
    const float requested_dpi = ImClamp(requested_scale, 0.80f, 1.60f);
    // 保持原先的悬浮工作台基准；界面缩放由设置页的 menuScale 控制。
    const ImVec2 expanded_base(1080.0f, 760.0f);
    const ImVec2 collapsed_base(900.0f, 620.0f);
    ImVec2 requested_size(expanded_base.x * requested_dpi, expanded_base.y * requested_dpi);
    float fit = 1.0f;
    if (screen_w > 1.0f && screen_h > 1.0f) {
        // 手机上真正卡住尺寸的是这道 fit,不是 DPI 上限:一旦 base*dpi 超过这里,
        // 再调大 DPI 会被 fit 原样除回去,滑条就"没反应"了。高度放宽到和宽度同档,
        // 让上限抬高在窄屏上也吃得到。
        const float max_w = screen_w * 0.94f;
        const float max_h = screen_h * 0.94f;
        const float fit_x = max_w / ImMax(1.0f, requested_size.x);
        // The honeycomb navigation is an independent top-left window, so it
        // does not participate in the main panel's fit or vertical centering.
        const float fit_y = max_h / ImMax(1.0f, requested_size.y);
        fit = ImMin(1.0f, ImMin(fit_x, fit_y));
    }
    m.menu_scale = requested_dpi;
    m.dpi_mult = requested_dpi * fit;
    m.ui_scale = m.dpi_mult * 1.1764706f;
    m.unit = m.ui_scale / 1.1764706f;
    ImVec2 window_size = ImVec2(expanded_base.x * m.dpi_mult, expanded_base.y * m.dpi_mult);
    m.window_size = window_size;
    m.collapsed_size = ImVec2(collapsed_base.x * m.dpi_mult, collapsed_base.y * m.dpi_mult);
    // Match APK PanelCut / ControlCut / ChipCut, retaining the overlay scale.
    m.rounding = 20.0f * m.unit;
    m.r_panel = 20.0f * m.unit;
    // 顶信息条只装一排 40u 工具按钮,80u 太空;匀 6u 给底部模块栏,壳体总高不变。
    m.header_h = 72.0f * m.unit;
    m.sidebar_w = 136.0f * m.unit;
    m.gap = 16.0f * m.unit;
    // 底栏一个 tile 要竖排「图标 + 中文页名」。64u 时 tile 只有 56u,
    // 而图标(≈26u)+间距(5u)+文字(≈21u)已占 52u,余量不够 → 图标顶出 tile、
    // 选中胶囊被 clamp 削掉 → 用户看到的"绘制/自瞄被遮挡"。抬到 74u 留足呼吸位。
    m.footer_h = 42.0f * m.unit;
    m.ref_frame_h = ReferencePanelFrameHeight(m.unit);
    m.row_pad_y = 8.0f * m.unit;
    // 控件视觉尺寸独立于整窗 DPI：DPI 被屏幕 fit 限制时，勾选框/色块仍有足够体积。
    m.check_size = 30.0f * m.unit;
    m.color_swatch = m.check_size;
    // 功能行字号。1.15 在手机上偏小,抬到 1.28 让开关/滑条这些主功能名更好读;
    // row_h 由它推导,行高会跟着变宽,不用另调。
    m.row_text_scale = 1.28f;
    {
        // kReferenceMainFontSize 是未缩放基准值，只乘 unit 即可；这里不能再除
        // 1.1764706，否则左栏 m.row_h 会比右侧 CalcPanelRowHeight 短一截。
        const float font_sz = kReferenceMainFontSize * m.unit * m.row_text_scale;
        m.row_h = ImMax(font_sz, m.check_size) + m.row_pad_y * 2.0f;
    }
    m.track_h = 32.0f * m.unit;
    m.control_margin = m.unit * 16.0f;
    m.panel_rounding = 20.0f * m.unit;
    m.r_ctl = 12.0f * m.unit;
    m.r_chip = 8.0f * m.unit;
    // 卡片标题条:参考里是 31px 条 + 12px 文字基线,按 22px 基准字换算 ≈ 38u。
    m.card_header_h = 40.0f * m.unit;
    // title_overhang 现在承担"标题条高度 + 内容起始留白",与 card_header_h 联动。
    m.title_overhang = m.card_header_h + 4.0f * m.unit;
    m.panel_pad_x = m.unit * 16.0f;
    m.panel_pad_y = m.unit * 12.0f;
    return m;
}

// 勾选框实际画出来的方盒边长(参考菜单是 13px 小方盒,这里按行高换算)。
// 命中区由调用方另行放大:整行 InvisibleButton(PanelCheckbox)或 TouchHitSlop
// 外扩(DenseVisualRow),盒子变小不会缩触控面积。右对齐排版的调用方(色块簇)
// 也用这个尺寸算位置,保证勾选框与色块同一条右边界。
static float SwitchBoxSize(const OverlayMetrics& m) {
    return m.check_size;
}

// 命中区由调用方另行放大:整行 InvisibleButton(PanelCheckbox)或 TouchHitSlop。
static void DrawUnifiedCheckBox(ImDrawList* dl,
                                ImGuiID item_id,
                                const ImVec2& box_min,
                                float box,
                                bool enabled,
                                float unit,
                                float alpha = 1.0f) {
    if (!dl) return;
    const float target = enabled ? 1.0f : 0.0f;
    float anim = ImGui::GetStateStorage()->GetFloat(item_id, target);
    const float anim_step = ImClamp(UI::FrameDeltaTime() * 14.0f, 0.0f, 1.0f);
    anim += (target - anim) * anim_step;
    if (ImFabs(target - anim) < 0.001f) anim = target;
    ImGui::GetStateStorage()->SetFloat(item_id, anim);
    const float t = ImClamp(anim, 0.0f, 1.0f);
    const float eased = t * t * (3.0f - 2.0f * t);

    const ImVec2 b_min = box_min;
    const ImVec2 b_max(b_min.x + box, b_min.y + box);
    const float cut = ImMax(4.0f * unit, box * 0.24f);
    const ImVec4 fill = ImLerp(UI::Opaque(UI::T.surface), UI::Opaque(UI::T.accent), eased);
    const ImVec4 edge = ImLerp(UI::Opaque(UI::T.edge), UI::Opaque(UI::T.accent), eased);
    DrawCutRectFilled(dl, b_min, b_max, ColorU32(Opaque(fill), alpha), cut);
    DrawCutRectOutline(dl, b_min, b_max, ColorU32(Opaque(edge), alpha), cut,
                       ImMax(1.0f, 1.2f * unit));
    if (eased > 0.01f) {
        const ImVec2 a(b_min.x + box * 0.27f, b_min.y + box * 0.53f);
        const ImVec2 b(b_min.x + box * 0.46f, b_min.y + box * 0.72f);
        const ImVec2 c(b_min.x + box * 0.78f, b_min.y + box * 0.31f);
        const float first_t = ImClamp(eased / 0.52f, 0.0f, 1.0f);
        const float second_t = ImClamp((eased - 0.42f) / 0.58f, 0.0f, 1.0f);
        const ImU32 check_col = ColorU32(ImVec4(1,1,1,1), alpha * eased);
        dl->AddLine(a, ImLerp(a, b, first_t), check_col, ImMax(1.8f, box * 0.09f));
        if (second_t > 0.0f) {
            dl->AddLine(b, ImLerp(b, c, second_t), check_col, ImMax(1.8f, box * 0.09f));
        }
    }
}

static void DrawAnimatedOptionValue(ImDrawList* dl,
                                    ImFont* font,
                                    ImGuiID state_id,
                                    const char* const items[],
                                    int count,
                                    int current,
                                    float preferred_font_size,
                                    const ImVec2& clip_min,
                                    const ImVec2& clip_max,
                                    float slide_distance) {
    if (!dl || !font || !items || count <= 0) return;
    current = ImClamp(current, 0, count - 1);

    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID shown_key = ImHashStr("option_shown", 0, state_id);
    const ImGuiID previous_key = ImHashStr("option_previous", 0, state_id);
    const ImGuiID progress_key = ImHashStr("option_progress", 0, state_id);
    int shown = storage->GetInt(shown_key, -1);
    if (shown < 0 || shown >= count) {
        shown = current;
        storage->SetInt(shown_key, shown);
        storage->SetInt(previous_key, shown);
        storage->SetFloat(progress_key, 1.0f);
    } else if (shown != current) {
        storage->SetInt(previous_key, shown);
        shown = current;
        storage->SetInt(shown_key, shown);
        storage->SetFloat(progress_key, 0.0f);
    }

    float progress = storage->GetFloat(progress_key, 1.0f);
    progress += (1.0f - progress) * ImClamp(UI::FrameDeltaTime() * 13.0f, 0.0f, 1.0f);
    if (progress > 0.995f) progress = 1.0f;
    storage->SetFloat(progress_key, progress);
    const float eased = progress * progress * (3.0f - 2.0f * progress);
    const int previous = ImClamp(storage->GetInt(previous_key, shown), 0, count - 1);
    const float center_y = (clip_min.y + clip_max.y) * 0.5f;
    const float max_width = ImMax(1.0f, clip_max.x - clip_min.x);

    auto draw_value = [&](int index, float opacity, float offset_x) {
        const char* value = items[index] ? items[index] : "";
        if (!value[0] || opacity <= 0.01f) return;
        const float font_size = FitTextSize(font, value, preferred_font_size, max_width);
        const ImVec2 text_size = CalcStaticTextSizeCached(font, font_size, value);
        const ImVec2 pos(clip_min.x + ImMax(0.0f, (max_width - text_size.x) * 0.5f) + offset_x,
                         center_y - text_size.y * 0.5f);
        dl->AddText(font, font_size, SnapText(pos), ColorU32(UI::T.text, opacity), value);
    };

    dl->PushClipRect(clip_min, clip_max, true);
    if (previous != shown && eased < 0.999f) {
        draw_value(previous, 1.0f - eased, -slide_distance * eased);
    }
    draw_value(shown, eased, slide_distance * (1.0f - eased));
    dl->PopClipRect();
}

void CalcSplitPanelLayout(float body_w,
                                 float body_h,
                                 float* left_w,
                                 float* right_w,
                                 float* panel_h,
                                 float* gap) {
    const OverlayMetrics& m = g_overlay_metrics;
    *gap = m.gap;
    *panel_h = ImMax(body_h - m.ui_scale * 4.0f, 180.0f * m.unit);
    *left_w = ImClamp((body_w - *gap) * 0.48f, 300.0f * m.unit, 540.0f * m.unit);
    if (*left_w > (body_w - *gap) * 0.50f) {
        *left_w = (body_w - *gap) * 0.50f;
    }
    *right_w = ImMax(280.0f * m.unit, body_w - *left_w - *gap);
}

float g_subtab_page_offset = 0.0f;
float g_subtab_page_alpha  = 1.0f;
// CompactCard 不用 BeginChild / ForegroundDrawList，避免 clip 裁切、标题跨卡压顶、
// AutoResizeY 首帧高度错误。控件在外层窗口直接 SetCursorScreenPos + BeginGroup 绘制。
struct CompactCardEntry {
    ImVec2 card_min;     // 卡片左上角（screen 坐标）
    ImVec2 inner_min;    // 内 padding 后的 cursor 起点
    ImVec2 card_size;    // size 参数（作为最小尺寸，content 超出会扩）
    ImDrawList* dl;      // 当前窗口 drawlist（装饰画这里）
    char title[96];
    char icon[16];
    bool ok;
    bool pushed_id;
    ImDrawListSplitter splitter;
};
static CompactCardEntry g_compact_card_stack[8];  // controls.cpp 内部 BeginCompactCard 栈
static int g_compact_card_top = 0;

bool BeginCompactCard(const char* id, const char* title, const char* icon, ImVec2 size) {
    if (g_compact_card_top >= IM_ARRAYSIZE(g_compact_card_stack)) {
        return false;
    }
    const OverlayMetrics& m = g_overlay_metrics;
    ResetPanelControlWidth();

    auto& s = g_compact_card_stack[g_compact_card_top++];
    ImGui::PushID(id ? id : (title ? title : "compact_card"));
    s.dl = ImGui::GetWindowDrawList();
    s.card_min = ImGui::GetCursorScreenPos();
    s.card_size = ImVec2(ImMax(80.0f, size.x), ImMax(60.0f, size.y));
    std::snprintf(s.title, sizeof(s.title), "%s", title ? title : "");
    std::snprintf(s.icon, sizeof(s.icon), "%s", icon ? icon : "");
    s.ok = true;
    s.pushed_id = true;
    s.inner_min = ImVec2(s.card_min.x + m.panel_pad_x,
                         s.card_min.y + m.panel_pad_y + m.title_overhang);

    // Keep the panel surface below its controls even when EndCompactCard has
    // to extend an underestimated card. Separate splitters allow nested cards.
    s.splitter.Split(s.dl, 2);
    s.splitter.SetCurrentChannel(s.dl, 0);

    // APK 同款白色圆角面板、浅蓝图标底与轻分隔线。
    PanelLayout panel;
    panel.setColors(ImClamp(ImGui::GetStyle().Alpha, 0.0f, 1.0f));
    if (!title || !title[0]) {
        panel.header_h = 0.0f;  // 无标题卡不画标题条
    }
    panel.drawPanel(s.dl, s.card_min, s.card_size.x, s.card_size.y, m.panel_rounding);
    if (title && title[0]) {
        ImFont* text_font = ImGui::GetFont();
        const float preferred_title_size = ImGui::GetFontSize() * 0.94f;
        const float glyph_box = ImMax(24.0f * m.unit, preferred_title_size * 1.42f);
        const ImVec2 glyph_min(s.card_min.x + 13.0f*m.unit,
                               s.card_min.y + (m.card_header_h-glyph_box)*0.5f);
        const ImVec2 glyph_max(glyph_min.x+glyph_box,glyph_min.y+glyph_box);
        const float title_x = glyph_max.x + 8.0f * m.unit;
        const float title_size = FitTextSize(text_font, title, preferred_title_size,
                                             s.card_min.x + s.card_size.x - 12.0f * m.unit - title_x);
        const float title_y = s.card_min.y + (m.card_header_h - title_size) * 0.5f;
        DrawCutRectFilled(s.dl,glyph_min,glyph_max,ColorU32(T.accent_soft),m.r_chip);
        if (s.icon[0]) {
            const float icon_size=title_size*0.82f;
            const ImVec2 icon_ts=CalcStaticTextSizeCached(text_font,icon_size,s.icon);
            s.dl->AddText(text_font,icon_size,
                          SnapText(ImVec2((glyph_min.x+glyph_max.x-icon_ts.x)*0.5f,
                                          (glyph_min.y+glyph_max.y-icon_ts.y)*0.5f)),
                          ColorU32(T.accent,0.96f),s.icon);
        } else {
            s.dl->AddCircleFilled(ImVec2((glyph_min.x+glyph_max.x)*0.5f,
                                         (glyph_min.y+glyph_max.y)*0.5f),
                                  3.0f*m.unit,ColorU32(T.accent,0.92f),14);
        }
        s.dl->AddText(text_font, title_size, SnapText(ImVec2(title_x, title_y)),
                      ColorU32(T.text, 0.94f), title);
    }

    s.splitter.SetCurrentChannel(s.dl, 1);

    // 2) cursor → 内 padding 起点；BeginGroup 会把 Indent.x 锁定到这个 x，
    //    使得后续 InvisibleButton 换行回 inner_min.x（不会跑到外层窗口左边）。
    ImGui::SetCursorScreenPos(s.inner_min);
    ImGui::BeginGroup();

    // 3) 卡内行宽 = 卡宽 - 两侧 padding；PanelCheckbox / MiniSlider / MiniCombo 都用它。
    g_panel_control_width = ImMax(1.0f, s.card_size.x - m.panel_pad_x * 2.0f);

    return true;
}

void EndCompactCard() {
    if (g_compact_card_top <= 0) return;
    auto& s = g_compact_card_stack[--g_compact_card_top];
    if (!s.ok) {
        s.splitter.Merge(s.dl);
        if (s.pushed_id) ImGui::PopID();
        g_panel_control_width = 0.0f;
        return;
    }

    const OverlayMetrics& m = g_overlay_metrics;
    ImGui::EndGroup();  // group 的 ItemRectMax.y = 卡内最后一个控件的底

    const float content_bottom = ImGui::GetItemRectMax().y;
    const float content_h = ImMax(0.0f, content_bottom - s.inner_min.y);
    const float effective_h = ImMax(s.card_size.y,
                                    content_h + m.panel_pad_y * 2.0f + m.title_overhang);

    // 内容超出 size.y 时再补画一段背景 + 重绘整圈边框/投影，保证矩形包住所有控件。
    if (effective_h > s.card_size.y + 0.5f) {
        s.splitter.SetCurrentChannel(s.dl, 0);
        const float sa = ImClamp(ImGui::GetStyle().Alpha, 0.0f, 1.0f);
        const ImU32 fill_col = ColorU32(UI::Opaque(UI::T.card), sa);
        const ImU32 edge_col = ColorU32(UI::Opaque(UI::T.edge), sa);
        const ImVec2 card_max(s.card_min.x + s.card_size.x, s.card_min.y + effective_h);
        const ImVec2 extra_min(s.card_min.x,
                               s.card_min.y + s.card_size.y - m.panel_rounding);
        s.dl->AddRectFilled(extra_min,card_max,fill_col,m.panel_rounding,
                            ImDrawFlags_RoundCornersBottom);
        DrawCutRectOutline(s.dl,s.card_min,card_max,edge_col,m.panel_rounding,1.0f);
    }

    // Channel 0 contains the panel and any late extension; channel 1 contains
    // controls, so the latter can never be painted over by the fallback fill.
    s.splitter.Merge(s.dl);

    // Dummy 占整卡矩形，让外层 SameLine / NewLine 正确换行（cursor 跳到卡底之下）。
    ImGui::SetCursorScreenPos(s.card_min);
    ImGui::Dummy(ImVec2(s.card_size.x, effective_h));

    if (s.pushed_id) ImGui::PopID();
    g_panel_control_width = 0.0f;
}

bool MiniToggle(const char* label, bool* value) {
    return PanelCheckbox(label, value);
}

float PanelRowFontSize(const OverlayMetrics& m, float scale_mul) {
    // 对 unit 线性。GetFontSize 已含 FontGlobalScale，去掉多余的 *unit。
    return ImGui::GetFontSize() * (m.row_text_scale * scale_mul) / 1.1764706f;
}

float PanelSharedControlWidth(const OverlayMetrics& m, float width_ratio) {
    EnsurePanelControlWidth();
    return ImMax(g_panel_control_width * width_ratio, 80.0f * m.unit);
}

float PanelTrackHeight(const OverlayMetrics& m, float row_h) {
    return ImMax(m.track_h, row_h * 0.62f);
}

bool MiniSliderStep(const char* label, float* value, float vmin, float vmax, const char* fmt, float step) {
    char id[80]; snprintf(id, sizeof(id), "##msd_%s", label);
    EnsurePanelControlWidth();
    const OverlayMetrics& m = g_overlay_metrics;
    const float unit = m.unit;
    // 紧凑单行:标签 | 轨道 | 数值 同处一行,行高与开关/下拉行一致(见
    // CalcPanelSliderRowHeight 注释:两段式是自瞄页压枪卡被顶出内容区的根因)。
    const float row_h = CalcPanelSliderRowHeight(label);
    const float row_w = g_panel_control_width;
    ImGui::InvisibleButton(id, ImVec2(row_w, row_h), ImGuiButtonFlags_NoFocus | ImGuiButtonFlags_NoNavFocus);
    bool changed = false;

    ImVec2 mn = ImGui::GetItemRectMin();
    ImVec2 mx = ImGui::GetItemRectMax();
    ImFont* font = ImGui::GetFont();
    const float preferred_font_sz = PanelRowFontSize(m);
    const float track_w_est = PanelSharedControlWidth(m);
    const float label_max_w = ImMax(1.0f, g_panel_control_width - m.control_margin * 2.0f -
                                           track_w_est - 8.0f * unit);
    const float font_sz = FitTextSize(font, label, preferred_font_sz, label_max_w);
    const ImVec2 label_sz = CalcStaticTextSizeCached(font, font_sz, label);
    char value_buf[48];
    std::snprintf(value_buf, sizeof(value_buf), fmt ? fmt : "%.2f", *value);
    const float value_font_sz = font_sz * 0.88f;
    // 和下拉框、二段按钮共用完全相同的右侧控制列，不再为数值另切一列。
    // 数值直接放在填充槽内，所有行的左右边界因此保持一致。
    const float gap_label = 8.0f * unit;
    const float track_w = PanelSharedControlWidth(m);
    const float visual_track_h = PanelTrackHeight(m, row_h);
    const float track_cy = mn.y + row_h * 0.5f;
    const ImVec2 track_min(mx.x - m.control_margin - track_w,
                           track_cy - visual_track_h * 0.5f);
    const ImVec2 track_max(mx.x - m.control_margin,
                           track_cy + visual_track_h * 0.5f);
    const float slot_inset = ImMax(1.0f, 1.0f * unit);
    const ImVec2 slot_min(track_min.x + slot_inset, track_min.y + slot_inset);
    const ImVec2 slot_max(track_max.x - slot_inset, track_max.y - slot_inset);
    const float usable_track_w = ImMax(1.0f, slot_max.x - slot_min.x);
    // 整行保持大命中区，落在控制槽上时使用绝对位置拖动。
    const bool pointer_on_track = ImGui::IsMouseHoveringRect(
        ImVec2(track_min.x, mn.y + 2.0f * unit),
        ImVec2(track_max.x, mx.y - 2.0f * unit),
        true);
    const ImGuiID item_id = ImGui::GetItemID();

    struct MiniSliderDragState {
        ImGuiID id = 0;
        float start_value = 0.0f;
        float start_mouse_x = 0.0f;
        bool absolute_mode = false;
    };
    static MiniSliderDragState s_drag;

    if (ImGui::IsItemActivated()) {
        s_drag.id = item_id;
        s_drag.start_value = *value;
        s_drag.start_mouse_x = ImGui::GetIO().MousePos.x;
        s_drag.absolute_mode = pointer_on_track;
    }
    if (ImGui::IsItemDeactivated() && s_drag.id == item_id) {
        s_drag = MiniSliderDragState{};
    }

    if (ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        float next = *value;
        if (s_drag.id != item_id) {
            s_drag.id = item_id;
            s_drag.start_value = *value;
            s_drag.start_mouse_x = ImGui::GetIO().MousePos.x;
            s_drag.absolute_mode = pointer_on_track;
        }

        const float dx = ImGui::GetIO().MousePos.x - s_drag.start_mouse_x;
        if (s_drag.absolute_mode) {
            // 输入映射严格对应边框内侧的填充区，按住两端不会跳值。
            const float t = ImClamp((ImGui::GetIO().MousePos.x - slot_min.x) /
                                    usable_track_w, 0.0f, 1.0f);
            next = vmin + (vmax - vmin) * t;
        } else if (std::fabs(dx) > 4.0f * unit) {
            // 按在标签/数值上:整行都能拖,但走相对位移的细调 —— 既满足
            // "不用精准按轨道",点一下标签(位移≈0)又不会跳值。
            next = s_drag.start_value + (vmax - vmin) *
                   (dx / ImMax(1.0f, usable_track_w * 1.45f));
        }

        if (step > 0.0001f) {
            next = std::floor((next / step) + 0.5f) * step;
        } else if (fmt && fmt[0]) {
            // 与 ImGui 原生 SliderFloat 一致:按显示精度取整,避免界面显示 1.5、
            // 实际配置却在 1.47/1.53 间抖动。
            next = ImGui::RoundScalarWithFormatT<float>(fmt, ImGuiDataType_Float, next);
        }
        next = ImClamp(next, vmin, vmax);
        if (std::fabs(next - *value) > 0.0001f) {
            *value = next;
            changed = true;
            ImGui::MarkItemEdited(item_id);
            std::snprintf(value_buf, sizeof(value_buf), fmt ? fmt : "%.2f", *value);
        }
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const bool active = ImGui::IsItemActive() && s_drag.id == item_id;
    // 三段全部按行高垂直居中,和开关/下拉行的基线对齐。
    const float label_y = mn.y + (row_h - label_sz.y) * 0.5f;
    const ImVec2 value_sz_now = CalcStaticTextSizeCached(font, value_font_sz, value_buf);
    const float value_x = track_min.x + (track_w - value_sz_now.x) * 0.5f;
    const float value_y = mn.y + (row_h - value_sz_now.y) * 0.5f;
    const float label_clip_x = ImMax(mn.x + m.control_margin, track_min.x - gap_label * 0.5f);
    dl->PushClipRect(ImVec2(mn.x, mn.y), ImVec2(label_clip_x, mx.y), true);
    dl->AddText(font, font_sz,
                SnapText(ImVec2(mn.x + m.control_margin, label_y)),
                ColorU32(UI::T.text, 0.94f), label);
    dl->PopClipRect();
    const float fill_t = ImClamp((*value - vmin) / ImMax(0.0001f, vmax - vmin), 0.0f, 1.0f);
    // 一块与按钮同高的内嵌填充槽，不再叠加凸出的方形/圆形抓手。
    const float track_r = ImMax(4.0f * unit, visual_track_h * 0.22f);
    UI::DrawControlFrame(dl, track_min, track_max, UI::T.track, track_r);
    const float fill_x = slot_min.x + usable_track_w * fill_t;
    if (fill_t > 0.001f) {
        const ImVec2 fill_max(ImClamp(fill_x, slot_min.x, slot_max.x), slot_max.y);
        dl->AddRectFilled(slot_min, fill_max,
                          ColorU32(active ? UI::T.accent_hov : UI::T.accent, 1.0f),
                          ImMax(2.0f, track_r - slot_inset));
    }
    // The numeric value is the slider marker; a separate thumb would cover it.

    // 同一段数值按填充边界裁两遍，保证文字在强调色和底槽上都清晰。
    const ImVec2 value_pos = SnapText(ImVec2(value_x, value_y));
    if (fill_x > track_min.x) {
        dl->PushClipRect(track_min, ImVec2(fill_x, track_max.y), true);
        dl->AddText(font, value_font_sz, value_pos, ColorU32(ImVec4(1,1,1,1), 0.98f), value_buf);
        dl->PopClipRect();
    }
    if (fill_x < track_max.x) {
        dl->PushClipRect(ImVec2(fill_x, track_min.y), track_max, true);
        dl->AddText(font, value_font_sz, value_pos,
                    ColorU32(UI::T.text, 0.96f), value_buf);
        dl->PopClipRect();
    }
    return changed;
}

bool MiniSlider(const char* label, float* value, float vmin, float vmax, const char* fmt) {
    return MiniSliderStep(label, value, vmin, vmax, fmt, 0.0f);
}

bool PanelSliderFloat(const char* label, float* value, float vmin, float vmax, const char* fmt, float step) {
    return MiniSliderStep(label, value, vmin, vmax, fmt, step);
}

bool PanelActionRow(const char* id, const char* icon, const char* label, const char* value, bool danger, bool boxed_icon) {
    EnsurePanelControlWidth();
    const OverlayMetrics& m = g_overlay_metrics;
    const float unit = m.unit;
    const float row_w = g_panel_control_width;
    const float row_h = CalcPanelRowHeight(label);
    ImGui::PushID(id ? id : label);
    const bool pressed = ImGui::InvisibleButton("##action", ImVec2(row_w, row_h), kTouchPressFlags);
    const bool held = ImGui::IsItemHovered() && ImGui::IsMouseDown(ImGuiMouseButton_Left);
    const ImVec2 mn = ImGui::GetItemRectMin();
    const ImVec2 mx = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImFont* text_font = ImGui::GetFont();
    const float font_sz = PanelRowFontSize(m);
    const float icon_sz = font_sz * 0.92f;
    const float radius = m.r_ctl;
    const float inner_pad = unit * 6.0f;

    const ImVec4 accent = danger ? UI::T.danger : UI::T.accent;
    const ImVec2 box_min(mn.x + unit * 3.0f, mn.y + unit * 2.0f);
    const ImVec2 box_max(mx.x - unit * 3.0f, mx.y - unit * 2.0f);
    const ImVec4 action_edge = danger ? UI::T.danger : UI::T.edge;
    UI::DrawControlFrame(dl, box_min, box_max,
                         held ? UI::T.hover_soft : UI::T.surface_alt,
                         radius, 1.0f, &action_edge);

    const float chip = ImMax(m.check_size, row_h * 0.50f);
    const ImVec2 chip_min(mn.x + m.control_margin, mn.y + (row_h - chip) * 0.5f);
    const ImVec2 chip_max(chip_min.x + chip, chip_min.y + chip);
    if (boxed_icon) {
        DrawControlFrame(dl, chip_min, chip_max,
                         danger ? UI::T.accent_soft : UI::T.surface_alt,
                         5.0f * unit, 0.96f, &accent);
    }
    const ImVec2 icon_center(chip_min.x+chip*0.5f, chip_min.y+chip*0.5f);
    const ImVec2 icon_ts = CalcStaticTextSizeCached(text_font, icon_sz, icon ? icon : "");
    dl->AddText(text_font, icon_sz,
                SnapText(ImVec2(icon_center.x-icon_ts.x*0.5f,
                                icon_center.y-icon_ts.y*0.5f)),
                ColorU32(boxed_icon ? accent : UI::T.text,
                         boxed_icon ? 0.96f : 0.85f),
                icon ? icon : "");

    const float label_x = chip_max.x + inner_pad;
    const ImVec2 label_ts = CalcStaticTextSizeCached(text_font, font_sz, label ? label : "");

    const char* right_text = value && value[0] ? value : "...";
    const bool right_is_icon = !(value && value[0]);
    ImFont* right_font = text_font;
    const float right_font_sz = right_is_icon ? icon_sz * 0.86f : font_sz * 0.88f;
    const ImVec2 right_ts = CalcStaticTextSizeCached(right_font, right_font_sz, right_text);
    const float right_x = mx.x - m.control_margin - right_ts.x;
    {
        const float label_clip_x = ImMax(label_x, right_x - 8.0f * unit);
        dl->PushClipRect(ImVec2(label_x, mn.y), ImVec2(label_clip_x, mx.y), true);
        dl->AddText(text_font, font_sz,
                    SnapText(ImVec2(label_x, mn.y + (row_h - label_ts.y) * 0.5f)),
                    ColorU32(danger ? UI::T.danger : UI::T.text, 0.96f),
                    label ? label : "");
        dl->PopClipRect();
    }
    dl->AddText(right_font, right_font_sz,
                SnapText(ImVec2(right_x, mn.y + (row_h - right_ts.y) * 0.5f)),
                ColorU32(danger ? UI::T.danger : UI::T.faint, danger ? 0.86f : 0.78f),
                right_text);
    ImGui::PopID();
    return pressed;
}

bool PanelCheckbox(const char* label, bool* value, bool block_click) {
    if (!label || !value) return false;
    EnsurePanelControlWidth();
    const OverlayMetrics& m = g_overlay_metrics;
    const float unit = m.unit;
    ImFont* font = ImGui::GetFont();
    const float preferred_font_sz = PanelRowFontSize(m);
    const float box = m.check_size;
    const ImVec2 preferred_label_sz = CalcStaticTextSizeCached(font, preferred_font_sz, label);
    const float row_h = ImMax(preferred_label_sz.y, box) + m.row_pad_y * 2.0f;

    ImGui::PushID(label);
    const bool pressed = ImGui::InvisibleButton("##pc", ImVec2(g_panel_control_width, row_h), kTouchPressFlags);
    const ImGuiID item_id = ImGui::GetItemID();
    bool changed = false;
    if (pressed && !block_click) {
        *value = !*value;
        changed = true;
    }

    ImVec2 mn = ImGui::GetItemRectMin();
    ImVec2 mx = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const bool hovered = ImGui::IsItemHovered() && ImGui::IsMouseDown(ImGuiMouseButton_Left);
    if (hovered) {
        dl->AddRectFilled(ImVec2(mn.x + unit * 4.0f, mn.y + unit * 2.0f),
                          ImVec2(mx.x - unit * 4.0f, mx.y - unit * 2.0f),
                          UI::C.hover030, m.r_ctl);
    }

    // 盒子右对齐到行内边距;命中区是整行 InvisibleButton,触控面积不受盒子变小影响。
    const float box_sz = SwitchBoxSize(m);
    const ImVec2 bmin(mx.x - m.control_margin - box_sz, mn.y + (row_h - box_sz) * 0.5f);
    const float font_sz = FitTextSize(font, label, preferred_font_sz,
                                      bmin.x - 8.0f * unit - (mn.x + m.control_margin));
    const ImVec2 label_sz = CalcStaticTextSizeCached(font, font_sz, label);
    // 标签裁到勾选框左侧,长中文名不再压住控件。
    {
        const float label_clip_x = ImMax(mn.x + m.control_margin, bmin.x - 8.0f * unit);
        dl->PushClipRect(mn, ImVec2(label_clip_x, mx.y), true);
        dl->AddText(font, font_sz,
                    SnapText(ImVec2(mn.x + m.control_margin, mn.y + (row_h - label_sz.y) * 0.5f)),
                    UI::C.text, label);
        dl->PopClipRect();
    }
    DrawUnifiedCheckBox(dl, item_id, bmin, box_sz, *value, unit);

    ImGui::PopID();
    return changed;
}

bool PanelToggleSwitch(const char* row_label, const char* left, const char* right, bool* value,
                       float label_scale, ImU32 label_color, float control_scale) {
    EnsurePanelControlWidth();
    const OverlayMetrics& m = g_overlay_metrics;
    const float unit = m.unit;
    const float row_w = g_panel_control_width;
    ImFont* font = ImGui::GetFont();
    const float font_sz = PanelRowFontSize(m, 1.35f / m.row_text_scale);
    // 行标题可按 label_scale 放大(默认 1.0)。左右两态文字用 font_sz*0.92，再按 control_scale 整体放大。
    const float ctl = ImMax(control_scale, 0.1f);
    const float track_w = PanelSharedControlWidth(m) * ctl;
    const float label_max_w = ImMax(1.0f, row_w - m.control_margin * 2.0f -
                                           track_w - 8.0f * unit);
    const float label_font_sz = FitTextSize(font, row_label, font_sz * label_scale,
                                            label_max_w);
    const float half_track_w = track_w * 0.5f;
    const float preferred_side_font_sz = font_sz * 0.92f * ctl;
    const float side_font_sz = ImMin(
        FitTextSize(font, left, preferred_side_font_sz, half_track_w - 8.0f * unit),
        FitTextSize(font, right, preferred_side_font_sz, half_track_w - 8.0f * unit));

    float title_h = 0.0f;
    if (row_label && row_label[0]) {
        title_h = CalcStaticTextSizeCached(font, label_font_sz, row_label).y;
    }
    const ImVec2 left_sz = CalcStaticTextSizeCached(font, side_font_sz, left ? left : "");
    const ImVec2 right_sz = CalcStaticTextSizeCached(font, side_font_sz, right ? right : "");
    float row_h = ImMax(CalcPanelRowHeight(row_label), ImMax(title_h, ImMax(left_sz.y, right_sz.y)) + m.row_pad_y * 2.0f);
    // control_scale>1 时把整行也抬高一档，确保放大的轨道不会竖向溢出/裁切。
    if (ctl > 1.0f) row_h *= ctl;

    char id[96];
    std::snprintf(id, sizeof(id), "##pts_%s", row_label ? row_label : "row");
    ImGui::PushID(id);
    const bool clicked = ImGui::InvisibleButton("##sw", ImVec2(row_w, row_h), kTouchPressFlags);
    const ImGuiID item_id = ImGui::GetItemID();
    ImVec2 mn = ImGui::GetItemRectMin();
    ImVec2 mx = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float track_h = PanelTrackHeight(m, row_h);
    const ImVec2 track_min(mx.x - m.control_margin - track_w, mn.y + (row_h - track_h) * 0.5f);
    const ImVec2 track_max(track_min.x + track_w, track_min.y + track_h);
    bool changed = false;
    if (clicked) {
        // 旧逻辑：点 track 时按 mouse.x 半段决定 next = (x >= 0.5)。
        // 用户点中"当前侧"时 next == *value → 视觉无变化 → "点了没反应"。
        // 改成统一 toggle：不管点 track 还是 label/row 任何位置，都翻转。
        *value = !*value;
        changed = true;
    }

    const float target = *value ? 1.0f : 0.0f;
    float anim = ImGui::GetStateStorage()->GetFloat(item_id, target);
    anim += (target - anim) * ImClamp(UI::FrameDeltaTime() * 12.0f, 0.0f, 1.0f);
    if (ImFabs(target - anim) < 0.001f) anim = target;
    ImGui::GetStateStorage()->SetFloat(item_id, anim);
    const float eased = anim * anim * (3.0f - 2.0f * anim);

    if (row_label && row_label[0]) {
        dl->AddText(font, label_font_sz,
                    SnapText(ImVec2(mn.x + m.control_margin, mn.y + (row_h - title_h) * 0.5f)),
                    label_color ? label_color : UI::C.text, row_label);
    }

    const float track_r = ImMax(5.0f * unit, track_h * 0.22f);
    UI::DrawControlFrame(dl, track_min, track_max, UI::T.track, track_r);
    const float inset = ImMax(2.0f * unit, track_h * 0.12f);
    const ImVec2 inner_min(track_min.x + inset, track_min.y + inset);
    const ImVec2 inner_max(track_max.x - inset, track_max.y - inset);
    const float split_x = (inner_min.x + inner_max.x) * 0.5f;
    const float segment_w = (inner_max.x - inner_min.x) * 0.5f;
    const ImVec2 active_min(inner_min.x + segment_w * eased, inner_min.y);
    const ImVec2 active_max(active_min.x + segment_w, inner_max.y);
    DrawCutRectFilled(dl, active_min, active_max,
                      ColorU32(UI::T.accent_soft, 0.96f), ImMax(2.0f, track_r * 0.55f));
    DrawCutRectOutline(dl, active_min, active_max,
                       ColorU32(UI::T.accent, 0.54f), ImMax(2.0f, track_r * 0.55f),
                       ImMax(1.0f, unit));
    dl->AddLine(ImVec2(split_x, inner_min.y + unit),
                ImVec2(split_x, inner_max.y - unit),
                ColorU32(UI::T.membrane, 0.48f), ImMax(1.0f, unit));

    const float half_w = track_w * 0.5f;
    const ImU32 left_col = ColorU32(ImLerp(UI::T.text, UI::T.faint, eased));
    const ImU32 right_col = ColorU32(ImLerp(UI::T.faint, UI::T.text, eased));
    dl->AddText(font, side_font_sz,
                SnapText(ImVec2(track_min.x + (half_w - left_sz.x) * 0.5f, mn.y + (row_h - left_sz.y) * 0.5f)),
                left_col, left ? left : "");
    dl->AddText(font, side_font_sz,
                SnapText(ImVec2(track_min.x + half_w + (half_w - right_sz.x) * 0.5f, mn.y + (row_h - right_sz.y) * 0.5f)),
                right_col, right ? right : "");
    ImGui::PopID();
    return changed;
}

bool PanelCombo(const char* label, int* current, const char* const items[], int count) {
    if (!label || !current || !items || count <= 0) return false;
    EnsurePanelControlWidth();
    const OverlayMetrics& m = g_overlay_metrics;
    const float unit = m.unit;
    const float combo_rounding = 6.0f * unit;
    ImFont* font = ImGui::GetFont();
    const float preferred_font_sz = PanelRowFontSize(m);
    const float track_w_est = PanelSharedControlWidth(m);
    const float label_max_w = ImMax(1.0f, g_panel_control_width - m.control_margin * 2.0f -
                                           track_w_est - 8.0f * unit);
    const float font_sz = FitTextSize(font, label, preferred_font_sz, label_max_w);
    const ImVec2 label_sz = CalcStaticTextSizeCached(font, font_sz, label);
    const float row_h = ImMax(label_sz.y, m.check_size) + m.row_pad_y * 2.0f;
    const int idx = ImClamp(*current, 0, count - 1);

    ImGui::PushID(label);
    const bool clicked = ImGui::InvisibleButton("##combo_hit", ImVec2(g_panel_control_width, row_h), kTouchPressFlags);
    const ImGuiID item_id = ImGui::GetItemID();
    bool changed = false;

    ImVec2 mn = ImGui::GetItemRectMin();
    ImVec2 mx = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (ImGui::IsItemHovered() && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        dl->AddRectFilled(ImVec2(mn.x + unit * 4.0f, mn.y + unit * 2.0f),
                          ImVec2(mx.x - unit * 4.0f, mx.y - unit * 2.0f),
                          UI::C.hover030, combo_rounding);
    }

    // 标签裁到轨道左侧,避免长中文撞上 combo 轨道。
    {
        const float label_clip_x = ImMax(mn.x + m.control_margin,
                                         mx.x - m.control_margin - track_w_est - 8.0f * unit);
        dl->PushClipRect(mn, ImVec2(label_clip_x, mx.y), true);
        dl->AddText(font, font_sz,
                    SnapText(ImVec2(mn.x + m.control_margin, mn.y + (row_h - label_sz.y) * 0.5f)),
                    UI::C.text, label);
        dl->PopClipRect();
    }

    const float track_w = PanelSharedControlWidth(m);
    const float track_h = PanelTrackHeight(m, row_h);
    const ImVec2 track_min(mx.x - m.control_margin - track_w, mn.y + (row_h - track_h) * 0.5f);
    const ImVec2 track_max(track_min.x + track_w, track_min.y + track_h);
    UI::DrawControlFrame(dl, track_min, track_max, UI::T.surface_alt, combo_rounding);

    const float arrow_w = unit * 10.0f;
    // 再往左挪（往中间靠）：偏移由 15u → 22u。
    const ImVec2 arrow_center(track_max.x - unit * 22.0f, mn.y + row_h * 0.5f);
    const float value_left = track_min.x + unit * 6.0f;
    const float value_right = arrow_center.x - arrow_w * 0.5f - unit * 4.0f;
    DrawAnimatedOptionValue(dl, font, item_id, items, count, idx, preferred_font_sz,
                            ImVec2(value_left, mn.y), ImVec2(value_right, mx.y),
                            7.0f * unit);
    // RenderArrow 内部以 draw_list FontSize 为基准盒子（h=FontSize），箭头中心=pos+(h*0.5, h*0.5*scale)。
    // 用真实 FontSize 反推 pos，保证箭头精确居中在 arrow_center（水平+垂直都对中）。
    const float arrow_render_scale = 0.55f;
    const float arrow_box = ImGui::GetFontSize();
    const float bead = ImMax(1.5f, unit * 1.8f);
    dl->AddCircleFilled(ImVec2(arrow_center.x-bead*2.2f, arrow_center.y), bead,
                        ColorU32(UI::T.membrane, 0.55f), 12);
    dl->AddCircleFilled(arrow_center, bead, ColorU32(UI::T.accent, 0.85f), 12);
    dl->AddCircleFilled(ImVec2(arrow_center.x+bead*2.2f, arrow_center.y), bead,
                        ColorU32(UI::T.nucleus, 0.72f), 12);

    if (clicked) {
        ImGui::OpenPopup("##combo_popup");
    }

    // 靠近内容区底部时向上弹出,避免盖住下方的血条粗细等控件。
    const float item_h = ImGui::GetTextLineHeightWithSpacing();
    const float popup_pad = unit * 12.0f;
    const float popup_h_est = item_h * static_cast<float>(ImMax(1, count)) + popup_pad;
    const float display_max_y = ImGui::GetIO().DisplaySize.y;
    const float open_down_y = track_max.y + unit * 2.0f;
    const float open_up_y = track_min.y - unit * 2.0f - popup_h_est;
    const bool open_up = (open_down_y + popup_h_est > display_max_y - 8.0f * unit) &&
                         (open_up_y > 4.0f * unit);
    ImGui::SetNextWindowPos(ImVec2(track_min.x, open_up ? open_up_y : open_down_y));
    ImGui::SetNextWindowSize(ImVec2(track_w, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(unit * 6.0f, unit * 6.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, combo_rounding);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, UI::Opaque(UI::T.surface));
    ImGui::PushStyleColor(ImGuiCol_Border, UI::Opaque(UI::T.edge));
    if (ImGui::BeginPopup("##combo_popup")) {
        for (int i = 0; i < count; ++i) {
            if (!items[i]) continue;
            const bool active = (i == *current);
            if (ImGui::Selectable(items[i], active, 0, ImVec2(track_w - unit * 8.0f, 0.0f))) {
                if (*current != i) {
                    *current = i;
                    changed = true;
                }
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
    ImGui::PopID();
    return changed;
}

bool MiniComboStacked(const char* label, int* current, const char* const items[], int count) {
    if (!label || !current || !items || count <= 0) return false;
    EnsurePanelControlWidth();
    const OverlayMetrics& m = g_overlay_metrics;
    const float unit = m.unit;
    ImFont* font = ImGui::GetFont();
    const float font_sz = PanelRowFontSize(m);
    const ImVec2 label_sz = CalcStaticTextSizeCached(font, font_sz, label);
    const int idx = ImClamp(*current, 0, count - 1);
    const float track_h = ImMax(m.track_h, 27.0f * unit);
    const float row_h = label_sz.y + track_h + 10.0f * unit;

    ImGui::PushID(label);
    const bool clicked = ImGui::InvisibleButton(
        "##combo_stacked_hit", ImVec2(g_panel_control_width, row_h), kTouchPressFlags);
    const ImGuiID item_id = ImGui::GetItemID();
    bool changed = false;
    const ImVec2 mn = ImGui::GetItemRectMin();
    const ImVec2 mx = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    if (ImGui::IsItemHovered() && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        dl->AddRectFilled(ImVec2(mn.x + 4.0f * unit, mn.y + 2.0f * unit),
                          ImVec2(mx.x - 4.0f * unit, mx.y - 2.0f * unit),
                          UI::C.hover030, m.r_ctl);
    }
    dl->PushClipRect(mn, ImVec2(mx.x - m.control_margin, mn.y + label_sz.y + 4.0f * unit), true);
    dl->AddText(font, font_sz, SnapText(ImVec2(mn.x + m.control_margin, mn.y + 1.0f * unit)),
                UI::C.text, label);
    dl->PopClipRect();

    const ImVec2 track_min(mn.x + m.control_margin, mx.y - track_h - 2.0f * unit);
    const ImVec2 track_max(mx.x - m.control_margin, mx.y - 2.0f * unit);
    const float track_w = ImMax(1.0f, track_max.x - track_min.x);
    UI::DrawControlFrame(dl, track_min, track_max, UI::T.surface_alt, m.r_ctl);

    const float arrow_render_scale = 0.55f;
    const float arrow_box = ImGui::GetFontSize();
    const float arrow_w = 10.0f * unit;
    const ImVec2 arrow_center(track_max.x - 18.0f * unit,
                              (track_min.y + track_max.y) * 0.5f);
    const float value_left = track_min.x + 8.0f * unit;
    const float value_right = arrow_center.x - arrow_w * 0.5f - 5.0f * unit;
    DrawAnimatedOptionValue(dl, font, item_id, items, count, idx, font_sz,
                            ImVec2(value_left, track_min.y), ImVec2(value_right, track_max.y),
                            8.0f * unit);
    ImGui::RenderArrow(dl,
                       ImVec2(arrow_center.x - arrow_box * 0.5f,
                              arrow_center.y - arrow_box * 0.5f * arrow_render_scale),
                       UI::C.faint, ImGuiDir_Down, arrow_render_scale);

    if (clicked) {
        ImGui::OpenPopup("##combo_popup");
    }
    const float item_h = ImGui::GetTextLineHeightWithSpacing();
    const float popup_h_est = item_h * static_cast<float>(ImMax(1, count)) + 12.0f * unit;
    const float open_down_y = track_max.y + 2.0f * unit;
    const float open_up_y = track_min.y - 2.0f * unit - popup_h_est;
    const bool open_up = open_down_y + popup_h_est > ImGui::GetIO().DisplaySize.y - 8.0f * unit &&
                         open_up_y > 4.0f * unit;
    ImGui::SetNextWindowPos(ImVec2(track_min.x, open_up ? open_up_y : open_down_y));
    ImGui::SetNextWindowSize(ImVec2(track_w, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.0f * unit, 6.0f * unit));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, m.r_chip);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, UI::Opaque(UI::T.surface));
    ImGui::PushStyleColor(ImGuiCol_Border, UI::Opaque(UI::T.edge));
    if (ImGui::BeginPopup("##combo_popup")) {
        for (int i = 0; i < count; ++i) {
            if (!items[i]) continue;
            const bool active = i == *current;
            if (ImGui::Selectable(items[i], active, 0, ImVec2(track_w - 8.0f * unit, 0.0f))) {
                if (*current != i) {
                    *current = i;
                    changed = true;
                }
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
    ImGui::PopID();
    return changed;
}

bool MiniCombo(const char* label, int* current, const char* const items[], int count) {
    return PanelCombo(label, current, items, count);
}

bool MiniIntSlider(const char* label, int* value, int vmin, int vmax) {
    float v = static_cast<float>(*value);
    bool changed = MiniSlider(label, &v, static_cast<float>(vmin), static_cast<float>(vmax), "%.0f");
    if (changed) *value = static_cast<int>(std::round(v));
    return changed;
}

int AimBoneToIndex(EAimBone bone) {
    switch (bone) {
        case EAimBone::Head: return 0;
        case EAimBone::Neck: return 1;
        case EAimBone::Chest: return 2;
        case EAimBone::Nearest: return 3;
        case EAimBone::ForceHead: return 4;
    }
    return 0;
}

EAimBone IndexToAimBone(int index) {
    switch (index) {
        case 1: return EAimBone::Neck;
        case 2: return EAimBone::Chest;
        case 3: return EAimBone::Nearest;
        case 4: return EAimBone::ForceHead;
        case 0:
        default: return EAimBone::Head;
    }
}

// PriorityToIndex / IndexToPriority 已删除：EDistancePriority 字段废弃，
// 由 EAimBone::Nearest 表达"最近部位"语义；其余优先级选项 (Farthest) 直接取消，
// 准心优先作为默认行为内置于 BuildAimError。

int AimTriggerToIndex(EAimTriggerMode value) {
    switch (value) {
        case EAimTriggerMode::FireOnly:      return 0;
        case EAimTriggerMode::ScopeOnly:     return 1;
        case EAimTriggerMode::Force:         return 2;
        case EAimTriggerMode::CrouchOnly:    return 3;
        case EAimTriggerMode::CrouchAndFire: return 4;
        case EAimTriggerMode::CrouchOrFire:  return 5;
    }
    return 2;
}

EAimTriggerMode IndexToAimTrigger(int index) {
    switch (index) {
        case 0: return EAimTriggerMode::FireOnly;
        case 1: return EAimTriggerMode::ScopeOnly;
        case 2: return EAimTriggerMode::Force;
        case 3: return EAimTriggerMode::CrouchOnly;
        case 4: return EAimTriggerMode::CrouchAndFire;
        case 5: return EAimTriggerMode::CrouchOrFire;
        // 越界回落到 ZEN 的出厂档 0(开火), 与 AimWeaponCheats::aim_trigger 默认一致。
        default: return EAimTriggerMode::Force;
    }
}

int BoxStyleToIndex(EBoxStyle style) {
    switch (style) {
        case EBoxStyle::Corner: return 1;
        case EBoxStyle::Edge: return 2;
        case EBoxStyle::Full:
        default: return 0;
    }
}

EBoxStyle IndexToBoxStyle(int index) {
    switch (index) {
        case 1: return EBoxStyle::Corner;
        case 2: return EBoxStyle::Edge;
        default: return EBoxStyle::Full;
    }
}

bool DrawColorSwatch(const char* id,
                     float col[3],
                     float size,
                     bool* row_enabled,
                     ImVec2 hit_size) {
    if (!col) {
        ImGui::Dummy(ImVec2(size, size));
        return false;
    }
    const ImVec2 p = ImGui::GetCursorScreenPos();
    if (hit_size.x <= 0.0f || hit_size.y <= 0.0f) {
        const float slop = TouchHitSlop(g_overlay_metrics.unit, size);
        hit_size = ImVec2(size + slop * 2.0f, size + slop * 2.0f);
    }
    hit_size.x = ImMax(size, hit_size.x);
    hit_size.y = ImMax(size, hit_size.y);
    const ImVec2 hit_min(p.x - (hit_size.x - size) * 0.5f,
                         p.y - (hit_size.y - size) * 0.5f);
    ImGui::SetCursorScreenPos(hit_min);
    const bool swatch_pressed = ImGui::InvisibleButton(
        id,
        hit_size,
        ImGuiButtonFlags_PressedOnClick);
    const bool hovered = ImGui::IsItemHovered() && ImGui::IsMouseDown(ImGuiMouseButton_Left);
    bool changed = false;
    char popup_id[96];
    std::snprintf(popup_id, sizeof(popup_id), "%s_pick", id);
    if (swatch_pressed) {
        if (row_enabled && !*row_enabled) {
            *row_enabled = true;
            changed = true;
        }
        ImGui::OpenPopup(popup_id);
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    // 色块用最小一档圆角(与勾选框同档),配合外深边,方形观感更硬朗。
    const float rnd = ImMax(2.0f * g_overlay_metrics.unit, size * 0.19f);
    const ImVec2 p_max(p.x + size, p.y + size);
    const ImU32 fill = IM_COL32((int)(ImClamp(col[0], 0.0f, 1.0f) * 255.0f + 0.5f),
                                (int)(ImClamp(col[1], 0.0f, 1.0f) * 255.0f + 0.5f),
                                (int)(ImClamp(col[2], 0.0f, 1.0f) * 255.0f + 0.5f), 255);
    dl->AddRectFilled(p, p_max, fill, rnd);
    // 描边跟其它控件同一层级:实色单圈 edge(半透明 border 压在任意用户色上会
    // 与色块本身混出一圈脏边,这正是「颜色样式」卡看着发冲的原因)。
    dl->AddRect(p, p_max,
                ColorU32(UI::Opaque(hovered ? UI::T.accent : UI::T.edge)),
                rnd, 0, 1.0f);

    const bool popup_open = swatch_pressed || ImGui::IsPopupOpen(popup_id);
    if (popup_open && ImGui::BeginPopup(popup_id)) {
        changed |= ImGui::ColorPicker3(id, col,
                                       ImGuiColorEditFlags_NoSidePreview |
                                       ImGuiColorEditFlags_NoSmallPreview);
        ImGui::EndPopup();
    }
    return changed;
}

bool PanelColor(const char* label, float col[3]) {
    if (!label || !col) return false;
    EnsurePanelControlWidth();
    const OverlayMetrics& m = g_overlay_metrics;
    const float unit = m.unit;
    ImFont* font = ImGui::GetFont();
    const float font_sz = ImGui::GetFontSize() * m.row_text_scale / 1.1764706f;
    const ImVec2 label_sz = CalcStaticTextSizeCached(font, font_sz, label);
    const float swatch = m.color_swatch;
    const float row_h = ImMax(label_sz.y, swatch) + m.row_pad_y * 2.0f;

    ImGui::PushID(label);
    const ImVec2 start = ImGui::GetCursorScreenPos();
    const float row_w = g_panel_control_width;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (ImGui::IsMouseHoveringRect(start, ImVec2(start.x + row_w, start.y + row_h), true)) {
        dl->AddRectFilled(ImVec2(start.x + unit * 4.0f, start.y + unit * 2.0f),
                          ImVec2(start.x + row_w - unit * 4.0f, start.y + row_h - unit * 2.0f),
                          UI::C.hover030, m.r_ctl);
    }
    const float swatch_x = start.x + row_w - m.control_margin - swatch;
    // 与 PanelCheckbox / PanelCombo 一致:标签裁到色块左侧。
    // 双列色板里列宽只有一半,"掩体射线"这类四字名原本会直接压到色块上。
    {
        const float label_clip_x = ImMax(start.x + m.control_margin, swatch_x - 6.0f * unit);
        dl->PushClipRect(start, ImVec2(label_clip_x, start.y + row_h), true);
        dl->AddText(font, font_sz,
                    SnapText(ImVec2(start.x + m.control_margin, start.y + (row_h - label_sz.y) * 0.5f)),
                    UI::C.text, label);
        dl->PopClipRect();
    }

    ImGui::SetCursorScreenPos(ImVec2(swatch_x, start.y + (row_h - swatch) * 0.5f));
    const bool changed = DrawColorSwatch("##sw", col, swatch);
    ImGui::SetCursorScreenPos(ImVec2(start.x, start.y + row_h));
    ImGui::PopID();
    return changed;
}

static float DenseControlSlotWidth(const OverlayMetrics& m) {
    // 36u 在当前 Android surface 上约等于 42-44 个物理像素；视觉色块仍保持 18u。
    return ImMax(36.0f * m.unit, m.color_swatch + 14.0f * m.unit);
}

bool PanelColorPair(const char* label, float primary_col[3], float secondary_col[3],
                    float row_height) {
    if (!label || !primary_col) return false;
    EnsurePanelControlWidth();
    const OverlayMetrics& m = g_overlay_metrics;
    const float unit = m.unit;
    const float slot = DenseControlSlotWidth(m);
    const float row_h = row_height > 0.0f ? row_height : CalcPanelRowHeight(label);
    // 颜色页可按卡片实际高度压缩行距；色块只在行高确实不足时才同步缩小。
    const float swatch = ImMin(m.color_swatch, ImMax(16.0f * unit, row_h - 6.0f * unit));
    const float row_w = g_panel_control_width;
    const ImVec2 start = ImGui::GetCursorScreenPos();
    const float right = start.x + row_w - m.control_margin;
    const float secondary_cell_x = right - slot;
    // 色板有固定的「常规 / 掩体」列头,主色必须始终落在左侧常规列。
    // 没有掩体色的行保留右列空位,不能把主色右对齐到掩体列下。
    const float primary_cell_x = secondary_cell_x - slot;
    const float first_cell_x = primary_cell_x;

    ImGui::PushID(label);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const bool row_held = ImGui::IsMouseDown(ImGuiMouseButton_Left) &&
        ImGui::IsMouseHoveringRect(start, ImVec2(start.x + row_w, start.y + row_h), true);
    if (row_held) {
        dl->AddRectFilled(ImVec2(start.x + 4.0f * unit, start.y + 2.0f * unit),
                          ImVec2(start.x + row_w - 4.0f * unit, start.y + row_h - 2.0f * unit),
                          UI::C.hover030, m.r_ctl);
    }

    ImFont* font = ImGui::GetFont();
    const float font_sz = PanelRowFontSize(m);
    const ImVec2 label_sz = CalcStaticTextSizeCached(font, font_sz, label);
    const float label_clip_x = ImMax(start.x + m.control_margin, first_cell_x - 5.0f * unit);
    dl->PushClipRect(start, ImVec2(label_clip_x, start.y + row_h), true);
    dl->AddText(font, font_sz,
                SnapText(ImVec2(start.x + m.control_margin, start.y + (row_h - label_sz.y) * 0.5f)),
                UI::C.text, label);
    dl->PopClipRect();

    const ImVec2 cell_hit(ImMax(swatch, slot - 4.0f * unit),
                          ImMax(swatch, row_h - 4.0f * unit));
    const auto swatch_pos = [&](float cell_x) {
        return ImVec2(cell_x + (slot - swatch) * 0.5f,
                      start.y + (row_h - swatch) * 0.5f);
    };
    bool changed = false;
    ImGui::SetCursorScreenPos(swatch_pos(primary_cell_x));
    changed |= DrawColorSwatch("##primary", primary_col, swatch, nullptr, cell_hit);
    if (secondary_col) {
        ImGui::SetCursorScreenPos(swatch_pos(secondary_cell_x));
        changed |= DrawColorSwatch("##secondary", secondary_col, swatch, nullptr, cell_hit);
    }

    ImGui::SetCursorScreenPos(ImVec2(start.x, start.y + row_h));
    ImGui::PopID();
    return changed;
}

bool MiniColor(const char* label, float col[3]) {
    return PanelColor(label, col);
}

bool DenseColorSquare(const char* id, float col[3], float size) {
    if (size <= 0.0f) size = g_overlay_metrics.color_swatch;
    return DrawColorSwatch(id, col, size);
}

bool DrawDenseVisualGearPopup(const char* label,
                                      bool* enabled,
                                      float primary_col[3],
                                      float secondary_col[3],
                                      const ImVec2& popup_pos,
                                      float unit) {
    if (!ImGui::IsPopupOpen("##visual_row_gear_popup")) {
        return false;
    }
    bool changed = false;
    const float popup_w = ImClamp(236.0f * unit, 210.0f, 310.0f);
    const ImVec2 disp = GetUiDisplaySize();
    ImVec2 pos(ImClamp(popup_pos.x, 8.0f, ImMax(8.0f, disp.x - popup_w - 8.0f)),
               ImClamp(popup_pos.y, 8.0f, ImMax(8.0f, disp.y - 190.0f * unit)));
    ImGui::SetNextWindowPos(pos, ImGuiCond_Appearing);
    ImGui::SetNextWindowSize(ImVec2(popup_w, 0.0f), ImGuiCond_Appearing);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, UI::Opaque(UI::T.surface));
    ImGui::PushStyleColor(ImGuiCol_Border, UI::Opaque(UI::T.edge));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, UI::Opaque(UI::T.track));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, UI::Opaque(UI::T.hover_soft));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, UI::Opaque(UI::T.accent_soft));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f * unit, 12.0f * unit));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, g_overlay_metrics.panel_rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(9.0f * unit, 9.0f * unit));

    if (ImGui::BeginPopup("##visual_row_gear_popup", ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove)) {
        ImGui::SetWindowFontScale(1.08f);
        ImGui::TextUnformatted(label ? label : "绘制项目");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::Separator();

        if (enabled) {
            bool on = *enabled;
            if (ImGui::Checkbox("启用绘制", &on) && on != *enabled) {
                *enabled = on;
                changed = true;
            }
        }
        if (primary_col) {
            ImGui::SetNextItemWidth(-1.0f);
            changed |= ImGui::ColorEdit3("可见颜色", primary_col,
                                         ImGuiColorEditFlags_NoInputs |
                                         ImGuiColorEditFlags_NoSidePreview);
        }
        if (secondary_col) {
            ImGui::SetNextItemWidth(-1.0f);
            changed |= ImGui::ColorEdit3("遮挡颜色", secondary_col,
                                         ImGuiColorEditFlags_NoInputs |
                                         ImGuiColorEditFlags_NoSidePreview);
        }
        if (primary_col && secondary_col) {
            if (UI::SecondaryButton("同步绘制颜色", ImVec2(-1.0f, 34.0f * unit))) {
                secondary_col[0] = primary_col[0];
                secondary_col[1] = primary_col[1];
                secondary_col[2] = primary_col[2];
                changed = true;
            }
        }
        ImGui::EndPopup();
    }

    ImGui::PopStyleVar(4);
    ImGui::PopStyleColor(5);
    return changed;
}

bool DenseVisualRow(const char* label,
                    bool* enabled,
                    float primary_col[3],
                    float secondary_col[3]) {
    bool changed = false;
    const OverlayMetrics& m = g_overlay_metrics;
    EnsurePanelControlWidth();
    const float unit = m.unit;
    const float preferred_font_sz = ImGui::GetFontSize() * m.row_text_scale / 1.1764706f;
    // 人物页固定展示 12 行。行高只比控件本身多一小段膜边距，确保最后的
    // “玩家距离”也能在同一张卡内出现，同时保留完整的触控高度。
    const float row_h  = ImMax(m.check_size + 6.0f * unit,
                               CalcPanelRowHeight(label) - 6.0f * unit);
    const float sq     = m.color_swatch;
    const float toggle_box = SwitchBoxSize(m);
    const float slot = DenseControlSlotWidth(m);
    ImFont* font = ImGui::GetFont();
    const float gear_draw_size = preferred_font_sz * 0.92f;

    ImGui::PushID(label);
    const ImVec2 start = ImGui::GetCursorScreenPos();
    const float row_w = g_panel_control_width;
    const float right_edge = start.x + row_w - m.control_margin;
    float trailing_x = right_edge;
    const auto take_cell = [&]() {
        trailing_x -= slot;
        return ImVec2(trailing_x, start.y);
    };

    // 从右向左只为实际存在的控件分槽。每个命中矩形都限制在自己的槽内，
    // 不再靠外扩 hit slop 互相覆盖。
    const ImVec2 check_cell = enabled ? take_cell() : ImVec2(right_edge, start.y);
    const ImVec2 secondary_cell = secondary_col ? take_cell() : ImVec2(trailing_x, start.y);
    const ImVec2 primary_cell = primary_col ? take_cell() : ImVec2(trailing_x, start.y);
    const ImVec2 gear_cell = take_cell();
    const float font_sz = FitTextSize(font, label, preferred_font_sz,
                                      gear_cell.x - 5.0f * unit -
                                      (start.x + m.control_margin));

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const bool row_held = ImGui::IsMouseDown(ImGuiMouseButton_Left) &&
        ImGui::IsMouseHoveringRect(start, ImVec2(start.x + row_w, start.y + row_h), true);
    if (row_held) {
        dl->AddRectFilled(ImVec2(start.x + unit * 4.0f, start.y + unit * 2.0f),
                          ImVec2(start.x + row_w - unit * 4.0f, start.y + row_h - unit * 2.0f),
                          UI::C.hover030,
                          m.r_ctl);
    }

    auto center_y = [&](float h) { return start.y + (row_h - h) * 0.5f; };
    const ImVec2 label_sz = CalcStaticTextSizeCached(font, font_sz, label);
    const float label_hit_w = ImMax(1.0f, gear_cell.x - start.x - 4.0f * unit);
    ImGui::SetCursorScreenPos(start);
    const bool label_pressed = ImGui::InvisibleButton(
        "##dense_label", ImVec2(label_hit_w, row_h), kTouchPressFlags);
    if (label_pressed && enabled) {
        *enabled = !*enabled;
        changed = true;
        ImGui::MarkItemEdited(ImGui::GetItemID());
    }
    const bool on = enabled && *enabled;

    {
        const float label_clip_x = ImMax(start.x + m.control_margin, gear_cell.x - 5.0f * unit);
        dl->PushClipRect(start, ImVec2(label_clip_x, start.y + row_h), true);
        dl->AddText(font, font_sz,
                    SnapText(ImVec2(start.x + m.control_margin, center_y(label_sz.y))),
                    on ? UI::C.text : UI::C.muted, label);
        dl->PopClipRect();
    }

    const float hit_inset = 3.0f * unit;
    const ImVec2 gear_hit_min(gear_cell.x + hit_inset, start.y + 2.0f * unit);
    const ImVec2 gear_hit_size(slot - hit_inset * 2.0f, row_h - 4.0f * unit);
    ImGui::SetCursorScreenPos(gear_hit_min);
    const bool gear_pressed = ImGui::InvisibleButton("##row_gear", gear_hit_size, ImGuiButtonFlags_PressedOnClick);
    const bool gear_hovered = ImGui::IsItemHovered() && ImGui::IsMouseDown(ImGuiMouseButton_Left);
    if (gear_pressed) {
        ImGui::OpenPopup("##visual_row_gear_popup");
    }
    const bool gear_open = gear_pressed || ImGui::IsPopupOpen("##visual_row_gear_popup");
    const float gear_x = gear_cell.x + slot * 0.5f;
    DrawCellGlyph(dl, ImVec2(gear_x,start.y+row_h*0.5f),gear_draw_size,CellGlyphCore,
                  (gear_hovered || gear_open) ? UI::C.accent : UI::C.faint,
                  static_cast<float>(ImGui::GetTime()));
    if (gear_open) {
        changed |= DrawDenseVisualGearPopup(label,
                                            enabled,
                                            primary_col,
                                            secondary_col,
                                            ImVec2(gear_x - 190.0f * unit, start.y + row_h + 4.0f * unit),
                                            unit);
    }

    const ImVec2 cell_hit(ImMax(sq, slot - hit_inset * 2.0f),
                          ImMax(sq, row_h - 4.0f * unit));
    const auto swatch_pos = [&](const ImVec2& cell) {
        return ImVec2(cell.x + (slot - sq) * 0.5f, center_y(sq));
    };
    if (primary_col) {
        ImGui::SetCursorScreenPos(swatch_pos(primary_cell));
        changed |= DrawColorSwatch("##c0", primary_col, sq, nullptr, cell_hit);
    }
    if (secondary_col) {
        ImGui::SetCursorScreenPos(swatch_pos(secondary_cell));
        changed |= DrawColorSwatch("##c1", secondary_col, sq, nullptr, cell_hit);
    }

    if (enabled) {
        const ImVec2 bmin(check_cell.x + (slot - toggle_box) * 0.5f, center_y(toggle_box));
        ImGui::SetCursorScreenPos(ImVec2(check_cell.x + hit_inset, start.y + 2.0f * unit));
        const bool pressed = ImGui::InvisibleButton(
            "##dense_toggle",
            ImVec2(slot - hit_inset * 2.0f, row_h - 4.0f * unit),
            kTouchPressFlags);
        const ImGuiID item_id = ImGui::GetItemID();
        if (pressed) {
            *enabled = !*enabled;
            changed = true;
            ImGui::MarkItemEdited(item_id);
        }

        DrawUnifiedCheckBox(dl, item_id, bmin, toggle_box, *enabled, unit);
    }

    ImGui::SetCursorScreenPos(ImVec2(start.x, start.y + row_h));
    ImGui::PopID();
    return changed;
}

bool WorldListRow(const char* label,
                  bool* enabled,
                  float primary_col[3],
                  float secondary_col[3]) {
    if (!enabled) return false;
    EnsurePanelControlWidth();
    const OverlayMetrics& m = g_overlay_metrics;
    const float swatch = m.color_swatch;
    const float gap = m.ui_scale * 8.0f;
    const float row_h = CalcPanelRowHeight(label);

    const ImVec2 start = ImGui::GetCursorScreenPos();
    const float right_edge = start.x + g_panel_control_width;
    // 与 PanelCheckbox 内的盒子右对齐口径保持一致,色块才不会和勾选框错位。
    const float check_x = right_edge - m.control_margin - SwitchBoxSize(m);
    const float c1_x = check_x - gap - swatch;
    const float c0_x = c1_x - gap - swatch;
    const auto center_y = [&](float h) { return start.y + (row_h - h) * 0.5f; };
    const bool show_colors = primary_col || secondary_col;
    const bool primary_hit = show_colors && primary_col &&
        ImGui::IsMouseHoveringRect(InflateRectMin(ImVec2(c0_x, center_y(swatch)),
                                                  TouchHitSlop(m.unit, swatch),
                                                  TouchHitSlop(m.unit, swatch)),
                                   InflateRectMax(ImVec2(c0_x + swatch, center_y(swatch) + swatch),
                                                  TouchHitSlop(m.unit, swatch),
                                                  TouchHitSlop(m.unit, swatch)),
                                   true);
    const bool secondary_hit = show_colors && secondary_col &&
        ImGui::IsMouseHoveringRect(InflateRectMin(ImVec2(c1_x, center_y(swatch)),
                                                  TouchHitSlop(m.unit, swatch),
                                                  TouchHitSlop(m.unit, swatch)),
                                   InflateRectMax(ImVec2(c1_x + swatch, center_y(swatch) + swatch),
                                                  TouchHitSlop(m.unit, swatch),
                                                  TouchHitSlop(m.unit, swatch)),
                                   true);
    if (show_colors) {
        ImGui::SetNextItemAllowOverlap();
    }
    bool changed = PanelCheckbox(label, enabled, primary_hit || secondary_hit);

    if (show_colors) {
        ImGui::PushID(label);

        if (primary_col) {
            ImGui::SetCursorScreenPos(ImVec2(c0_x, center_y(swatch)));
            changed |= DrawColorSwatch("##c0", primary_col, swatch, enabled);
        }
        if (secondary_col) {
            ImGui::SetCursorScreenPos(ImVec2(c1_x, center_y(swatch)));
            changed |= DrawColorSwatch("##c1", secondary_col, swatch, enabled);
        }
        ImGui::PopID();
    }

    // 与 DenseVisualRow 一致:色块可能把 cursor 停在行中部,必须回到本行底边。
    ImGui::SetCursorScreenPos(ImVec2(start.x, start.y + row_h));
    return changed;
}

bool WorldPlainToggleRow(const char* label, bool* value) {
    return PanelCheckbox(label, value);
}

bool WorldCompactSlider(const char* label, float* value, float vmin, float vmax, const char* fmt) {
    return MiniSlider(label, value, vmin, vmax, fmt);
}

void BeginCardGrid(float* half_w, float* full_w, float* row_h, float* gap) {
    ImVec2 avail = ImGui::GetContentRegionAvail();
    CalcSplitPanelLayout(avail.x, avail.y, half_w, full_w, row_h, gap);
}

static float s_page_switch_time = -1.0f;  // BeginPageContentTransition 独有计时
static int s_transition_page_key = -1;

void BeginPageContentTransition(int page_key, bool animate) {
    if (s_transition_page_key != page_key) {
        s_transition_page_key = page_key;
        s_page_switch_time = animate ? static_cast<float>(ImGui::GetTime()) : -1.0f;
    }
    float progress = 1.0f;
    if (animate && s_page_switch_time >= 0.0f) {
        progress = (static_cast<float>(ImGui::GetTime()) - s_page_switch_time) / 0.2f;
        progress = ImClamp(progress, 0.0f, 1.0f);
        if (progress >= 1.0f) {
            s_page_switch_time = -1.0f;
        }
    }
    const float y_off = (1.0f - progress) * g_overlay_metrics.ui_scale * 10.0f;
    const float alpha = progress * 0.80392f + 0.19608f;
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * alpha);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + y_off);
}

void EndPageContentTransition() {
    ImGui::PopStyleVar();
}
}  // namespace UI
