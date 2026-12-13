// Titan Overlay · 冷启动 Splash
//
//   s_splash_start  — 第一次进入 Splash 时记下 GetTime()，作为锚点
//   s_splash_done   — 1s 完成后置位，永不重入
//
// 设计约束：
//   1. 仅 1s，过后永不重入；外层用 atomic 路过判断保证零开销。
//   2. 深色背景 + 品牌字滑入 + accent 圆点呼吸，与主悬浮窗共用色板。

#include "ui_common.h"

#include <atomic>
#include <cmath>

#if 0  // Legacy animated splash disabled temporarily.
namespace UI {

namespace {

constexpr float kSplashDuration = 2.35f;
constexpr float kFadeInDuration = 0.34f;
constexpr float kFadeOutStart   = 2.08f;
constexpr float kBrandLeadIn    = 0.08f;    // 字延 80ms 出现，背景先到位

std::atomic<bool> g_splash_done{false};
float s_splash_start = -1.0f;

inline float EaseOutCubic(float t) {
    t = ImClamp(t, 0.0f, 1.0f);
    const float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

inline float EaseOutBack(float t) {
    t = ImClamp(t, 0.0f, 1.0f);
    constexpr float c1 = 1.70158f;
    constexpr float c3 = c1 + 1.0f;
    const float u = t - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

}  // namespace

bool IsStartupSplashActive() {
    return !g_splash_done.load(std::memory_order_acquire);
}

bool DrawStartupSplash(float screen_w, float screen_h) {
    if (g_splash_done.load(std::memory_order_acquire)) return false;
    if (screen_w <= 0.0f || screen_h <= 0.0f)          return false;

    const float now = (float)ImGui::GetTime();
    if (s_splash_start < 0.0f) {
        s_splash_start = now;
    }
    const float elapsed = now - s_splash_start;
    if (elapsed >= kSplashDuration) {
        g_splash_done.store(true, std::memory_order_release);
        return false;
    }

    const float fade_in  = ImClamp(elapsed / kFadeInDuration, 0.0f, 1.0f);
    const float fade_out = elapsed >= kFadeOutStart
        ? 1.0f - ImClamp((elapsed - kFadeOutStart) / (kSplashDuration - kFadeOutStart), 0.0f, 1.0f)
        : 1.0f;
    const float global_alpha = ImMin(EaseOutCubic(fade_in), fade_out);

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    if (!dl) return true;

    // 血液环境与漂移颗粒保持连续运动，启动页只播放一次。
    const ImVec2 fmin(0.0f, 0.0f);
    const ImVec2 fmax(screen_w, screen_h);
    dl->AddRectFilled(fmin, fmax, ColorU32(Opaque(T.bg), global_alpha));

    const float unit = ImClamp(screen_w / 2400.0f, 0.78f, 1.40f);
    DrawCellularBackdrop(dl, fmin, fmax, unit * 1.6f, global_alpha);

    // 中心居高 — 屏幕高度的 46% 处
    const float cx = screen_w * 0.5f;
    const float cy = screen_h * 0.46f;

    // 中心白细胞由膜、分叶细胞核与颗粒构成，不直接摆放方形 APK 图片。
    const float brand_t   = ImClamp((elapsed - kBrandLeadIn) / 0.42f, 0.0f, 1.0f);
    const float brand_e   = EaseOutBack(brand_t);
    const float brand_y   = cy + (1.0f - brand_e) * 28.0f * unit;
    const float brand_a   = global_alpha * EaseOutCubic(brand_t);

    ImFont* font = ImGui::GetFont();
    const float font_sz = ImGui::GetFontSize() * (2.15f + 0.22f * brand_e) * unit;
    const ImVec2 brand_sz = font
        ? font->CalcTextSizeA(font_sz, FLT_MAX, 0.0f, kTitanBrand)
        : ImGui::CalcTextSize(kTitanBrand);

    const float breathe = 0.5f * (sinf(elapsed * 4.4f) + 1.0f);
    const float cell_size = brand_sz.y * 1.42f;
    const float gap = brand_sz.y * 0.34f;
    const float total_w = cell_size + gap + brand_sz.x;
    const float cell_x = cx-total_w*0.5f+cell_size*0.5f;
    const float text_x = cell_x+cell_size*0.5f+gap;
    const float text_y = brand_y-brand_sz.y*0.5f;
    const ImVec2 cell_pos(cell_x, brand_y);

    const float rotation = elapsed * 0.28f;
    const float cell_scale = 1.0f + 0.035f * std::sin(elapsed * 2.8f);
    dl->AddCircleFilled(cell_pos, cell_size*0.52f*cell_scale,
                        ColorU32(T.accent_soft,0.88f*brand_a),32);
    dl->AddCircle(cell_pos, cell_size*0.52f*cell_scale,
                  ColorU32(T.membrane,0.88f*brand_a),32,ImMax(1.0f,1.5f*unit));
    for (int i=0;i<3;++i) {
        const float a=rotation+i*2.094395f;
        const ImVec2 lobe(cell_pos.x+std::cos(a)*cell_size*0.14f,
                          cell_pos.y+std::sin(a)*cell_size*0.14f);
        dl->AddCircleFilled(lobe,cell_size*(0.14f+(i==0?0.02f:0.0f)),
                            ColorU32(T.nucleus,(0.78f+0.18f*breathe)*brand_a),20);
    }
    for (int i=0;i<5;++i) {
        const float a=-rotation*0.7f+i*1.256637f;
        dl->AddCircleFilled(ImVec2(cell_pos.x+std::cos(a)*cell_size*0.36f,
                                   cell_pos.y+std::sin(a)*cell_size*0.36f),
                            cell_size*0.025f,ColorU32(T.accent,0.62f*brand_a),12);
    }

    if (font && brand_a > 0.005f) {
        // 投影：偏下 2px，比品牌字暗 65%
        dl->AddText(font, font_sz, ImVec2(text_x + 2.0f * unit, text_y + 2.0f * unit),
                    ColorU32(ImVec4(0.0f, 0.0f, 0.0f, 1.0f), 0.35f * brand_a),
                    kTitanBrand);
        dl->AddText(font, font_sz, ImVec2(text_x, text_y),
                    ColorU32(T.text, brand_a),
                    kTitanBrand);
    }

    // 环境部署文字与技术支持署名分层渐显渐隐。
    const float ver_t = ImClamp((elapsed - 0.18f) / 0.40f, 0.0f, 1.0f);
    const float ver_a = global_alpha * EaseOutCubic(ver_t);
    if (font && ver_a > 0.005f) {
        const char* status = "正在准备运行环境";
        const float ver_sz = ImGui::GetFontSize() * 0.92f;
        const ImVec2 vs = font->CalcTextSizeA(ver_sz, FLT_MAX, 0.0f, status);
        dl->AddText(font, ver_sz,
                    ImVec2(cx - vs.x * 0.5f, brand_y + brand_sz.y * 0.55f + 18.0f * unit),
                    ColorU32(T.muted, ver_a), status);
    }

    // 连续膜轨道进度条。
    {
        const float prog_t = ImClamp((elapsed - 0.16f) / 1.82f, 0.0f, 1.0f);
        const float bar_w = ImMin(screen_w*0.30f, 430.0f*unit);
        const float bar_h = 8.0f*unit;
        const ImVec2 bmin(cx-bar_w*0.5f,brand_y+brand_sz.y*0.55f+52.0f*unit);
        const ImVec2 bmax(cx+bar_w*0.5f,bmin.y+bar_h);
        dl->AddRectFilled(bmin,bmax,ColorU32(T.track,0.92f*global_alpha),bar_h*0.5f);
        const ImVec2 fmax(bmin.x+bar_w*EaseOutCubic(prog_t),bmax.y);
        dl->AddRectFilled(bmin,fmax,ColorU32(T.accent,0.92f*global_alpha),bar_h*0.5f);
        dl->AddCircleFilled(ImVec2(fmax.x,(bmin.y+bmax.y)*0.5f),bar_h*0.72f,
                            ColorU32(T.membrane,0.92f*global_alpha),16);
        dl->AddRect(bmin,bmax,ColorU32(T.membrane,0.30f*global_alpha),bar_h*0.5f,0,1.0f);
    }
    {
        const char* support = "This project is technically supported by WBC.";
        const float support_t = ImClamp((elapsed-0.42f)/0.62f,0.0f,1.0f) *
                                (elapsed>1.72f ? 1.0f-ImClamp((elapsed-1.72f)/0.40f,0.0f,1.0f) : 1.0f);
        const float fs = ImGui::GetFontSize()*0.68f;
        const ImVec2 ts = font->CalcTextSizeA(fs,FLT_MAX,0.0f,support);
        dl->AddText(font,fs,ImVec2(cx-ts.x*0.5f,brand_y+brand_sz.y*0.55f+78.0f*unit),
                    ColorU32(T.faint,support_t*global_alpha),support);
    }

    return true;
}

}  // namespace UI

#endif  // Legacy animated splash

namespace UI {

namespace {

constexpr float kSimpleSplashDuration = 1.05f;
constexpr float kSimpleFadeInDuration = 0.24f;
constexpr float kSimpleFadeOutStart = 0.73f;

std::atomic<bool> g_simple_splash_done{false};
float s_simple_splash_start = -1.0f;

inline float SimpleSmoothStep(float t) {
    t = ImClamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

}  // namespace

bool IsStartupSplashActive() {
    return !g_simple_splash_done.load(std::memory_order_acquire);
}

bool DrawStartupSplash(float screen_w, float screen_h) {
    if (g_simple_splash_done.load(std::memory_order_acquire)) {
        return false;
    }
    if (screen_w <= 0.0f || screen_h <= 0.0f) {
        return false;
    }

    const float now = static_cast<float>(ImGui::GetTime());
    if (s_simple_splash_start < 0.0f) {
        s_simple_splash_start = now;
    }
    const float elapsed = now - s_simple_splash_start;
    if (elapsed >= kSimpleSplashDuration) {
        g_simple_splash_done.store(true, std::memory_order_release);
        return false;
    }

    const float fade_in = SimpleSmoothStep(
        elapsed / kSimpleFadeInDuration);
    const float fade_out = elapsed > kSimpleFadeOutStart
        ? 1.0f - SimpleSmoothStep(
            (elapsed - kSimpleFadeOutStart) /
            (kSimpleSplashDuration - kSimpleFadeOutStart))
        : 1.0f;
    const float alpha = ImClamp(ImMin(fade_in, fade_out), 0.0f, 1.0f);

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    if (!dl) {
        return true;
    }

    const ImVec2 min(0.0f, 0.0f);
    const ImVec2 max(screen_w, screen_h);
    dl->AddRectFilled(min, max, ColorU32(Opaque(T.bg), alpha));

    ImFont* font = ImGui::GetFont();
    if (font && alpha > 0.002f) {
        const float unit = ImClamp(
            ImMin(screen_w, screen_h) / 1080.0f, 0.80f, 1.35f);
        const float font_size = ImGui::GetFontSize() * 2.18f * unit;
        const ImVec2 text_size =
            font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, kTitanBrand);
        const ImVec2 text_pos(
            (screen_w - text_size.x) * 0.5f,
            (screen_h - text_size.y) * 0.5f);
        dl->AddText(font, font_size, text_pos,
                    ColorU32(T.text, alpha), kTitanBrand);

        const float rule_w = ImMin(
            screen_w * 0.16f, text_size.x * 0.86f);
        const float rule_y =
            text_pos.y + text_size.y + 16.0f * unit;
        dl->AddLine(
            ImVec2(screen_w * 0.5f - rule_w * 0.5f, rule_y),
            ImVec2(screen_w * 0.5f + rule_w * 0.5f, rule_y),
            ColorU32(T.accent, alpha * 0.82f),
            ImMax(1.0f, 2.0f * unit));
    }

    return true;
}

}  // namespace UI