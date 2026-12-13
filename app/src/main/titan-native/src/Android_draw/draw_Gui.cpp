#include "draw.h"
#include "imgui_internal.h"

#include "ui/ui_common.h"
#include "ui/draw_opacity.h"
#include "ui/workbench_cards.h"
#include "ui/touch_scroll.h"
#include "ui/body_point_selector.h"
#include "ui/bezier_canvas.h"
using UI::WithAlpha;
using UI::ColorU32;
using UI::GetUiDisplaySize;
using UI::CalcStaticTextSizeCached;
using UI::kTitanBrand;
using UI::kTitanVersion;
using UI::kTouchPressFlags;
using UI::g_di_bounds_min;
using UI::g_di_bounds_max;
using UI::g_di_draw_alpha;
using UI::TickDynamicIsland;
using UI::DrawDynamicIsland;
using UI::MenuMorphT;
using namespace UI;
using UI::DrawStartupDriverGate;
using UI::DrawStartupSplash;
using UI::IsStartupSplashActive;

#include "utils/touch_coord.h"
#include "My_font/zh_Font.h"
#include "My_font/fontawesome-brands.h"
#include "My_font/fontawesome-regular.h"
#include "My_font/fontawesome-solid.h"
#include "render/spike_draw.h"
#include "render/spike_icon_font.h"
#include "My_font/gui_icon.h"
   
#include "My_icon/pic_preview_png.h"
#include "My_icon/pic_hero_sage_png.h"
#include "My_icon/pic_titan_about_avatar_png.h"
#include "My_icon/pic_launcher_png.h"

#include "esp.h"
#include "kernel_driver.h"
#include "touch_transform.h"
#include "render/esp_assets.h"
#include "runtime/aim_curve.h"
#include "runtime/codv_runtime.h"
#include "runtime/control_runtime.h"
#include "runtime/overlay_config_state.h"
#include "runtime_config.h"
#include "../CODV/config/touch_output_policy.h"
#include "runtime_config_store.h"
#include "../CODV/radar/radar_settings.h"
#include "../CODV/radar/radar_protocol.h"
#include "game/id_catalog.h"
#include "game/game_state.h"  // GameState::NowMs()/GetPid() 运行期时钟
#include "memory/base_rw.h"
#include "game/ue4/UE4Offsets.h"

#include <cerrno>
#include <cctype>
#include <cstring>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <dirent.h>
#include <string>
#include <sys/stat.h>

TextureInfo Preview_image{};
TextureInfo Hero_Sage_image{};
TextureInfo AboutAvatar_image{};
TextureInfo Launcher_image{};

ImFont* zh_font = NULL;
ImFont* icon_font_0 = NULL;
ImFont* icon_font_1 = NULL;
ImFont* icon_font_2 = NULL;

namespace ESP { Settings g_settings; }

static ImVec2 g_preview_screen_min(0.0f, 0.0f);
static ImVec2 g_preview_screen_max(0.0f, 0.0f);
static ImVec2 g_preview_clip_min(0.0f, 0.0f);
static ImVec2 g_preview_clip_max(0.0f, 0.0f);
static int g_preview_layout_frame = -1;
static ImVec2 g_titan_root_min(0.0f, 0.0f);
static ImVec2 g_titan_root_size(0.0f, 0.0f);

static float g_menu_alpha = 1.0f;
static double g_save_notice_until = 0.0;
enum class OverlayNoticeTone {
    Success = 0,
    Info,
    Warning,
    Error,
};
static OverlayNoticeTone g_save_notice_tone = OverlayNoticeTone::Success;
static char g_save_notice_label[128] = "";

struct TitanMenuState;

static void ClearPendingOverlayConfigSave() {
    titan::codv::ClearOverlayConfigAutoSave();
}

static void FlushPendingOverlayConfigSave(bool force) {
    const bool input_active =
        ImGui::IsAnyItemActive() || ImGui::IsMouseDown(ImGuiMouseButton_Left);
    titan::codv::FlushOverlayConfigAutoSave(force, input_active);
}

static void ShowOverlayNotice(const char* label, OverlayNoticeTone tone) {
    g_save_notice_tone = tone;
    std::snprintf(g_save_notice_label, sizeof(g_save_notice_label), "%s",
                  label ? label : "");
    g_save_notice_until = ImGui::GetTime() + 3.0;
}

static void ShowConfigNotice(bool ok, const char* success_label, const char* failure_label) {
    ShowOverlayNotice(ok ? success_label : failure_label,
                      ok ? OverlayNoticeTone::Success : OverlayNoticeTone::Error);
}

static void NormalizeOverlayConfig(CheatConfig& cfg) {
    auto clamp_player_float = [](float& value, float fallback, float lo, float hi) {
        if (!(value >= lo && value <= hi)) {
            if (!(value > 0.0f)) value = fallback;
            value = ImClamp(value, lo, hi);
        }
    };
    cfg.player.health_bar_position = std::clamp(cfg.player.health_bar_position, 0, 3);
    cfg.player.armor_bar_position = std::clamp(cfg.player.armor_bar_position, 0, 3);
    cfg.misc.coord_range = std::clamp(cfg.misc.coord_range, 0, 1);
    // Keep the legacy single-position key meaningful for older builds.
    cfg.player.bar_position = cfg.player.health_bar_position;
    clamp_player_float(cfg.player.box_thickness, 1.5f, 0.5f, 8.0f);
    clamp_player_float(cfg.player.head_icon_size, 0.22f, 0.08f, 0.50f);
    clamp_player_float(cfg.player.head_icon_px, 24.0f, 10.0f, 64.0f);
    clamp_player_float(cfg.player.weapon_icon_size, 1.0f, 0.35f, 3.0f);
    clamp_player_float(cfg.player.weapon_icon_px, 22.0f, 10.0f, 64.0f);
    clamp_player_float(cfg.player.player_name_size, 14.0f, 8.0f, 32.0f);
    clamp_player_float(cfg.player.health_bar_thickness, 5.0f, 1.0f, 14.0f);
    clamp_player_float(cfg.player.armor_bar_thickness, 5.0f, 1.0f, 14.0f);
    clamp_player_float(cfg.player.health_armor_gap, 3.0f, 1.0f, 10.0f);
}

// PhysX is the only exposed cover source. Missing or rejected local map models
// fall through to the live DynamicRigid/HeightField/static extraction pipeline.

static void RestoreAimOutputChannelIfDisabled(CheatConfig& cfg) {
    if (cfg.input.aim != EInputChannelMode::Disabled) {
        return;
    }

    const auto kind = titan::driver::GetKernelDriverConfig().kind;
    const EInputChannelMode channel = titan::codv::NormalizeInputChannelForRole(
        EInputChannelMode::Gyro, titan::codv::EChannelRole::Aim, kind);
    if (channel == EInputChannelMode::Disabled) {
        return;
    }

    cfg.input.aim = channel;
    cfg.gyro.enabled = channel == EInputChannelMode::Gyro ||
                       channel == EInputChannelMode::Auto ||
                       channel == EInputChannelMode::Both;
    cfg.touch.enabled = channel == EInputChannelMode::DriverTouch ||
                        channel == EInputChannelMode::WriteTouch ||
                        channel == EInputChannelMode::Auto ||
                        channel == EInputChannelMode::Both;
}

struct DriverUiStatusSnapshot {
    titan::driver::KernelDriverBackendStatus backend;
    bool startup_ready = false;
};

static const DriverUiStatusSnapshot& GetCachedDriverUiStatus() {
    static DriverUiStatusSnapshot cached{};
    static uint64_t last_refresh_ms = 0;
    const uint64_t now_ms = GameState::NowMs();
    if (last_refresh_ms == 0 ||
        now_ms < last_refresh_ms ||
        now_ms - last_refresh_ms >= 250) {
        cached.backend = titan::driver::GetKernelDriverBackendStatus();
        cached.startup_ready = titan::driver::KernelDriverStartupReady();
        last_refresh_ms = now_ms;
    }
    return cached;
}

static bool g_ui_edit_save_pending = false;

static void CommitOverlayConfig(const CheatConfig& cfg, bool auto_save) {
    CheatConfig normalized = cfg;
    NormalizeOverlayConfig(normalized);
    static CheatConfig s_last_normalized;
    static uint64_t s_last_version = 0;
    static bool s_have_last = false;
    const uint64_t version = titan::codv::GetOverlayConfigVersion();
    if (s_have_last &&
        s_last_version == version &&
        CheatConfigEquals(s_last_normalized, normalized)) {
        return;
    }
    titan::codv::CommitOverlayConfigSnapshot(normalized, auto_save);
    s_last_normalized = normalized;
    s_have_last = true;
    s_last_version = titan::codv::GetOverlayConfigVersion();
}

// 用户显式点保存 / 重置 / 结束校准这三处要弹提示，必须知道真实成败，
// 所以排程后等 writer 写完。自动保存路径不走这里，永远不阻塞渲染线程。
static bool SaveOverlayConfigBlocking() {
    const uint64_t target = titan::codv::GetOverlayConfigVersion();
    titan::codv::SaveOverlayConfigSnapshot();
    titan::codv::WaitForOverlayConfigSaveFlush();
    return titan::codv::GetOverlayConfigSavedVersion() >= target;
}

static void SaveCurrentOverlayConfigNow() {
    CheatConfig snapshot = titan::codv::GetOverlayConfigSnapshot();
    CommitOverlayConfig(snapshot, false);
    const bool ok = SaveOverlayConfigBlocking();
    if (ok) {
        ClearPendingOverlayConfigSave();
    }
    ShowConfigNotice(ok, "配置已保存", "配置保存失败");
}

static void RequestTitanOverlayExit(bool* main_thread_flag,
                                    const TitanMenuState* state = nullptr);

enum class CalibrationKind {
    None = 0,
    TouchPoint,
    FirePosition,
};

static CalibrationKind g_calibration_kind = CalibrationKind::None;
static bool g_touch_point_calibrating = false;
static bool g_touch_point_dragging = false;
static bool g_touch_point_dirty = false;
static uint64_t g_touch_zone_preview_until_ms = 0;
static constexpr const char* kTitanIdentityJsonPath = "/data/adb/WBC/wbc_config.json";
static constexpr const char* kTitanIdentityAvatarPath = "/data/user/0/com.wbc.kernel/files/loader_identity_avatar.png";

struct LocalQqProfile {
    bool scanned = false;
    std::string uin;
    std::string avatar_path;
    TextureInfo avatar{};
};

static LocalQqProfile g_local_qq;

static bool IsTextureValid(const TextureInfo& tex) {
    return tex.DS != 0 && tex.w > 0 && tex.h > 0;
}

static bool LoadTextureOnce(TextureInfo& tex, const void* data, int len) {
    if (IsTextureValid(tex)) {
        return true;
    }
    if (!graphics || !data || len <= 0) {
        return false;
    }
    tex = graphics->LoadTextureFromMemory(const_cast<void*>(data), len);
    return IsTextureValid(tex);
}

static bool EnsurePreviewImageLoaded() {
    return LoadTextureOnce(::Preview_image,
                           picture_preview_PNG_H,
                           (int)sizeof(picture_preview_PNG_H));
}

static bool EnsureHeroSageImageLoaded() {
    return LoadTextureOnce(::Hero_Sage_image,
                           picture_hero_sage_PNG_H,
                           (int)sizeof(picture_hero_sage_PNG_H));
}

static bool EnsureAboutAvatarImageLoaded() {
    return LoadTextureOnce(::AboutAvatar_image,
                           picture_titan_about_avatar_PNG_H,
                           (int)sizeof(picture_titan_about_avatar_PNG_H));
}

static bool EnsureLauncherImageLoaded() {
    return LoadTextureOnce(::Launcher_image,
                           picture_launcher_PNG_H,
                           static_cast<int>(picture_launcher_PNG_H_len));
}

static void ResetRendererUiCaches(bool rescan_profile) {
    ::Preview_image = {};
    ::Hero_Sage_image = {};
    ::AboutAvatar_image = {};
    ::Launcher_image = {};
    ::zh_font = nullptr;
    ::icon_font_0 = nullptr;
    ::icon_font_1 = nullptr;
    ::icon_font_2 = nullptr;
    ::codv::spike::IconFont = nullptr;
    ::g_window = nullptr;
    g_local_qq.avatar = {};
    if (rescan_profile) {
        g_local_qq.scanned = false;
    }
    titan::codv::EspAssetManager::instance().InvalidateRendererAssets();
}

static bool QqPathExists(const std::string& path, bool* is_dir = nullptr) {
    struct stat st {};
    if (stat(path.c_str(), &st) != 0) return false;
    if (is_dir) *is_dir = S_ISDIR(st.st_mode);
    return true;
}

static std::string TrimAscii(const std::string& text) {
    size_t start = 0;
    while (start < text.size() && static_cast<unsigned char>(text[start]) <= 0x20) ++start;
    size_t end = text.size();
    while (end > start && static_cast<unsigned char>(text[end - 1]) <= 0x20) --end;
    return text.substr(start, end - start);
}

static std::string ExtractJsonStringValue(const std::string& json, const char* key) {
    if (!key || !key[0]) return {};
    const std::string needle = std::string("\"") + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return {};
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return {};
    pos = json.find('"', pos + 1);
    if (pos == std::string::npos) return {};
    ++pos;
    std::string out;
    bool escape = false;
    while (pos < json.size()) {
        const char c = json[pos++];
        if (escape) {
            switch (c) {
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case '\\':
                case '"':
                case '/': out.push_back(c); break;
                default: out.push_back(c); break;
            }
            escape = false;
            continue;
        }
        if (c == '\\') {
            escape = true;
            continue;
        }
        if (c == '"') break;
        out.push_back(c);
    }
    return TrimAscii(out);
}

static bool TryLoadFixedIdentity(LocalQqProfile& profile, const char* json_path, const char* avatar_path) {
    FILE* fp = std::fopen(json_path, "rb");
    if (!fp) return false;
    std::string json;
    char buf[1024];
    while (true) {
        const size_t n = std::fread(buf, 1, sizeof(buf), fp);
        if (n > 0) json.append(buf, n);
        if (n < sizeof(buf)) break;
    }
    std::fclose(fp);

    std::string name = ExtractJsonStringValue(json, "name");
    std::string selected_source_path = ExtractJsonStringValue(json, "selected_source_path");
    std::string uin = ExtractJsonStringValue(json, "uin");
    if (uin.empty()) uin = ExtractJsonStringValue(json, "qq");
    if (uin.empty()) uin = ExtractJsonStringValue(json, "account");

    if (!name.empty()) profile.uin = name;
    else if (!uin.empty()) profile.uin = uin;
    else if (!selected_source_path.empty()) profile.uin = selected_source_path;

    if (QqPathExists(avatar_path)) {
        profile.avatar_path = avatar_path;
        if (graphics) {
            TextureInfo tex = graphics->LoadTextureFromFile(avatar_path);
            if (tex.DS && tex.w > 0 && tex.h > 0) {
                profile.avatar = tex;
            }
        }
    }

    return !profile.uin.empty() || !profile.avatar_path.empty() || !name.empty();
}

static void LoadLocalQqProfileIfNeeded() {
    if (g_local_qq.scanned || !graphics) return;
    g_local_qq.scanned = true;

    TryLoadFixedIdentity(g_local_qq, kTitanIdentityJsonPath, kTitanIdentityAvatarPath);
}

bool M_Android_LoadFont(float SizePixels) {
    ImGuiIO &io = ImGui::GetIO();
    (void)SizePixels;

	static const ImWchar icons_ranges[] = {ICON_MIN_FA, ICON_MAX_FA, 0};
    ImFontConfig icons_config;
    icons_config.MergeMode = true;
    icons_config.PixelSnapH = true;
    icons_config.OversampleH = 3;
    icons_config.OversampleV = 3;
    icons_config.SizePixels = kReferenceIconFontSize;
	::icon_font_0 = io.Fonts->AddFontFromMemoryCompressedTTF((const void *)&font_awesome_brands_compressed_data, sizeof(font_awesome_brands_compressed_data), 0.0f, &icons_config, icons_ranges);
	::icon_font_1 = io.Fonts->AddFontFromMemoryCompressedTTF((const void *)&font_awesome_regular_compressed_data, sizeof(font_awesome_regular_compressed_data), 0.0f, &icons_config, icons_ranges);
	::icon_font_2 = io.Fonts->AddFontFromMemoryCompressedTTF((const void *)&font_awesome_solid_compressed_data, sizeof(font_awesome_solid_compressed_data), 0.0f, &icons_config, icons_ranges);
    if (::zh_font) {
        io.FontDefault = ::zh_font;
    } else {
        ::zh_font = io.Fonts->AddFontDefaultVector();
        io.FontDefault = ::zh_font;
    }
    static const ImWchar spike_range[] = {0xf901, 0xf901, 0};
    ImFontConfig spike_font_config;
    spike_font_config.FontDataOwnedByAtlas = false;
    ::codv::spike::IconFont = io.Fonts->AddFontFromMemoryTTF(
        const_cast<unsigned char*>(kFuzzSpikeIconFont), sizeof(kFuzzSpikeIconFont),
        44.f, &spike_font_config, spike_range);
    return zh_font != nullptr;
}
void init_My_drawdata() {
    SetOverlaySurfaceResetCachesCallback(ResetRendererUiCaches);
    ResetRendererUiCaches(false);
    ImGui::StyleColorsDark();
    ImGui::My_Android_LoadSystemFont(kReferenceMainFontSize);
    ::zh_font = ImGui::SystemFont;
    M_Android_LoadFont(kReferenceMainFontSize); // 加载字体和图标
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(3.0f);
    style.CircleTessellationMaxError = ImMax(style.CircleTessellationMaxError, 0.85f);
    style.CurveTessellationTol = ImMax(style.CurveTessellationTol, 1.85f);
}

static bool FooterIconButton(const char* id, const char* icon, float size,
                             float scale, bool emphasize = false) {
    const ImVec2 anchor = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(size, size), kTouchPressFlags);
    const bool hovered = ImGui::IsItemHovered();
    const bool active  = ImGui::IsItemActive();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 mn = anchor;
    const ImVec2 mx(anchor.x + size, anchor.y + size);
    // 顶栏六颗工具键共用同一配方。此前四颗裸图标挨着两颗方键，是最明显的拼接感。
    (void)icon;
    const ImVec2 center((mn.x+mx.x)*0.5f,(mn.y+mx.y)*0.5f);
    const float shell_r=size*0.43f;
    dl->AddCircleFilled(center,shell_r,ColorU32(active ? UI::T.accent_soft :
                        (hovered ? UI::T.hover_soft : UI::T.surface_alt),0.96f),24);
    dl->AddCircle(center,shell_r,ColorU32(active ? UI::T.accent : UI::T.membrane,
                  active ? 0.72f : 0.22f),24,ImMax(1.0f,scale));
    const ImU32 col = (hovered || active || emphasize)
        ? ColorU32(UI::T.accent, 0.95f)
        : ColorU32(UI::T.muted, 0.85f);
    UI::CellGlyph glyph=UI::CellGlyphCore;
    if (id && std::strstr(id,"save")) glyph=UI::CellGlyphSave;
    else if (id && std::strstr(id,"cfg")) glyph=UI::CellGlyphLibrary;
    else if (id && std::strstr(id,"palette")) glyph=UI::CellGlyphPalette;
    UI::DrawCellGlyph(dl,center,size*0.45f,glyph,col,
                      static_cast<float>(ImGui::GetTime()),1.0f);
    return clicked;
}

static ImVec2 CalcTitanBrandSize(float font_size) {
    ImFont* font = ImGui::GetFont();
    if (!font) return ImVec2(0.0f, 0.0f);
    constexpr const char* kBrandTitle = "WBC CORE";
    constexpr const char* kBrandSub = "CELLULAR";
    const float icon_size = font_size * 1.34f;
    const float gap = font_size * 0.34f;
    const float title_size = font_size * 0.76f;
    const float sub_size = font_size * 0.43f;
    const ImVec2 title = CalcStaticTextSizeCached(font, title_size, kBrandTitle);
    const ImVec2 sub = CalcStaticTextSizeCached(font, sub_size, kBrandSub);
    return ImVec2(icon_size + gap + ImMax(title.x, sub.x), icon_size);
}

static void DrawTitanBrand(ImDrawList* dl, ImVec2 pos, float font_size, float alpha = 1.0f) {
    if (!dl) return;
    ImFont* font = ImGui::GetFont();
    if (!font) return;
    alpha = ImClamp(alpha, 0.0f, 1.0f);
    if (alpha <= 0.01f) return;

    constexpr const char* kBrandTitle = "WBC CORE";
    constexpr const char* kBrandSub = "CELLULAR";
    const float icon_size = font_size * 1.34f;
    const float gap = font_size * 0.34f;
    const float title_size = font_size * 0.76f;
    const float sub_size = font_size * 0.43f;
    const float rounding = icon_size * 0.28f;
    const float stroke = ImMax(1.0f, font_size * 0.045f);
    const ImVec2 icon_min = pos;
    const ImVec2 icon_max(pos.x + icon_size, pos.y + icon_size);
    const ImVec2 center((icon_min.x + icon_max.x) * 0.5f,
                        (icon_min.y + icon_max.y) * 0.5f);

    // The membrane frame and connector make the launcher artwork part of the header mark.
    dl->AddRectFilled(ImVec2(icon_min.x - stroke * 2.0f, icon_min.y - stroke * 2.0f),
                      ImVec2(icon_max.x + stroke * 2.0f, icon_max.y + stroke * 2.0f),
                      ColorU32(UI::T.accent_soft, alpha * 0.42f), rounding + stroke * 2.0f);
    const bool launcher_ready = EnsureLauncherImageLoaded();
    if (launcher_ready) {
        dl->AddImageRounded((ImTextureID)::Launcher_image.DS,
                            icon_min, icon_max,
                            ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f),
                            IM_COL32(255, 255, 255, (int)(255.0f * alpha)), rounding);
    } else {
        dl->AddRectFilled(icon_min, icon_max,
                          ColorU32(UI::T.accent, alpha * 0.92f), rounding);
        UI::DrawCellGlyph(dl, center, icon_size * 0.70f, UI::CellGlyphCore,
                          ColorU32(UI::T.nucleus, alpha * 0.96f),
                          static_cast<float>(ImGui::GetTime()));
    }
    dl->AddRect(icon_min, icon_max, ColorU32(UI::T.membrane, alpha * 0.92f),
                rounding, 0, stroke);

    const float text_x = icon_max.x + gap;
    const ImVec2 title_text = CalcStaticTextSizeCached(font, title_size, kBrandTitle);
    const ImVec2 sub_text = CalcStaticTextSizeCached(font, sub_size, kBrandSub);
    const float text_stack_h = title_text.y + sub_text.y + font_size * 0.07f;
    const float text_y = pos.y + (icon_size - text_stack_h) * 0.5f;
    const float connector_end = text_x - font_size * 0.10f;
    dl->AddLine(ImVec2(icon_max.x - stroke, center.y),
                ImVec2(connector_end, center.y),
                ColorU32(UI::T.membrane, alpha * 0.72f), stroke);
    dl->AddCircleFilled(ImVec2(connector_end, center.y), stroke * 1.35f,
                        ColorU32(UI::T.accent, alpha * 0.94f), 12);
    dl->AddText(font, title_size, SnapText(ImVec2(text_x, text_y)),
                ColorU32(UI::T.accent, alpha * 0.98f), kBrandTitle);
    dl->AddText(font, sub_size,
                SnapText(ImVec2(text_x, text_y + title_text.y + font_size * 0.07f)),
                ColorU32(UI::T.muted, alpha * 0.86f), kBrandSub);
}

static void DrawImageContain(ImTextureID tex,
                             int tex_w,
                             int tex_h,
                             ImVec2 avail,
                             ImVec2* out_screen_min = nullptr,
                             ImVec2* out_screen_max = nullptr) {
    if (!tex || tex_w <= 0 || tex_h <= 0 || avail.x <= 1.0f || avail.y <= 1.0f) {
        if (out_screen_min) *out_screen_min = ImVec2(0.0f, 0.0f);
        if (out_screen_max) *out_screen_max = ImVec2(0.0f, 0.0f);
        return;
    }

    const float scale = ImMin(avail.x / (float)tex_w, avail.y / (float)tex_h);
    const ImVec2 draw_size(ImMax(1.0f, tex_w * scale), ImMax(1.0f, tex_h * scale));
    const float offset_x = ImMax(0.0f, (avail.x - draw_size.x) * 0.5f);
    const float offset_y = ImMax(0.0f, (avail.y - draw_size.y) * 0.5f);
    if (offset_x > 0.0f) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset_x);
    if (offset_y > 0.0f) UI::Spacer(offset_y);

    ImGui::Image(tex, draw_size, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f));
    if (out_screen_min) *out_screen_min = ImGui::GetItemRectMin();
    if (out_screen_max) *out_screen_max = ImGui::GetItemRectMax();
}

static void ComputeCircularAvatarUv(int tex_w,
                                    int tex_h,
                                    float zoom,
                                    ImVec2* out_uv_min,
                                    ImVec2* out_uv_max) {
    ImVec2 uv_min(0.0f, 0.0f);
    ImVec2 uv_max(1.0f, 1.0f);
    if (tex_w > 0 && tex_h > 0) {
        const float src_aspect = (float)tex_w / (float)tex_h;
        if (src_aspect > 1.0f) {
            const float pad = (1.0f - 1.0f / src_aspect) * 0.5f;
            uv_min.x = pad;
            uv_max.x = 1.0f - pad;
        } else if (src_aspect < 1.0f) {
            const float pad = (1.0f - src_aspect) * 0.5f;
            uv_min.y = pad;
            uv_max.y = 1.0f - pad;
        }
        zoom = ImMax(1.0f, zoom);
        if (zoom > 1.0f) {
            const ImVec2 center((uv_min.x + uv_max.x) * 0.5f, (uv_min.y + uv_max.y) * 0.5f);
            const ImVec2 span((uv_max.x - uv_min.x) / zoom, (uv_max.y - uv_min.y) / zoom);
            uv_min = ImVec2(center.x - span.x * 0.5f, center.y - span.y * 0.5f);
            uv_max = ImVec2(center.x + span.x * 0.5f, center.y + span.y * 0.5f);
        }
    }
    if (out_uv_min) *out_uv_min = uv_min;
    if (out_uv_max) *out_uv_max = uv_max;
}

static void DrawCircularAvatar(ImTextureID tex,
                               int tex_w,
                               int tex_h,
                               ImVec2 size,
                               float zoom,
                               ImU32 border_col = 0,
                               float border_thickness = 0.0f) {
    if (!tex || size.x <= 1.0f || size.y <= 1.0f) return;
    ImVec2 uv_min(0.0f, 0.0f);
    ImVec2 uv_max(1.0f, 1.0f);
    ComputeCircularAvatarUv(tex_w, tex_h, zoom, &uv_min, &uv_max);

    ImVec2 p_min = ImGui::GetCursorScreenPos();
    ImVec2 p_max(p_min.x + size.x, p_min.y + size.y);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float radius = ImMin(size.x, size.y) * 0.5f;
    dl->AddImageRounded(tex, p_min, p_max, uv_min, uv_max, IM_COL32_WHITE, radius);
    if ((border_col & IM_COL32_A_MASK) != 0 && border_thickness > 0.0f) {
        dl->AddCircle(ImVec2((p_min.x + p_max.x) * 0.5f, (p_min.y + p_max.y) * 0.5f),
                      radius - border_thickness * 0.5f,
                      border_col,
                      48,
                      border_thickness);
    }
    ImGui::Dummy(size);
}

static ImVec2 PreviewPoint(const ImVec2& img_min, const ImVec2& img_sz, float fx, float fy) {
    return ImVec2(img_min.x + fx * img_sz.x,
                  img_min.y + fy * img_sz.y);
}

struct TitanMenuState {
    int module = 0;
    int page = 0;
    bool auto_save = true;
    // The ESP preview is a permanent companion window. Keep the legacy
    // preference field pinned on so older configuration files cannot hide it.
    bool side_panel_open = true;
    // 默认整体放大(区间 80~160)。手机上 100% 偏小;窗口真实尺寸另有
    // CalcOverlayMetrics 里的 fit 兜底,放不下会自动收,不会溢出屏幕。
    float menu_scale = 130.0f;
};

static void DrawPreviewPanel(TitanMenuState& state,
                             const ImVec2& content_size,
                             const ImVec2& card_min,
                             const ImVec2& card_size);
static void DrawPreviewEspDemoIfNeeded(const TitanMenuState& state);
static void DrawPersistentPreviewWindow(TitanMenuState& state,
                                        const ImVec2& pos,
                                        const ImVec2& size,
                                        float layout_scale,
                                        float alpha);

static TitanMenuState& GetTitanMenuState() {
    static TitanMenuState s;
    return s;
}

static constexpr const char* kUiPrefsPath = "/data/adb/WBC/wbc_config.json";

static void LoadUiPrefs(TitanMenuState& state) {
    std::string json;
    titan::codv::LoadTextFile(kUiPrefsPath, json);
    if (json.empty()) {
        return;
    }
    float dpi = titan::codv::ReadFloatConfig(json, "ui.DpiMult", -1.0f);
    if (dpi <= 0.0f) {
        const float menu_scale = titan::codv::ReadFloatConfig(json, "ui.menuScale", state.menu_scale);
        dpi = menu_scale > 2.0f ? menu_scale / 100.0f : menu_scale;
    }
    state.menu_scale = ImClamp(dpi * 100.0f, 80.0f, 160.0f);
    state.module = std::max(0, titan::codv::ReadIntConfig(json, "ui.LastModule", state.module));
    state.page = std::max(0, titan::codv::ReadIntConfig(json, "ui.LastPage", state.page));
    // Migrate the old four-page visual module into the new two-page layout:
    // old world/style pages are now part of overview; old roster becomes page 1.
    if (state.module == 0) {
        state.page = state.page >= 3 ? 1 : 0;
    }
    state.auto_save = titan::codv::ReadBoolConfig(json, "ui.AutoSave", state.auto_save);
    state.side_panel_open = true;
}

static void SaveUiPrefs(const TitanMenuState& state) {
    const float dpi = ImClamp(state.menu_scale, 80.0f, 160.0f) / 100.0f;
    char buf[768];
    std::snprintf(buf, sizeof(buf),
                  "{\n"
                  "  \"schemaVersion\": 1,\n"
                  "  \"DpiMult\": %.4f,\n"
                  "  \"menuScale\": %.2f,\n"
                  "  \"LastModule\": %d,\n"
                  "  \"LastPage\": %d,\n"
                  "  \"AutoSave\": %s,\n"
                  "  \"SidePanelOpen\": %s\n"
                  "}\n",
                  dpi,
                  dpi * 100.0f,
                  state.module,
                  state.page,
                  state.auto_save ? "true" : "false",
                  state.side_panel_open ? "true" : "false");
    const std::string ui_object(buf);
    if (!titan::codv::UpdateRuntimeConfigTopLevelObject("ui", ui_object)) {
        std::fprintf(stderr, "[TitanConfig] failed to persist ui preferences atomically\n");
    }
}

static void RequestTitanOverlayExit(bool* main_thread_flag, const TitanMenuState* state) {
    FlushPendingOverlayConfigSave(true);
    if (state) {
        SaveUiPrefs(*state);
    }
    g_menu_visible.store(false);
    g_app_running.store(false);
    if (main_thread_flag) {
        *main_thread_flag = false;
    }
    ImGui::ClearActiveID();
}

static void EnsureUiPrefsLoaded() {
    static bool loaded = false;
    if (loaded) return;
    loaded = true;
    LoadUiPrefs(GetTitanMenuState());
}

static bool s_prefs_dirty = false;
static double s_prefs_dirty_since = 0.0;

static void MaybePersistUiPrefs(const TitanMenuState& state) {
    if (!state.auto_save) return;
    if (s_prefs_dirty && (ImGui::GetTime() - s_prefs_dirty_since) >= 0.5) {
        SaveUiPrefs(state);
        s_prefs_dirty = false;
    }
    static int last_module = -1;
    static int last_page = -1;
    static float last_scale = -1.0f;
    static bool last_side_panel_open = false;
    static bool side_panel_seen = false;
    if (last_module == state.module &&
        last_page == state.page &&
        std::fabs(last_scale - state.menu_scale) < 0.01f &&
        side_panel_seen && last_side_panel_open == state.side_panel_open) {
        return;
    }
    last_module = state.module;
    last_page = state.page;
    last_scale = state.menu_scale;
    last_side_panel_open = state.side_panel_open;
    side_panel_seen = true;

    s_prefs_dirty = true;
    s_prefs_dirty_since = ImGui::GetTime();
}

static void ApplyTitanTheme() {
    static bool s_theme_applied = false;
    if (s_theme_applied) {
        return;
    }
    UI::T = UI::Theme();
    UI::RefreshColorCache();
    s_theme_applied = true;
}

static float TouchPortraitW(float screen_w, float screen_h) {
    return ImMax(1.0f, ImMin(screen_w, screen_h));
}

static float TouchPortraitH(float screen_w, float screen_h) {
    return ImMax(1.0f, ImMax(screen_w, screen_h));
}

static void ClampTouchPointSafeArea(float portrait_w, float portrait_h, float& x, float& y) {
    constexpr float kSafeMargin = 80.0f;
    if (portrait_w > kSafeMargin * 2.0f) {
        x = ImClamp(x, kSafeMargin, portrait_w - kSafeMargin);
    }
    if (portrait_h > kSafeMargin * 2.0f) {
        y = ImClamp(y, kSafeMargin, portrait_h - kSafeMargin);
    }
}

static ImVec2 TouchPortraitToLandscape(float touch_x,
                                       float touch_y,
                                       float screen_w,
                                       float screen_h,
                                       bool safe_touch_point = false) {
    const float portrait_w = TouchPortraitW(screen_w, screen_h);
    const float portrait_h = TouchPortraitH(screen_w, screen_h);
    float px = titan::codv::NormalizeTouchPortraitCoord(touch_x, portrait_w, 3000.0f);
    float py = titan::codv::NormalizeTouchPortraitCoord(touch_y, portrait_h, 4000.0f);
    if (safe_touch_point) {
        ClampTouchPointSafeArea(portrait_w, portrait_h, px, py);
    }
    const My_Vector2 out = TouchTransform::PortraitToDisplay(
        {px, py},
        TouchTransform::MakeScreenSize({screen_w, screen_h}),
        static_cast<int>(::displayInfo.orientation));
    return ImVec2(out.x, out.y);
}

static void LandscapeToTouchPortrait(const ImVec2& p,
                                     float screen_w,
                                     float screen_h,
                                     float& out_x,
                                     float& out_y,
                                     bool safe_touch_point = false) {
    const float portrait_w = TouchPortraitW(screen_w, screen_h);
    const float portrait_h = TouchPortraitH(screen_w, screen_h);
    const My_Vector2 out = TouchTransform::DisplayToPortrait(
        {p.x, p.y},
        TouchTransform::MakeScreenSize({screen_w, screen_h}),
        static_cast<int>(::displayInfo.orientation));
    out_x = ImClamp(out.x, 0.0f, ImMax(1.0f, portrait_w - 1.0f));
    out_y = ImClamp(out.y, 0.0f, ImMax(1.0f, portrait_h - 1.0f));
    if (safe_touch_point) {
        ClampTouchPointSafeArea(portrait_w, portrait_h, out_x, out_y);
    }
}

static void StopTouchPointCalibration(bool save_dirty) {
    if (save_dirty && g_touch_point_dirty) {
        if (!SaveOverlayConfigBlocking()) {
            ShowConfigNotice(false, "配置已保存", "配置保存失败");
        }
    }
    g_calibration_kind = CalibrationKind::None;
    g_touch_point_calibrating = false;
    g_touch_point_dragging = false;
    g_touch_point_dirty = false;
    g_menu_visible.store(true);
}

static void StartTouchPointCalibration(CalibrationKind kind) {
    g_calibration_kind = kind;
    g_touch_point_calibrating = true;
    g_touch_point_dragging = false;
    g_touch_point_dirty = false;
    g_menu_visible.store(false);
}

static void DrawTouchPointCalibrationOverlay(float screen_w, float screen_h, float ui_scale) {
    if (!g_touch_point_calibrating || screen_w <= 0.0f || screen_h <= 0.0f) return;

    CheatConfig cfg = titan::codv::GetOverlayConfigSnapshot();
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImGuiIO& io = ImGui::GetIO();
    const ImVec2 mouse = io.MousePos;
    float *fld_x = nullptr;
    float *fld_y = nullptr;
    const char *title = "校准触摸位置";
    const char *desc = "拖动标记到真实触摸位置，再完成校准";
    switch (g_calibration_kind) {
        case CalibrationKind::TouchPoint:
            fld_x = &cfg.touch.touch_x; fld_y = &cfg.touch.touch_y;
            title = "校准触摸位置"; desc = "拖动标记到真实触摸位置";
            break;
        case CalibrationKind::FirePosition:
            fld_x = &cfg.trigger.fire_x; fld_y = &cfg.trigger.fire_y;
            title = "校准开火位置"; desc = "拖动标记到游戏开火按键中心";
            break;
        default:
            fld_x = &cfg.touch.touch_x; fld_y = &cfg.touch.touch_y;
            break;
    }
    const bool clamp_touch_point = g_calibration_kind == CalibrationKind::TouchPoint;
    ImVec2 c = TouchPortraitToLandscape(*fld_x, *fld_y, screen_w, screen_h, clamp_touch_point);
    const float r = 34.0f * ui_scale;
    const float hit_r = ImMax(62.0f * ui_scale, r + 24.0f * ui_scale);

    const float done_w = 168.0f * ui_scale;
    const float done_h = 46.0f * ui_scale;
    const ImVec2 done_min((screen_w - done_w) * 0.5f, screen_h - done_h - 70.0f * ui_scale);
    const ImVec2 done_max(done_min.x + done_w, done_min.y + done_h);
    const bool done_hover = mouse.x >= done_min.x && mouse.x <= done_max.x &&
                            mouse.y >= done_min.y && mouse.y <= done_max.y;

    if (done_hover && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        StopTouchPointCalibration(true);
        return;
    }

    const float dx = mouse.x - c.x;
    const float dy = mouse.y - c.y;
    const bool near = (dx * dx + dy * dy) <= hit_r * hit_r;
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !done_hover) {
        if (near) {
            g_touch_point_dragging = true;
        } else {
            float nx = 0.0f;
            float ny = 0.0f;
            LandscapeToTouchPortrait(mouse, screen_w, screen_h, nx, ny, clamp_touch_point);
            *fld_x = nx;
            *fld_y = ny;
            CommitOverlayConfig(cfg, false);
            g_touch_point_dirty = true;
            c = TouchPortraitToLandscape(nx, ny, screen_w, screen_h, clamp_touch_point);
            g_touch_point_dragging = false;
        }
    }
    if (g_touch_point_dragging && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        float nx = 0.0f;
        float ny = 0.0f;
        LandscapeToTouchPortrait(mouse, screen_w, screen_h, nx, ny, clamp_touch_point);
        *fld_x = nx;
        *fld_y = ny;
        CommitOverlayConfig(cfg, false);
        g_touch_point_dirty = true;
        c = TouchPortraitToLandscape(nx, ny, screen_w, screen_h, clamp_touch_point);
    }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        g_touch_point_dragging = false;
    }

    dl->AddRectFilled(ImVec2(0.0f, 0.0f), ImVec2(screen_w, screen_h), IM_COL32(0, 0, 0, 150));

    // 另一个注入点画成灰色虚影 + 标签。「调节触摸位置」和「调节开火点」写的是两份
    // 完全不同的坐标(前者 touch.touch_x/y = 自瞄/压枪的滑动落点，走 kAimTouchSlot;
    // 后者 trigger.fire_x/y = 扳机点击的开火键，走 kTriggerTouchSlot)，同屏对照
    // 才不会被当成同一个点反复来回调。
    {
        const bool tuning_fire = g_calibration_kind == CalibrationKind::FirePosition;
        const float other_x = tuning_fire ? cfg.touch.touch_x : cfg.trigger.fire_x;
        const float other_y = tuning_fire ? cfg.touch.touch_y : cfg.trigger.fire_y;
        const char* other_label = tuning_fire ? "触摸位置（另一处）" : "开火位置（另一处）";
        const ImVec2 o = TouchPortraitToLandscape(other_x, other_y, screen_w, screen_h, tuning_fire);
        const float other_r = r * 0.62f;
        const ImU32 ghost_col = IM_COL32(155, 172, 200, 165);
        dl->AddCircle(o, other_r, ghost_col, 48, 1.8f * ui_scale);
        const float om = other_r * 0.52f;
        dl->AddLine(ImVec2(o.x - om, o.y), ImVec2(o.x + om, o.y), ghost_col, 1.6f * ui_scale);
        dl->AddLine(ImVec2(o.x, o.y - om), ImVec2(o.x, o.y + om), ghost_col, 1.6f * ui_scale);
        const ImVec2 lsz = ImGui::CalcTextSize(other_label);
        const ImVec2 lpos(o.x - lsz.x * 0.5f, o.y + other_r + 6.0f * ui_scale);
        const float lpad = 5.0f * ui_scale;
        dl->AddRectFilled(ImVec2(lpos.x - lpad, lpos.y - lpad * 0.5f),
                          ImVec2(lpos.x + lsz.x + lpad, lpos.y + lsz.y + lpad * 0.5f),
                          IM_COL32(10, 14, 22, 175), 4.0f * ui_scale);
        dl->AddText(lpos, IM_COL32(185, 200, 224, 210), other_label);
    }

    const bool red_touch_style = g_calibration_kind == CalibrationKind::TouchPoint ||
                                 g_calibration_kind == CalibrationKind::FirePosition;
    const ImU32 fill_col = red_touch_style ? IM_COL32(220, 60, 90, 82) : IM_COL32(255, 178, 0, 48);
    const ImU32 edge_col = red_touch_style ? IM_COL32(255, 90, 130, 245) : IM_COL32(255, 178, 0, 245);
    const ImU32 text_col = red_touch_style ? IM_COL32(255, 150, 175, 250) : IM_COL32(255, 220, 120, 250);
    dl->AddCircleFilled(c, r, fill_col, 96);
    dl->AddCircle(c, r + 3.0f * ui_scale, IM_COL32(0, 0, 0, 170), 72, 4.0f * ui_scale);
    dl->AddCircle(c, r, edge_col, 72, 2.8f * ui_scale);
    dl->AddCircle(c, hit_r, near || g_touch_point_dragging ? IM_COL32(255, 255, 255, 78)
                                                          : IM_COL32(255, 255, 255, 26),
                  72, 1.2f * ui_scale);
    dl->AddCircleFilled(c, 6.0f * ui_scale, IM_COL32(255, 255, 255, 245), 24);

    char coord_buf[48];
    snprintf(coord_buf, sizeof(coord_buf), "%d x %d",
             static_cast<int>(*fld_x + 0.5f), static_cast<int>(*fld_y + 0.5f));
    const ImVec2 coord_sz = ImGui::CalcTextSize(coord_buf);
    const float coord_pad = 6.0f * ui_scale;
    const ImVec2 coord_pos(c.x - coord_sz.x * 0.5f, c.y + hit_r + 8.0f * ui_scale);
    dl->AddRectFilled(ImVec2(coord_pos.x - coord_pad, coord_pos.y - coord_pad * 0.5f),
                      ImVec2(coord_pos.x + coord_sz.x + coord_pad, coord_pos.y + coord_sz.y + coord_pad * 0.5f),
                      IM_COL32(10, 14, 22, 200), 5.0f * ui_scale);
    dl->AddText(coord_pos, text_col, coord_buf);

    const float panel_w = ImMin(screen_w * 0.54f, 640.0f * ui_scale);
    const float panel_h = 74.0f * ui_scale;
    const ImVec2 panel_min((screen_w - panel_w) * 0.5f, 96.0f * ui_scale);
    const ImVec2 panel_max(panel_min.x + panel_w, panel_min.y + panel_h);
    dl->AddRectFilled(panel_min, panel_max, IM_COL32(10, 14, 22, 210), 14.0f * ui_scale);
    dl->AddRect(panel_min, panel_max, IM_COL32(255, 255, 255, 72), 14.0f * ui_scale, 0, 1.2f * ui_scale);
    const ImVec2 title_sz = ImGui::CalcTextSize(title);
    const ImVec2 desc_sz = ImGui::CalcTextSize(desc);
    dl->AddText(ImVec2(panel_min.x + (panel_w - title_sz.x) * 0.5f, panel_min.y + 13.0f * ui_scale),
                IM_COL32(255, 255, 255, 248), title);
    dl->AddText(ImVec2(panel_min.x + (panel_w - desc_sz.x) * 0.5f, panel_min.y + 40.0f * ui_scale),
                IM_COL32(230, 236, 246, 230), desc);

    dl->AddRectFilled(done_min, done_max,
                      done_hover ? IM_COL32(255, 255, 255, 238) : IM_COL32(245, 248, 255, 218),
                      done_h * 0.5f);
    dl->AddRect(done_min, done_max, red_touch_style ? IM_COL32(255, 90, 130, 190)
                                                    : IM_COL32(255, 178, 0, 180),
                done_h * 0.5f, 0, 1.4f * ui_scale);
    const char* done = "完成校准";
    const ImVec2 done_sz = ImGui::CalcTextSize(done);
    dl->AddText(ImVec2(done_min.x + (done_w - done_sz.x) * 0.5f, done_min.y + (done_h - done_sz.y) * 0.5f),
                IM_COL32(20, 28, 42, 245), done);
}

static const char* kWeaponGroupsNav[] = {
    "手枪", "霰弹枪", "冲锋枪", "机枪", "正义戍卫", "步枪", "狙击枪", "大招"
};

static constexpr int kVisibleWeaponPageCount = IM_ARRAYSIZE(kWeaponGroupsNav);
static constexpr int kAimCorrectionPage = kVisibleWeaponPageCount;
static constexpr int kAimCurvePage = kVisibleWeaponPageCount + 1;
static constexpr int kAimModuleLastPage = kAimCurvePage;

static int VisibleWeaponPageToPrimaryGroup(int page) {
    switch (page) {
        case 0: return static_cast<int>(EWeaponAimGroup::Pistol);
        case 1: return static_cast<int>(EWeaponAimGroup::Shotgun);
        case 2: return static_cast<int>(EWeaponAimGroup::SMG);
        case 3: return static_cast<int>(EWeaponAimGroup::LMG);
        case 4: return static_cast<int>(EWeaponAimGroup::Justice);
        case 5: return static_cast<int>(EWeaponAimGroup::Rifle);
        case 6: return static_cast<int>(EWeaponAimGroup::Sniper);
        case 7: return static_cast<int>(EWeaponAimGroup::Other);
        default: return static_cast<int>(EWeaponAimGroup::Other);
    }
}

static int PrimaryGroupToVisibleWeaponPage(int group) {
    switch (static_cast<EWeaponAimGroup>(group)) {
        case EWeaponAimGroup::Pistol: return 0;
        case EWeaponAimGroup::Shotgun: return 1;
        case EWeaponAimGroup::SMG: return 2;
        case EWeaponAimGroup::LMG: return 3;
        case EWeaponAimGroup::Justice:
        case EWeaponAimGroup::Guardian: return 4;
        case EWeaponAimGroup::Rifle: return 5;
        case EWeaponAimGroup::Sniper: return 6;
        case EWeaponAimGroup::Other: return 7;
    }
    return 7;
}

static bool VisibleWeaponPageIsJusticeGuardian(int page) {
    return page == 4;
}

static void SyncJusticeGuardianAim(CheatConfig& cfg) {
    cfg.aim_weapon.groups[static_cast<size_t>(EWeaponAimGroup::Guardian)] =
        cfg.aim_weapon.groups[static_cast<size_t>(EWeaponAimGroup::Justice)];
    cfg.recoil_weapon.groups[static_cast<size_t>(EWeaponAimGroup::Guardian)] =
        cfg.recoil_weapon.groups[static_cast<size_t>(EWeaponAimGroup::Justice)];
}

static void SyncJusticeGuardianTrigger(CheatConfig& cfg) {
    cfg.trigger_weapon.groups[static_cast<size_t>(EWeaponAimGroup::Guardian)] =
        cfg.trigger_weapon.groups[static_cast<size_t>(EWeaponAimGroup::Justice)];
}

static const char* kWeaponScShortLabels[] = {
    "手枪", "蜂刺", "骇灵", "狂徒", "幻影",
    "獠犬", "战神", "奥丁", "鬼魅", "戍卫"
};

static constexpr int kAimCorrectionLeftSc[]  = {1, 2, 5, 4};
static constexpr int kAimCorrectionRightSc[] = {3, 6, 7, 9};

static const char* kAimCorrectionPresetLabels[] = {
    "极稳", "柔和", "均衡", "灵敏", "极快"
};

// 360°自瞄在参考实现里是两个彼此独立的输入,运行态取 global || per-group:
//   - 全局字节(ZEN g_cnmMode,菜单一颗按钮)对全部枪械生效;
//   - 每枪位(ZEN WeaponAimConfig+0x28 ShotgunFullCircle)只对那一把枪生效。
// 全局按钮只翻全局字节。以前它顺手把每枪位一起清零,于是"开一次全局 360"会抹掉
// 用户单独给某把枪配的 360°,而每枪页显示的又是合并值 → 看起来"所有枪都 360 且改不动"。

static float* WeaponScValueAt(WeaponSensCorrection& sc, int index) {
    switch (index) {
        case 0: return &sc.sc10103;
        case 1: return &sc.sc10201;
        case 2: return &sc.sc10202;
        case 3: return &sc.sc10401;
        case 4: return &sc.sc10403;
        case 5: return &sc.sc10404;
        case 6: return &sc.sc10601;
        case 7: return &sc.sc10602;
        case 8: return &sc.sc10105;
        case 9: return &sc.sc10402;
        default: return nullptr;
    }
}

static void ApplyAimCorrectionPreset(CheatConfig& cfg, int preset) {
    static constexpr float kGlobalMult[] = {0.65f, 0.85f, 1.00f, 1.25f, 1.55f};
    static constexpr int kGyroSensitivity[] = {135, 115, 100, 85, 70};
    static constexpr float kTouchAimSpeed[] = {16.0f, 25.0f, 34.0f, 42.0f, 50.0f};
    static constexpr float kTouchMaxStep[] = {10.0f, 14.0f, 22.0f, 34.0f, 48.0f};
    const int idx = std::clamp(preset, 0, static_cast<int>(IM_ARRAYSIZE(kGlobalMult)) - 1);
    cfg.aim_weapon.global_aim_mult = kGlobalMult[idx];
    cfg.aim_weapon.gyro_sensitivity = kGyroSensitivity[idx];
    cfg.touch.aim_speed = kTouchAimSpeed[idx];
    cfg.touch.max_step = kTouchMaxStep[idx];
}

static bool IsAimCorrectionPresetActive(const CheatConfig& cfg, int preset) {
    CheatConfig probe = cfg;
    ApplyAimCorrectionPreset(probe, preset);
    return std::abs(cfg.aim_weapon.global_aim_mult - probe.aim_weapon.global_aim_mult) < 0.01f &&
           cfg.aim_weapon.gyro_sensitivity == probe.aim_weapon.gyro_sensitivity &&
           std::abs(cfg.touch.aim_speed - probe.touch.aim_speed) < 0.01f &&
           std::abs(cfg.touch.max_step - probe.touch.max_step) < 0.01f;
}

static int TitanPageCountForModule(const TitanMenuState& state) {
    if (state.module == 1) {
        return kAimModuleLastPage + 1;
    }
    if (state.module == 2) {
        return kVisibleWeaponPageCount;
    }
    if (state.module == 4) {
        return 1;
    }
    static const int kPageCounts[] = {2, 0, 0, 3, 5};
    return kPageCounts[std::clamp(state.module, 0, 4)];
}

static const char* TitanPageNameForModule(const TitanMenuState& state, int index) {
    if (state.module == 1) {
        if (index >= 0 && index < kVisibleWeaponPageCount) return kWeaponGroupsNav[index];
        if (index == kAimCorrectionPage) return "自瞄校准";
        if (index == kAimCurvePage) return "贝塞尔曲线";
        return "";
    }
    if (state.module == 2) {
        if (index >= 0 && index < kVisibleWeaponPageCount) return kWeaponGroupsNav[index];
        return "";
    }
    static const char* kPageNames[][6] = {
        {"综合绘制", "玩家列表", "", "", "", ""},
        {"", "", "", "", "", ""},
        {"", "", "", "", "", ""},
        {"网页雷达", "防闪设置", "显示调节", "", "", ""},
        {"辅助设置", "", "", "", "", ""}
    };
    if (state.module < 0 || state.module > 4 || index < 0 || index >= 6) return "";
    return kPageNames[state.module][index];
}

// 左侧 Workbench rail：父级模块控制展开状态，子页在父项下方纵向展开。
/* Hallmark · genre: atmospheric · macrostructure: Workbench
 * nav: N3 side rail adapted for an app shell · tone: technical
 * anchor hue: blue · designed-as-app · studied: yes
 * pre-emit critique: P5 H5 E5 S5 R5 V5
 */
static void DrawWorkbenchNavigation(TitanMenuState& state,
                                    const OverlayMetrics& m,
                                    const ImVec2& origin,
                                    const ImVec2& size,
                                    const char* const module_names[5],
                                    const char* const module_icons[5],
                                    int module_page_memory[5]) {
    if (size.x < 80.0f || size.y < 80.0f) return;

    state.module = std::clamp(state.module, 0, 4);
    const int current_count = TitanPageCountForModule(state);
    state.page = std::clamp(state.page, 0, ImMax(0, current_count - 1));

    // One accordion owns the rail. A different group is never allowed to
    // expand until the current group has completely folded away, which keeps
    // the rows below it stable and removes the scrollbar snap seen on device.
    static bool initialized = false;
    static int expanded_module = 0;
    static int requested_module = 0;
    static float accordion_t = 1.0f;
    static bool accordion_opening = true;

    // Content changes use a real two-phase transition: fade the old page out,
    // swap only at zero opacity, then settle the new page into place.
    static bool page_transition_active = false;
    static bool page_transition_swapped = true;
    static float page_transition_elapsed = 0.0f;
    static int pending_module = 0;
    static int pending_page = 0;

    if (!initialized) {
        initialized = true;
        expanded_module = state.module;
        requested_module = state.module;
        pending_module = state.module;
        pending_page = state.page;
    }

    const float dt = UI::FrameDeltaTime();
    const float unit = m.unit;
    constexpr float kCollapseDuration = 0.20f;
    constexpr float kExpandDuration = 0.28f;
    constexpr float kPageFadeOut = 0.10f;
    constexpr float kPageFadeIn = 0.18f;

    if (requested_module >= 0 && requested_module == expanded_module) {
        accordion_opening = true;
        accordion_t = ImMin(1.0f, accordion_t + dt / kExpandDuration);
    } else if (expanded_module >= 0) {
        accordion_opening = false;
        accordion_t = ImMax(0.0f, accordion_t - dt / kCollapseDuration);
        if (accordion_t <= 0.0001f) {
            expanded_module = requested_module;
            accordion_t = 0.0f;
            accordion_opening = expanded_module >= 0;
        }
    } else {
        accordion_t = 0.0f;
        if (requested_module >= 0) {
            expanded_module = requested_module;
            accordion_opening = true;
        }
    }

    if (page_transition_active) {
        page_transition_elapsed += dt;
        if (!page_transition_swapped && page_transition_elapsed >= kPageFadeOut) {
            module_page_memory[state.module] = state.page;
            state.module = std::clamp(pending_module, 0, 4);
            TitanMenuState probe = state;
            const int count = TitanPageCountForModule(probe);
            state.page = std::clamp(pending_page, 0, ImMax(0, count - 1));
            module_page_memory[state.module] = state.page;
            page_transition_swapped = true;
        }
        if (page_transition_elapsed >= kPageFadeOut + kPageFadeIn) {
            page_transition_active = false;
            page_transition_swapped = true;
            page_transition_elapsed = kPageFadeOut + kPageFadeIn;
        }
    }

    auto request_page = [&](int target_module, int target_page) {
        TitanMenuState probe = state;
        probe.module = std::clamp(target_module, 0, 4);
        const int count = TitanPageCountForModule(probe);
        target_page = std::clamp(target_page, 0, ImMax(0, count - 1));
        if (!page_transition_active &&
            state.module == probe.module && state.page == target_page) {
            return;
        }
        pending_module = probe.module;
        pending_page = target_page;
        if (page_transition_active && !page_transition_swapped) {
            return;
        }
        page_transition_active = true;
        page_transition_swapped = false;
        page_transition_elapsed = 0.0f;
    };

    if (!page_transition_active) {
        g_subtab_page_alpha = 1.0f;
        g_subtab_page_offset = 0.0f;
    } else if (!page_transition_swapped) {
        const float q = ImClamp(page_transition_elapsed / kPageFadeOut, 0.0f, 1.0f);
        const float eased = q * q;
        g_subtab_page_alpha = 1.0f - eased;
        g_subtab_page_offset = -3.0f * unit * eased;
    } else {
        const float q = ImClamp((page_transition_elapsed - kPageFadeOut) /
                                kPageFadeIn, 0.0f, 1.0f);
        const float inv = 1.0f - q;
        const float eased = 1.0f - inv * inv * inv;
        g_subtab_page_alpha = eased;
        g_subtab_page_offset = (1.0f - eased) * 7.0f * unit;
    }

    int max_page_count = 0;
    for (int module = 0; module < 5; ++module) {
        TitanMenuState probe = state;
        probe.module = module;
        max_page_count = ImMax(max_page_count, TitanPageCountForModule(probe));
    }

    const float base_parent_h = ImMax(46.0f * unit, 44.0f);
    const float base_child_h = ImMax(35.0f * unit, 34.0f);
    const float group_gap = 3.0f * unit;
    const float nominal_h = base_parent_h * 5.0f +
                            base_child_h * static_cast<float>(max_page_count) +
                            group_gap * 4.0f + 16.0f * unit;
    const float vertical_fit = nominal_h > 1.0f
        ? ImMin(1.0f, ImMax(0.68f, size.y / nominal_h))
        : 1.0f;
    const float parent_h = ImMax(36.0f, base_parent_h * vertical_fit);
    const float child_h = ImMax(28.0f, base_child_h * vertical_fit);
    const float parent_pad_x = 14.0f * unit;
    const float child_pad_x = 43.0f * unit;

    const int selected_module = page_transition_active ? pending_module : state.module;
    const int selected_page = page_transition_active ? pending_page : state.page;

    ImGui::SetCursorScreenPos(origin);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f * unit, 8.0f * unit));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, group_gap));
    ImGui::BeginChild("##workbench_navigation", size, false,
                      ImGuiWindowFlags_NoBackground |
                      ImGuiWindowFlags_NoScrollbar |
                      ImGuiWindowFlags_NoScrollWithMouse);

    ImFont* font = ImGui::GetFont();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (int module = 0; module < 5; ++module) {
        ImGui::PushID(module);
        const bool active = selected_module == module;
        const bool displayed = expanded_module == module;
        const float linear = displayed ? accordion_t : 0.0f;
        const float inv = 1.0f - linear;
        // Cubic ease-out on opening; the same curve traversed backwards gives
        // a restrained ease-in on closing without bounce or overshoot.
        const float eased = 1.0f - inv * inv * inv;

        const float row_w = ImMax(1.0f, ImGui::GetContentRegionAvail().x - 2.0f * unit);
        const bool clicked = ImGui::InvisibleButton("##module",
                                                     ImVec2(row_w, parent_h),
                                                     kTouchPressFlags);
        const bool hovered = ImGui::IsItemHovered();
        const bool held = ImGui::IsItemActive();
        const bool focused = ImGui::IsItemFocused();
        const ImVec2 mn = ImGui::GetItemRectMin();
        const ImVec2 mx = ImGui::GetItemRectMax();

        if (active) {
            dl->AddRectFilled(mn, mx, ColorU32(UI::T.accent_soft), m.r_ctl);
        } else if (hovered || held) {
            dl->AddRectFilled(mn, mx, ColorU32(UI::T.hover_soft, held ? 0.98f : 0.76f),
                              m.r_ctl);
        }
        if (focused) {
            dl->AddRect(mn, mx, ColorU32(UI::T.accent, 1.0f), m.r_ctl,
                        0, ImMax(2.0f, 2.0f * unit));
        }

        const float icon_fs = ImGui::GetFontSize() * 0.90f;
        const float label_fs = ImGui::GetFontSize() * 0.86f;
        const ImVec2 icon_sz = CalcStaticTextSizeCached(font, icon_fs, module_icons[module]);
        const ImVec2 label_sz = CalcStaticTextSizeCached(font, label_fs, module_names[module]);
        const float center_y = (mn.y + mx.y) * 0.5f;
        const float icon_x = mn.x + parent_pad_x;
        dl->AddText(font, icon_fs,
                    SnapText(ImVec2(icon_x, center_y - icon_sz.y * 0.5f)),
                    ColorU32(active ? UI::T.text : UI::T.muted,
                             active ? 0.98f : 0.84f),
                    module_icons[module]);
        dl->AddText(font, label_fs,
                    SnapText(ImVec2(icon_x + 24.0f * unit,
                                    center_y - label_sz.y * 0.5f)),
                    ColorU32(active ? UI::T.text : UI::T.muted,
                             active ? 0.98f : 0.84f),
                    module_names[module]);

        const float arrow_r = ImMax(3.5f, 4.0f * unit);
        const ImVec2 arrow_c(mx.x - 15.0f * unit, center_y);
        const float angle = eased * IM_PI * 0.5f;
        const float cs = std::cos(angle);
        const float sn = std::sin(angle);
        auto rotate = [&](float x, float y) {
            return ImVec2(arrow_c.x + x * cs - y * sn,
                          arrow_c.y + x * sn + y * cs);
        };
        dl->AddTriangleFilled(rotate(arrow_r, 0.0f),
                              rotate(-arrow_r, -arrow_r),
                              rotate(-arrow_r, arrow_r),
                              ColorU32(active ? UI::T.text : UI::T.muted, 0.90f));

        if (clicked) {
            if (requested_module == module && expanded_module == module) {
                requested_module = -1;
            } else {
                requested_module = module;
                request_page(module, module_page_memory[module]);
            }
            ImGui::ClearActiveID();
        }

        TitanMenuState probe = state;
        probe.module = module;
        const int page_count = TitanPageCountForModule(probe);
        const float natural_h = page_count * child_h + 8.0f * unit;
        const float visible_h = natural_h * eased;
        if (displayed && visible_h > 0.75f) {
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha,
                                ImGui::GetStyle().Alpha * ImClamp(eased * 1.12f, 0.0f, 1.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                                ImVec2(0.0f, 4.0f * unit));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
            ImGuiWindowFlags sub_flags = ImGuiWindowFlags_NoBackground |
                                         ImGuiWindowFlags_NoScrollbar |
                                         ImGuiWindowFlags_NoScrollWithMouse;
            if (!accordion_opening || linear < 0.58f) {
                sub_flags |= ImGuiWindowFlags_NoInputs;
            }
            ImGui::BeginChild("##module_pages", ImVec2(row_w, visible_h), false,
                              sub_flags);
            for (int page = 0; page < page_count; ++page) {
                ImGui::PushID(page);
                const bool page_active = selected_module == module &&
                                         selected_page == page;
                const bool page_clicked = ImGui::InvisibleButton(
                    "##page", ImVec2(ImGui::GetContentRegionAvail().x, child_h),
                    kTouchPressFlags);
                const bool page_hovered = ImGui::IsItemHovered();
                const bool page_focused = ImGui::IsItemFocused();
                const ImVec2 page_min = ImGui::GetItemRectMin();
                const ImVec2 page_max = ImGui::GetItemRectMax();
                if (page_active) {
                    dl->AddRectFilled(page_min, page_max,
                                      ColorU32(UI::T.accent_soft), m.r_chip);
                } else if (page_hovered) {
                    dl->AddRectFilled(page_min, page_max,
                                      ColorU32(UI::T.hover_soft, 0.58f),
                                      m.r_chip);
                }
                if (page_focused) {
                    dl->AddRect(page_min, page_max, ColorU32(UI::T.accent, 1.0f),
                                m.r_chip, 0, ImMax(2.0f, 2.0f * unit));
                }
                const char* page_label = TitanPageNameForModule(probe, page);
                const float page_fs = ImGui::GetFontSize() * 0.76f;
                const ImVec2 page_sz = CalcStaticTextSizeCached(font, page_fs, page_label);
                dl->AddText(font, page_fs,
                            SnapText(ImVec2(page_min.x + child_pad_x,
                                            page_min.y + (child_h - page_sz.y) * 0.5f)),
                            ColorU32(page_active ? UI::T.accent
                                                : (page_hovered ? UI::T.text : UI::T.muted),
                                     1.0f),
                            page_label);
                if (page_active) {
                    dl->AddCircleFilled(
                        ImVec2(page_min.x + child_pad_x - 10.0f * unit,
                               (page_min.y + page_max.y) * 0.5f),
                        ImMax(2.0f, 2.2f * unit),
                        ColorU32(UI::T.accent, 1.0f), 12);
                }
                if (page_clicked) {
                    requested_module = module;
                    request_page(module, page);
                    ImGui::ClearActiveID();
                }
                ImGui::PopID();
            }
            ImGui::EndChild();
            ImGui::PopStyleVar(3);
        }
        ImGui::PopID();
    }

    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
}

// Set by widgets during this frame, consumed by the parent after rendering them.
static bool g_workbench_widget_owns_pointer = false;
static UI::TouchScroll g_workbench_scroll;

static bool DrawTitanHeaderToolButton(const char* id,
                                      const char* icon,
                                      const ImVec2& min,
                                      float size,
                                      float unit,
                                      const ImVec4& accent,
                                      bool danger = false) {
    ImGui::SetCursorScreenPos(min);
    ImGui::PushID(id);
    const bool pressed = ImGui::InvisibleButton("##tool", ImVec2(size, size), kTouchPressFlags);
    const bool hovered = ImGui::IsItemHovered();
    const bool held = hovered && ImGui::IsMouseDown(ImGuiMouseButton_Left);
    const ImVec2 mn = ImGui::GetItemRectMin();
    const ImVec2 mx = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec4& base = danger ? UI::T.danger : accent;
    const ImVec2 center((mn.x+mx.x)*0.5f,(mn.y+mx.y)*0.5f);
    const ImVec4 fill = danger ? UI::T.accent_soft
                               : ((held || hovered) ? UI::T.hover_soft : UI::T.surface_alt);
    UI::DrawControlFrame(dl, mn, mx, fill, g_overlay_metrics.r_ctl,
                         held ? 1.0f : 0.96f, &base);
    const float icon_size = ImGui::GetFontSize() * 1.10f;
    const ImVec2 icon_ts = CalcStaticTextSizeCached(ImGui::GetFont(), icon_size, icon ? icon : "");
    dl->AddText(ImGui::GetFont(), icon_size,
                SnapText(ImVec2(center.x - icon_ts.x*0.5f, center.y - icon_ts.y*0.5f)),
                ColorU32(danger ? UI::T.danger : ((held || hovered) ? base : UI::T.muted),
                         danger ? 0.98f : 0.94f),
                icon ? icon : "");
    ImGui::PopID();
    return pressed;
}

static void CalcCenteredTwoColumnLayout(const OverlayMetrics& m,
                                        float total_w,
                                        float left_ratio,
                                        float min_left,
                                        float max_left,
                                        float min_right,
                                        float gap_mul,
                                        float* out_margin,
                                        float* out_left_w,
                                        float* out_right_w,
                                        float* out_gap) {
    const float gap = m.gap * gap_mul;
    // 内容区变宽后略收侧边空白,把宽度还给两列卡片。
    const float side_margin = m.unit * 8.0f;
    const float usable_w = ImMax(240.0f * m.unit, total_w - side_margin * 2.0f - gap);
    const float min_left_px = min_left * m.unit;
    const float min_right_px = min_right * m.unit;
    const float max_left_px = max_left * m.unit;
    float left_w = usable_w * left_ratio;
    float right_w = usable_w - left_w;
    if (usable_w > min_left_px + min_right_px) {
        const float left_max = ImMin(max_left_px, usable_w - min_right_px);
        left_w = ImClamp(left_w, min_left_px, left_max);
        right_w = usable_w - left_w;
    } else {
        left_w = ImClamp(left_w, usable_w * 0.44f, usable_w * 0.56f);
        right_w = usable_w - left_w;
    }
    if (out_margin) *out_margin = side_margin;
    if (out_left_w) *out_left_w = left_w;
    if (out_right_w) *out_right_w = right_w;
    if (out_gap) *out_gap = gap;
}

// 固定卡片的内容滚动层。卡体本身保持对齐，超长内容只在卡内滚动，
// 避免 EndCompactCard 自动增高后压住相邻卡片或底部导航。
static float BeginClippedCardBody(const char* id, float card_h) {
    const OverlayMetrics& m = g_overlay_metrics;
    const float outer_control_w = g_panel_control_width;
    const float body_h = ImMax(1.0f,
                               card_h - m.title_overhang - m.panel_pad_y * 2.0f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 6.0f * m.unit);
    ImGui::BeginChild(id, ImVec2(outer_control_w, body_h), false,
                      ImGuiWindowFlags_NoBackground);
    g_panel_control_width = ImMax(1.0f, ImGui::GetContentRegionAvail().x);
    return outer_control_w;
}

static void EndClippedCardBody(float outer_control_w) {
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
    g_panel_control_width = outer_control_w;
}

static bool DrawVisualStyleTabs(int* current) {
    if (!current) return false;
    static const char* kLabels[] = {"骨骼", "身份信息", "生命值与护甲"};
    const OverlayMetrics& m = g_overlay_metrics;
    EnsurePanelControlWidth();
    *current = ImClamp(*current, 0, IM_ARRAYSIZE(kLabels) - 1);

    const float unit = m.unit;
    const float row_w = g_panel_control_width;
    const float gap = 6.0f * unit;
    const float h = ImMax(40.0f * unit, CalcPanelRowHeight(nullptr) - 4.0f * unit);
    const float tab_w = ImMax(1.0f, (row_w - gap * 2.0f) / 3.0f);
    const ImVec2 start = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImFont* font = ImGui::GetFont();
    const float fs = PanelRowFontSize(m, 0.84f);
    bool changed = false;

    ImGui::PushID("visual_style_tabs");
    for (int i = 0; i < IM_ARRAYSIZE(kLabels); ++i) {
        const ImVec2 mn(start.x + (tab_w + gap) * static_cast<float>(i), start.y);
        const ImVec2 mx(mn.x + tab_w, mn.y + h);
        ImGui::SetCursorScreenPos(mn);
        if (ImGui::InvisibleButton(kLabels[i], ImVec2(tab_w, h), kTouchPressFlags) &&
            *current != i) {
            *current = i;
            changed = true;
        }
        const bool selected = *current == i;
        const bool held = ImGui::IsItemHovered() && ImGui::IsMouseDown(ImGuiMouseButton_Left);
        if (selected) {
            dl->AddRectFilled(mn, mx,
                              ColorU32(UI::Opaque(held ? UI::T.accent_act : UI::T.accent)),
                              m.r_ctl);
        } else {
            const ImVec4 edge = held ? UI::T.accent : UI::T.edge;
            UI::DrawControlFrame(dl, mn, mx,
                                 held ? UI::T.hover_soft : UI::T.surface_alt,
                                 m.r_ctl, 1.0f, &edge);
        }
        const ImVec2 ts = CalcStaticTextSizeCached(font, fs, kLabels[i]);
        dl->AddText(font, fs,
                    SnapText(ImVec2(mn.x + (tab_w - ts.x) * 0.5f,
                                    mn.y + (h - ts.y) * 0.5f)),
                    selected ? ColorU32(UI::Opaque(UI::T.accent_ink))
                             : UI::C.text,
                    kLabels[i]);
    }
    ImGui::SetCursorScreenPos(start);
    ImGui::Dummy(ImVec2(row_w, h));
    ImGui::PopID();
    return changed;
}

// 响应曲线编辑器 —— **纯 canvas 版**，只负责画 + 交互。开关/阶数/增删按钮
// 全部由调用方(kAimCurvePage)画在 canvas 外面，好处：
//   1. canvas 大小完全由调用方控制,helper 不会撑破卡片
//   2. 顶部控件占用空间可预测,不会跟 canvas 内部 header 冲突
//
// 触屏交互(安卓无右键，全部用 tap + drag)：
//   - Tap 节点  → 选中(金色高亮)
//   - Tap 空白  → 取消选中
//   - 按住节点拖 → 移动位置(端点只能改 y, 中间节点 x 夹在邻居之间)
//   - 增/删靠 canvas 外的显式按钮：调用方传入 select_index 输出，
//     按钮拿到 selected_index 后自己做 splice。
//
// 参数:
//   selected_inout : 选中节点索引(-1 表示无选中)。函数内可能修改。
static void DrawAimResponseCurveEditor(const char* id_scope,
                                       AimResponseCurve& curve,
                                       ImVec2 canvas_size,
                                       int* selected_inout) {
    // AimResponseCurve / kAimCurveMaxNodes 在 cheat_state.h 全局命名空间（该头文件
    // 全文都没有 namespace 包裹），只有 EvaluateAimCurve / SanitizeAimCurve 在
    // titan::codv 里。别把 struct 也加前缀，会 lookup 失败。
    ImGui::PushID(id_scope);
    titan::codv::SanitizeAimCurve(curve);
    if (canvas_size.x <= 0.0f || canvas_size.y <= 0.0f) {
        ImGui::PopID();
        return;
    }

    // Canvas 使用 InvisibleButton + kTouchPressFlags,与项目其他触屏组件一致
    // (见 draw_Gui.cpp 顶部 CoverSourceModeSelector 等示例)。
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const bool pressed = ImGui::InvisibleButton(
        "##aim_curve_canvas", canvas_size,
        ImGuiButtonFlags_PressedOnClick |
        ImGuiButtonFlags_NoFocus |
        ImGuiButtonFlags_NoNavFocus);
    const bool canvas_active = ImGui::IsItemActive();  // 触屏按住持续为 true
    const ImVec2 br = ImVec2(origin.x + canvas_size.x, origin.y + canvas_size.y);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    auto to_screen = [&](float t, float v) -> ImVec2 {
        return ImVec2(origin.x + t * canvas_size.x,
                      origin.y + (1.0f - v) * canvas_size.y);
    };
    // 背景 + 边框 + 网格 + 参考线 y=x
    dl->AddRectFilled(origin, br, IM_COL32(18, 22, 28, 230), 6.0f);
    dl->AddRect(origin, br, IM_COL32(80, 90, 100, 255), 6.0f, 0, 1.5f);
    for (int i = 1; i < 4; ++i) {
        float t = i / 4.0f;
        dl->AddLine(to_screen(t, 0.0f), to_screen(t, 1.0f),
                    IM_COL32(60, 70, 80, 100), 1.0f);
        dl->AddLine(to_screen(0.0f, t), to_screen(1.0f, t),
                    IM_COL32(60, 70, 80, 100), 1.0f);
    }
    dl->AddLine(to_screen(0.0f, 0.0f), to_screen(1.0f, 1.0f),
                IM_COL32(80, 90, 100, 140), 1.0f);

    // 曲线预览 —— 128 段折线取样
    constexpr int kSamples = 128;
    ImVec2 last_pt{};
    const ImU32 curve_color = curve.enabled
        ? IM_COL32(120, 200, 255, 255)
        : IM_COL32(120, 130, 140, 180);
    for (int i = 0; i <= kSamples; ++i) {
        float t = static_cast<float>(i) / kSamples;
        float y = titan::codv::EvaluateAimCurve(curve, t);
        ImVec2 pt = to_screen(t, y);
        if (i > 0) {
            dl->AddLine(last_pt, pt, curve_color, 2.0f);
        }
        last_pt = pt;
    }

    // 节点命中检测：欧氏距离 ≤ hit_radius 像素（触屏放大）
    const float node_radius = 10.0f * g_overlay_metrics.unit;
    const float hit_radius = 28.0f * g_overlay_metrics.unit;
    const ImVec2 mouse = ImGui::GetMousePos();

    int hover_index = -1;
    {
        float best_dist_sq = hit_radius * hit_radius;
        for (int i = 0; i < curve.node_count; ++i) {
            ImVec2 p = to_screen(curve.nodes_x[i], curve.nodes_y[i]);
            float dx = mouse.x - p.x, dy = mouse.y - p.y;
            float ds = dx * dx + dy * dy;
            if (ds <= best_dist_sq) {
                best_dist_sq = ds;
                hover_index = i;
            }
        }
    }

    int selected = selected_inout ? *selected_inout : -1;
    if (selected >= curve.node_count) selected = -1;

    // Tap 处理：pressed==true = InvisibleButton 这一帧被按下(kTouchPressFlags
    // = PressedOnClick, 触屏 tap 立即触发)。命中节点 → 选中并进入拖拽,命中空白
    // → 取消选中。
    static int drag_index = -1;
    static int last_drag_frame = -1;
    static ImVec2 drag_start_mouse{}, drag_start_value{};
    if (last_drag_frame + 1 != ImGui::GetFrameCount()) drag_index = -1;
    last_drag_frame = ImGui::GetFrameCount();
    bool owns_pointer = drag_index >= 0;
    const bool cancelled = ImGui::GetIO().AppFocusLost || ImGui::IsKeyPressed(ImGuiKey_Escape);
    if (cancelled) drag_index = -1;
    if (pressed && !cancelled) {
        if (hover_index >= 0) {
            selected = hover_index;
            drag_index = hover_index;
            drag_start_mouse = mouse;
            drag_start_value = ImVec2(curve.nodes_x[drag_index], curve.nodes_y[drag_index]);
        } else {
            selected = -1;
            drag_index = -1;
        }
    }
    owns_pointer |= drag_index >= 0;
    g_workbench_widget_owns_pointer |= owns_pointer;
    // 触屏抬起后停止拖动
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left) || !canvas_active) {
        drag_index = -1;
    }
    // 拖动：把选中的节点跟随触点移动
    if (drag_index >= 0 && drag_index < curve.node_count && canvas_active) {
        const ImVec2 v(
            std::clamp(drag_start_value.x + (mouse.x - drag_start_mouse.x) / canvas_size.x, 0.0f, 1.0f),
            std::clamp(drag_start_value.y - (mouse.y - drag_start_mouse.y) / canvas_size.y, 0.0f, 1.0f));
        if (drag_index == 0) {
            curve.nodes_x[0] = 0.0f;   // 端点锁定 x
        } else if (drag_index == curve.node_count - 1) {
            curve.nodes_x[drag_index] = 1.0f;
        } else {
            const float lo = curve.nodes_x[drag_index - 1] + 0.01f;
            const float hi = curve.nodes_x[drag_index + 1] - 0.01f;
            if (lo <= hi) curve.nodes_x[drag_index] = std::clamp(v.x, lo, hi);
        }
        curve.nodes_y[drag_index] = v.y;
    }

    // 节点圆（画在曲线上面，选中/端点/普通用不同色和大小）
    for (int i = 0; i < curve.node_count; ++i) {
        ImVec2 p = to_screen(curve.nodes_x[i], curve.nodes_y[i]);
        const bool endpoint = (i == 0 || i == curve.node_count - 1);
        const bool is_selected = (i == selected);
        const float r = is_selected ? node_radius * 1.35f : node_radius;
        ImU32 col;
        if (i == drag_index)       col = IM_COL32(255, 200, 100, 255);
        else if (is_selected)      col = IM_COL32(255, 220, 130, 255);
        else if (i == hover_index) col = IM_COL32(255, 220, 180, 255);
        else if (endpoint)         col = IM_COL32(180, 220, 240, 255);
        else                       col = IM_COL32(120, 200, 255, 255);
        dl->AddCircleFilled(p, r, col);
        dl->AddCircle(p, r, IM_COL32(20, 30, 40, 255), 0, 2.0f);
    }

    if (selected_inout) *selected_inout = selected;
    ImGui::PopID();
}

// 在最长段的中点插入新节点，返回新节点索引；失败返回 -1。
static int InsertAimCurveNodeAtLongestSegment(AimResponseCurve& curve) {
    if (curve.node_count >= kAimCurveMaxNodes) return -1;
    // 找最长段（左端点索引 best_seg，右端点是 best_seg+1）
    int best_seg = 0;
    float best_len = -1.0f;
    for (int i = 0; i + 1 < curve.node_count; ++i) {
        const float dx = curve.nodes_x[i + 1] - curve.nodes_x[i];
        if (dx > best_len) { best_len = dx; best_seg = i; }
    }
    // 先在移位前算好中点 (x,y)，避免用移位后错位的索引
    const float x_new = 0.5f * (curve.nodes_x[best_seg] + curve.nodes_x[best_seg + 1]);
    const float y_new = titan::codv::EvaluateAimCurve(curve, x_new);
    // 后移 [insert_at, count) → [insert_at+1, count+1)
    const int insert_at = best_seg + 1;
    for (int i = curve.node_count; i > insert_at; --i) {
        curve.nodes_x[i] = curve.nodes_x[i - 1];
        curve.nodes_y[i] = curve.nodes_y[i - 1];
    }
    curve.nodes_x[insert_at] = x_new;
    curve.nodes_y[insert_at] = y_new;
    curve.node_count++;
    return insert_at;
}

// 删除 index 处的节点(必须是中间节点，count>2)。返回下一个应选中的节点索引(-1 表示无)。
static int RemoveAimCurveNodeAt(AimResponseCurve& curve, int index) {
    if (index <= 0 || index >= curve.node_count - 1 || curve.node_count <= 2) {
        return -1;
    }
    for (int i = index; i < curve.node_count - 1; ++i) {
        curve.nodes_x[i] = curve.nodes_x[i + 1];
        curve.nodes_y[i] = curve.nodes_y[i + 1];
    }
    curve.node_count--;
    return (index < curve.node_count) ? index : -1;
}

static void DrawAimModule(TitanMenuState& state) {
    // 「强制头部」对齐 ZEN AimPos==4(_Z6AimBotPv @0x4F6D14 CSEL 头/可见骨 + @0x4F6E14
    // CSEL W8,WZR,W21,NE):头被挡时只要身上还有任一部位可见就仍然锁头;整个人被掩体
    // 挡死照样丢目标。**不是**隔墙锁头。
    static const char* kBones[] = {"头部节点", "颈部节点", "胸部节点", "最近可见节点", "强制头部", "自定义选择"};
    static const char* kAimTrigger[] = {
        "开火时激活锁定",  // FireOnly
        "开镜时激活锁定",  // ScopeOnly (ZEN LockMode=1: 只看 ZoomCameraStatus==0x100, 不带开火)
        "持续激活锁定",    // Force
        "蹲伏时激活锁定",  // CrouchOnly
        "蹲伏并开火激活",  // CrouchAndFire
        "蹲伏或开火激活",  // CrouchOrFire
    };
    static const char* kAimTargetPriority[] = {"准心最近目标", "距离最近目标"};

    CheatConfig cfg = titan::codv::GetOverlayConfigSnapshot();

    const int page = std::clamp(state.page, 0, kAimModuleLastPage);

    float half_w = 0.0f, full_w = 0.0f, row_h = 0.0f, gap = 0.0f;
    BeginCardGrid(&half_w, &full_w, &row_h, &gap);
    (void)row_h;

    ImVec2 avail = ImGui::GetContentRegionAvail();
    float side_margin = 0.0f, left_w = 0.0f, right_w = 0.0f, col_gap = 0.0f;
    CalcCenteredTwoColumnLayout(g_overlay_metrics, avail.x, 0.5f, 260.0f, 9999.0f, 260.0f, 0.82f,
                                &side_margin, &left_w, &right_w, &col_gap);

    if (page < kVisibleWeaponPageCount) {
        const int group_idx = VisibleWeaponPageToPrimaryGroup(page);
        // Each weapon page renders the same labels. Keep popup and transition
        // state isolated so a previous page cannot visually mask this group's
        // actual selection while switching pages.
        ImGui::PushID(group_idx);
        cfg.aim_weapon.use_group_config = true;
        cfg.aim_weapon.ui_group = group_idx;
        cfg.recoil_weapon.ui_group = group_idx;
        AimWeaponCheats* aim_cfg = &cfg.aim_weapon.groups[static_cast<size_t>(group_idx)];
        RecoilWeaponCheats* recoil_cfg = &cfg.recoil_weapon.groups[static_cast<size_t>(group_idx)];

        // 右列是「瞄准参数 + 压枪」竖排两张卡:两张都按 tight() 结算(不留兜底余量),
        // custom 只补 UI::Spacer 的真实像素。两张卡各留一份余量时,累计虚高足以把
        // 压枪卡整个顶到内容区外面 —— 用户看到的就是"点自瞄后压枪卡不见了"。
        const bool shotgun_page = group_idx == static_cast<int>(EWeaponAimGroup::Shotgun);
        // 霰弹枪距离限制只在 360°自瞄开着时才被运行态读取(见滑条处注释),关着时滑条下面
        // 多挂一条前提提示 caption + 一对 Spacer(10u),卡片高度要一起算进去。
        const bool shotgun_dist_hint =
            shotgun_page && !(titan::codv::GetGlobalAimFullCircleEnabled() ||
                              aim_cfg->shotgun_full_circle);
        PanelHeightBuilder aim_params_height;
        // 5 sliders(霰弹枪页多一条距离限制), plus the conditional shotgun hint.
        aim_params_height
            .slider(shotgun_page ? 6 : 5)
            .caption(shotgun_dist_hint ? 1 : 0)
            .custom(shotgun_dist_hint ? 0.75f : 0.25f)
            .tight();
        PanelHeightBuilder aim_recoil_height;
        aim_recoil_height.toggle(1).slider(2).custom(0.25f).tight();
        float params_h = 0.0f;
        float recoil_h = 0.0f;
        float left_natural_h = 0.0f;
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                            ImVec2(ImGui::GetStyle().ItemSpacing.x, 0.0f));
        params_h = aim_params_height.build();
        recoil_h = aim_recoil_height.build();
        ImGui::PopStyleVar();
        const float right_stack_h = params_h + col_gap + recoil_h;
        const bool is_ult_aim_page = (group_idx == static_cast<int>(EWeaponAimGroup::Other));
        const bool is_shotgun_aim_page = (group_idx == static_cast<int>(EWeaponAimGroup::Shotgun));
        PanelHeightBuilder aim_left_height;
        // 基础 5 个开关 + 霰弹枪页 1 个"360°自瞄(本枪)" + 非大招页多 2 个;
        // 下拉固定 3 个(自瞄位置/自瞄方式/锁定目标)。
        aim_left_height
            .toggle((is_ult_aim_page ? 6 : 8) + (is_shotgun_aim_page ? 1 : 0))
            .combo(3)
            .custom(1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                            ImVec2(ImGui::GetStyle().ItemSpacing.x, 0.0f));
        left_natural_h = aim_left_height.build();
        ImGui::PopStyleVar();
        float card_h = ImMax(left_natural_h, right_stack_h);
        {
            // 真正的上限。旧写法 capped_h = ImMax(right_stack_h, avail.y - margin) 把上限
            // 又抬回了右列自然高度:右列一超内容区,压枪卡就被推到 ##titan_feature 外面
            // 裁掉(内容区不能拖动滚动 = 永远看不到)。这里只认可用高度。
            const float bottom_margin = 16.0f * g_overlay_metrics.unit;
            const float fit_h = ImMax(240.0f * g_overlay_metrics.unit, avail.y - bottom_margin);
            card_h = ImMin(card_h, fit_h);
        }
        // 压枪卡高度固定,右列被压缩时全部由上面的瞄准参数卡吸收,保证压枪卡完整可见。
        const float right_recoil_h = recoil_h;
        const float right_params_h = ImMax(120.0f * g_overlay_metrics.unit,
                                           card_h - col_gap - right_recoil_h);

        char title_buf[64];
        std::snprintf(title_buf, sizeof(title_buf), "%s自瞄设置", kWeaponGroupsNav[page]);
        ImGui::Indent(side_margin);
        ImGui::BeginGroup();
        if (BeginCompactCard("##aim_left", title_buf, ICON_FA_LOCATION_CROSSHAIRS, ImVec2(left_w, card_h))) {
            const ImVec2 prev_sp_al = ImGui::GetStyle().ItemSpacing;
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(prev_sp_al.x, 0.0f));
            int bone = AimBoneToIndex(aim_cfg->aim_bone);
            const int preset_parts = aim_cfg->aim_bone == EAimBone::Nearest
                ? kAimPartsMask : AimPartsFromBone(aim_cfg->aim_bone);
            if (SelectedAimParts(*aim_cfg) != preset_parts) bone = 5;
            int aim_trigger_idx = AimTriggerToIndex(aim_cfg->aim_trigger);
            int target_priority = std::clamp(aim_cfg->aim_target_priority, 0, 1);
            if (MiniToggle("启用自瞄", &aim_cfg->enabled) && aim_cfg->enabled) {
                RestoreAimOutputChannelIfDisabled(cfg);
            }
            MiniToggle("仅急停时自瞄", &aim_cfg->stop_aim);
            MiniToggle("不锁定遮挡目标", &aim_cfg->cover_no_aim);
            if (aim_cfg->box_aim) {
                aim_cfg->show_aim_circle = false;
                ImGui::BeginDisabled();
            }
            MiniToggle("显示当前武器范围圈", &aim_cfg->show_aim_circle);
            if (aim_cfg->box_aim) {
                ImGui::EndDisabled();
            }
            if (MiniToggle("框内自瞄", &aim_cfg->box_aim) && aim_cfg->box_aim) {
                aim_cfg->show_aim_circle = false;
            }
            if (is_shotgun_aim_page) {
                // sub_4104B43C0 仅在武器组==1时读取 AimConfig+0x28。
                const bool global_full_circle =
                    titan::codv::GetGlobalAimFullCircleEnabled();
                bool full_circle_enabled =
                    global_full_circle || aim_cfg->shotgun_full_circle;
                if (global_full_circle) ImGui::BeginDisabled();
                if (MiniToggle("当前武器 360° 自瞄", &full_circle_enabled)) {
                    aim_cfg->shotgun_full_circle = full_circle_enabled;
                }
                if (global_full_circle) ImGui::EndDisabled();
            }
            if (MiniCombo("锁定部位预设", &bone, kBones, IM_ARRAYSIZE(kBones)) && bone < 5) {
                aim_cfg->aim_parts = IndexToAimBone(bone) == EAimBone::Nearest
                    ? kAimPartsMask : AimPartsFromBone(IndexToAimBone(bone));
                g_ui_edit_save_pending = true;
            }
            MiniCombo("自瞄触发方式", &aim_trigger_idx, kAimTrigger, IM_ARRAYSIZE(kAimTrigger));
            // 锁定目标:准星优先=按屏幕距离选,距离优先=按世界距离选。
            // 360°自瞄生效时运行态强制走距离优先(背后目标没有可比的屏幕坐标)。
            MiniCombo("目标优先级", &target_priority,
                      kAimTargetPriority, IM_ARRAYSIZE(kAimTargetPriority));
            if (bone < 5) aim_cfg->aim_bone = IndexToAimBone(bone);
            aim_cfg->aim_trigger = IndexToAimTrigger(aim_trigger_idx);
            aim_cfg->aim_target_priority = target_priority;
            if (is_ult_aim_page) {
                // 保留大招页的本地模式标记；持有技能/大招时不扫描世界技能物。
                aim_cfg->aim_ultimate_item = true;
            } else {
                MiniToggle("锁定可破坏物体", &aim_cfg->aim_destroyable_props);
                MiniToggle("锁定壹绝球体", &aim_cfg->aim_iso_ball);
            }
            ImGui::PopStyleVar();
        }
        EndCompactCard();
        ImGui::EndGroup();
        ImGui::SameLine(0.0f, col_gap);

        const ImVec2 prev_sp_stack = ImGui::GetStyle().ItemSpacing;
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(prev_sp_stack.x, 0.0f));
        ImGui::BeginGroup();
        {
            if (BeginCompactCard("##aim_params", "自瞄参数",
                                 ICON_FA_BULLSEYE,
                                 ImVec2(right_w, right_params_h))) {
                const ImVec2 prev_sp_ap = ImGui::GetStyle().ItemSpacing;
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(prev_sp_ap.x, 0.0f));
                // 对齐 Zenith 每枪自瞄菜单:腰射/开镜 0~500,自瞄平滑(AimSpeed)1~200 step0.1,
                // 预判 0~3,转火延迟 0~1000ms。
                MiniSlider("腰射锁定范围", &aim_cfg->hip_radius, 0.0f, 500.0f, "%.0fpx");
                MiniSlider("开镜锁定范围", &aim_cfg->scope_radius, 0.0f, 500.0f, "%.0fpx");
                if (is_shotgun_aim_page) {
                    // 参考实现 0x4f87d0..0x4f8840:先 TBZ 全局/本枪 360°标志(cfg+0x28),
                    // 再 CMP 武器组==1(霰弹枪),两者都成立才 LDR cfg+0x24 做距离比较;
                    // 0 = 不启用该距离门。也就是说没开 360°时这条滑条在参考实现里本来
                    // 就不生效 —— 这不是 bug,但滑条得把这个前提说出来,否则用户会以为
                    // 它坏了(用户报"喷子距离限制没效果")。
                    MiniSlider("霰弹枪锁定距离", &aim_cfg->shotgun_max_dist, 0.0f, 30.0f, "%.0fm");
                    if (shotgun_dist_hint) {
                        UI::Spacer(4.0f * g_overlay_metrics.unit);
                        UI::Caption("需先启用 360° 自瞄才会生效");
                        UI::Spacer(6.0f * g_overlay_metrics.unit);
                    }
                }
                MiniSlider("锁定平滑度", &aim_cfg->aim_speed, 1.0f, 200.0f, "%.1f");
                MiniSlider("预判响应倍率", &aim_cfg->predict, 0.0f, 3.0f, "%.2f");
                MiniSlider("目标切换延迟", &aim_cfg->switch_delay_ms, 0.0f, 1000.0f, "%.0fms");
                // 读取丢帧保护暂时停用，配置值保留便于恢复。
                // MiniSlider("读取丢帧保护", &aim_cfg->target_dropout_grace_ms,
                //            0.0f, 500.0f, "%.0fms");
                ImGui::PopStyleVar();
            }
            EndCompactCard();
            UI::Spacer(col_gap);
            if (BeginCompactCard("##aim_recoil", "后坐力抑制",
                                 ICON_FA_GUN,
                                 ImVec2(right_w, right_recoil_h))) {
                const ImVec2 prev_sp_ar = ImGui::GetStyle().ItemSpacing;
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(prev_sp_ar.x, 0.0f));
                MiniToggle("启用压枪", &recoil_cfg->enabled);
                // 0..30, 6 = 1.0× 中性档(见 control_runtime.cpp kRecoilStrengthMax)。
                MiniSlider("压枪强度", &recoil_cfg->strength, 0.0f, 30.0f, "%.1f");
                MiniSlider("压枪延迟", &recoil_cfg->delay_ms, 0.0f, 500.0f, "%.0fms");
                ImGui::PopStyleVar();
            }
            EndCompactCard();
        }
        ImGui::EndGroup();
        ImGui::PopStyleVar();
        ImGui::Unindent(side_margin);

        if (VisibleWeaponPageIsJusticeGuardian(page)) {
            SyncJusticeGuardianAim(cfg);
        }
        ImGui::PopID();
        CommitOverlayConfig(cfg, state.auto_save);
        return;
    }

    if (page == kAimCorrectionPage) {
        constexpr int kTopScRows = 4;
        PanelHeightBuilder top_card_h;
        top_card_h.slider(kTopScRows).custom(1.5f);
        PanelHeightBuilder runtime_card_h;
        // 陀螺灵敏度 + 全局倍率 + 两条提示 caption + 预设按钮行。
        runtime_card_h.slider(2).caption(2).button(1).custom(1.0f);
        float top_h = 0.0f;
        float runtime_h = 0.0f;
        {
            const ImVec2 prev_sp_height = ImGui::GetStyle().ItemSpacing;
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(prev_sp_height.x, 0.0f));
            top_h = top_card_h.build();
            runtime_h = runtime_card_h.build();
            ImGui::PopStyleVar();
        }
        {
            const float bottom_margin = 10.0f * g_overlay_metrics.unit;
            const float reserved = runtime_h + col_gap + bottom_margin;
            const float total_cap = ImMax(220.0f, avail.y - reserved);
            top_h = ImMin(top_h, total_cap);
        }

        ImGui::Indent(side_margin);
        const ImVec2 prev_sp_corr = ImGui::GetStyle().ItemSpacing;
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(prev_sp_corr.x, 0.0f));

        ImGui::BeginGroup();
        if (BeginCompactCard("##aim_correction_top_left",
                             "近距离武器 · 蜂刺 / 骇灵 / 獠犬 / 幻影",
                             ICON_FA_GUN,
                             ImVec2(left_w, top_h))) {
            bool first_left_sc = true;
            for (int idx : kAimCorrectionLeftSc) {
                float* value = WeaponScValueAt(cfg.weapon_sc, idx);
                if (!value) continue;
                if (!first_left_sc) UI::Spacer(6.0f * g_overlay_metrics.unit);
                first_left_sc = false;
                ImGui::PushID(idx);
                MiniSlider(kWeaponScShortLabels[idx], value, -3.0f, 3.0f, "%.1f");
                ImGui::PopID();
            }
        }
        EndCompactCard();
        ImGui::SameLine(0.0f, col_gap);

        if (BeginCompactCard("##aim_correction_top_right",
                             "中远距离武器 · 狂徒 / 战神 / 奥丁 / 戍卫",
                             ICON_FA_GUN,
                             ImVec2(right_w, top_h))) {
            bool first_right_sc = true;
            for (int idx : kAimCorrectionRightSc) {
                float* value = WeaponScValueAt(cfg.weapon_sc, idx);
                if (!value) continue;
                if (!first_right_sc) UI::Spacer(6.0f * g_overlay_metrics.unit);
                first_right_sc = false;
                ImGui::PushID(idx);
                MiniSlider(kWeaponScShortLabels[idx], value, -3.0f, 3.0f, "%.1f");
                ImGui::PopID();
            }
        }
        EndCompactCard();
        ImGui::EndGroup();
        UI::Spacer(col_gap);

        if (BeginCompactCard("##aim_correction_runtime",
                             "自瞄校准参数",
                             ICON_FA_SLIDERS,
                             ImVec2(left_w + col_gap + right_w, runtime_h))) {
            const ImVec2 prev_sp_runtime = ImGui::GetStyle().ItemSpacing;
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(prev_sp_runtime.x, 0.0f));

            // Zenith: GyroSensitivity 10~400(<=9 强制 10);AimMoveMultiplier 0.5~4。
            float gyro_sens = static_cast<float>(cfg.aim_weapon.gyro_sensitivity);
            if (MiniSlider("游戏陀螺仪灵敏度", &gyro_sens, 10.0f, 400.0f, "%.0f")) {
                int v = static_cast<int>(std::round(gyro_sens));
                if (v < 10) v = 10;
                if (v > 400) v = 400;
                cfg.aim_weapon.gyro_sensitivity = v;
            }
            UI::Spacer(4.0f * g_overlay_metrics.unit);
            UI::Caption("填入游戏陀螺仪灵敏度，使输入比例保持一致");
            UI::Spacer(10.0f * g_overlay_metrics.unit);
            MiniSlider("全局自瞄倍率", &cfg.aim_weapon.global_aim_mult, 0.5f, 4.0f, "%.2f");
            UI::Spacer(4.0f * g_overlay_metrics.unit);
            UI::Caption("全局输出力度，手感不合适时先调整各武器平滑度");

            UI::Spacer(16.0f * g_overlay_metrics.unit);

            const float btn_gap = ImMax(6.0f * g_overlay_metrics.unit, prev_sp_runtime.x * 0.60f);
            const int preset_count = IM_ARRAYSIZE(kAimCorrectionPresetLabels);
            // 最后再排一颗"全局360°"。它只翻全局字节(对全部枪械生效),不动每枪位——
            // 每枪的 360°在各自的自瞄页里单独开。它不是高 AimSpeed 预设而是独立的 live
            // 分支,所以与五档预设互斥显示:全局 360 开着时五档一律不高亮。
            const int preset_slot_count = preset_count + 1;
            const float btn_w = (ImGui::GetContentRegionAvail().x - btn_gap * static_cast<float>(preset_slot_count - 1)) /
                                static_cast<float>(preset_slot_count);
            const float btn_h = ImMax(40.0f * g_overlay_metrics.unit, g_overlay_metrics.row_h * 0.98f);
            const bool global_full_circle = titan::codv::GetGlobalAimFullCircleEnabled();
            for (int i = 0; i < preset_count; ++i) {
                ImGui::PushID(i);
                const bool active = !global_full_circle && IsAimCorrectionPresetActive(cfg, i);
                const bool clicked = active
                    ? UI::PrimaryButton(kAimCorrectionPresetLabels[i], ImVec2(btn_w, btn_h))
                    : UI::SecondaryButton(kAimCorrectionPresetLabels[i], ImVec2(btn_w, btn_h));
                if (clicked) {
                    titan::codv::SetGlobalAimFullCircleEnabled(false);
                    ApplyAimCorrectionPreset(cfg, i);
                }
                ImGui::PopID();
                ImGui::SameLine(0.0f, btn_gap);
            }
            ImGui::PushID(preset_count);
            const bool full_circle_clicked = global_full_circle
                ? UI::PrimaryButton("360° 自瞄", ImVec2(btn_w, btn_h))
                : UI::SecondaryButton("360° 自瞄", ImVec2(btn_w, btn_h));
            if (full_circle_clicked) {
                titan::codv::SetGlobalAimFullCircleEnabled(!global_full_circle);
            }
            ImGui::PopID();

            ImGui::PopStyleVar();
        }
        EndCompactCard();

        ImGui::PopStyleVar();  // 配对 correction 页入口的 ItemSpacing.y=0
        ImGui::Unindent(side_margin);

        CommitOverlayConfig(cfg, state.auto_save);
        return;
    }

    if (page == kAimCurvePage) {
        const uint64_t version_before = titan::codv::GetOverlayConfigVersion();
        const float unit = g_overlay_metrics.unit;
        const float card_w = left_w + col_gap + right_w;
        const float card_h = ImMax(420.0f * unit, avail.y - 24.0f * unit);
        static ui_demo::BezierEditor editor;
        static int editor_group = -1;
        static int legacy_selected = -1;
        ImGui::Indent(side_margin);
        if (BeginCompactCard("##aim_curve_all", "贝塞尔响应曲线", ICON_FA_CHART_LINE,
                             ImVec2(card_w, card_h))) {
            int weapon_page = PrimaryGroupToVisibleWeaponPage(cfg.aim_weapon.ui_group);
            MiniCombo("武器分组", &weapon_page, kWeaponGroupsNav, IM_ARRAYSIZE(kWeaponGroupsNav));
            const int group_idx = VisibleWeaponPageToPrimaryGroup(weapon_page);
            cfg.aim_weapon.use_group_config = true;
            cfg.aim_weapon.ui_group = group_idx;
            if (editor_group != group_idx) {
                editor.dragging = -1; editor.last_frame = -1;
                legacy_selected = -1; editor_group = group_idx;
            }
            auto& group = cfg.aim_weapon.groups[static_cast<size_t>(group_idx)];
            auto& curve = group.response_curve;
            titan::codv::SanitizeAimCurve(curve);
            MiniSlider("自瞄速度", &group.aim_speed, 1.0f, 200.0f, "%.1f");
            MiniToggle("启用响应曲线", &curve.enabled);
            const char* names[] = {"线性", "缓入", "缓出", "平滑"};
            const float presets[][4] = {{0.25f,0.25f,0.75f,0.75f}, {0.42f,0,1,1},
                                        {0,0,0.58f,1}, {0.42f,0,0.58f,1}};
            const float gap = 8.0f * unit;
            const float button_w = ImMax(1.0f, (ImGui::GetContentRegionAvail().x - 3*gap) / 4);
            for (int i = 0; i < 4; ++i) {
                if (i) ImGui::SameLine(0, gap);
                if (ImGui::Button(names[i], ImVec2(button_w, 36*unit))) {
                    curve.bezier = true;
                    std::copy(presets[i], presets[i] + 4, curve.bezier_handles.begin());
                    editor.dragging = -1;
                }
            }
            if (!curve.bezier) ImGui::TextWrapped("已保留旧版曲线；选择上方预设后切换为贝塞尔曲线。");
            else ImGui::TextWrapped("拖动控制点调整曲线，松手自动保存当前武器组。");
            const ImVec2 remaining = ImGui::GetContentRegionAvail();
            const ImVec2 canvas(ImMax(64*unit, remaining.x), ImMax(140*unit, remaining.y - 58*unit));
            if (curve.bezier) {
                editor.handles[0] = ImVec2(curve.bezier_handles[0], curve.bezier_handles[1]);
                editor.handles[1] = ImVec2(curve.bezier_handles[2], curve.bezier_handles[3]);
                const auto result = editor.Draw("##response_bezier", canvas, unit);
                g_workbench_widget_owns_pointer |= result.owns_pointer;
                if (result.changed) curve.bezier_handles = {
                    editor.handles[0].x, editor.handles[0].y, editor.handles[1].x, editor.handles[1].y};
            } else {
                DrawAimResponseCurveEditor("##legacy_curve", curve, canvas, &legacy_selected);
            }
            if (VisibleWeaponPageIsJusticeGuardian(weapon_page)) SyncJusticeGuardianAim(cfg);
            if (ImGui::Button("立即保存曲线", ImVec2(150*unit, 38*unit))) {
                CommitOverlayConfig(cfg, false);
                SaveCurrentOverlayConfigNow();
            }
        }
        EndCompactCard();
        ImGui::Unindent(side_margin);
        CommitOverlayConfig(cfg, state.auto_save);
        if (titan::codv::GetOverlayConfigVersion() != version_before) g_ui_edit_save_pending = true;
        return;
    }

    CommitOverlayConfig(cfg, state.auto_save);
}

// 扳机页状态行：把 RunTrigger 每帧发布的拦截原因翻成人话。运行态还没跑起来
// (刚开菜单/未进对局)时退化成配置层的静态判断，不假装知道运行时状况。
static const char* TriggerStatusCaption(bool ui_enabled, bool ui_auto_trigger) {
    using titan::codv::ETriggerBlockReason;
    const titan::codv::ControlRuntimeStatus rt =
        titan::codv::GetControlRuntimeStatusSnapshot();
    const uint64_t now_ms = GameState::NowMs();
    const bool fresh = rt.last_update_ms != 0 &&
                       (now_ms == 0 || now_ms < rt.last_update_ms ||
                        now_ms - rt.last_update_ms <= 1000);
    if (!fresh) {
        if (!ui_enabled) return "状态：扳机功能未启用";
        if (!ui_auto_trigger) return "状态：自动扳机未启用";
        return "状态：等待进入对局";
    }
    if (!rt.self_valid) return "状态：本机角色数据不可读（尚未进入对局）";
    switch (static_cast<ETriggerBlockReason>(rt.trigger_block_reason)) {
        case ETriggerBlockReason::None:
            return rt.trigger_hit ? "状态：检测命中，正在触发开火" : "状态：运行中，等待目标进入触发范围";
        case ETriggerBlockReason::Disabled:
            return ui_enabled ? "状态：自动扳机未启用" : "状态：扳机功能未启用";
        case ETriggerBlockReason::HeldItem:
            return "状态：当前武器不支持扳机功能";
        case ETriggerBlockReason::ClickModeOff:
            return "状态：点击输出已关闭，请开启本页内核触摸输出";
        case ETriggerBlockReason::TouchPathClosed:
            return "状态：内核触摸未就绪，正在等待驱动初始化";
        case ETriggerBlockReason::TouchOutputFailed:
            return "状态：驱动拒绝触摸输出，点击未成功发送";
        case ETriggerBlockReason::StopTrigger:
            return "状态：等待移动停止后触发开火";
        case ETriggerBlockReason::NoSpreadTrigger:
            return "状态：等待开镜稳定后触发开火";
    }
    return "状态：未知";
}

static void DrawTriggerModule(TitanMenuState& state) {

    // 扳机页控件较密集，仅在本页轻微缩小字体并收紧行内上下留白。
    // 开关尺寸仍保持原大小，触摸命中区也仍覆盖整行。
    const OverlayMetrics saved_trigger_metrics = g_overlay_metrics;
    g_overlay_metrics.row_pad_y *= 0.68f;
    constexpr float kTriggerPageFontScale = 0.88f;
    ImGui::SetWindowFontScale(kTriggerPageFontScale);

    CheatConfig cfg = titan::codv::GetOverlayConfigSnapshot();

    const int page = std::clamp(state.page, 0, kVisibleWeaponPageCount - 1);
    const int group_idx = VisibleWeaponPageToPrimaryGroup(page);
    cfg.trigger_weapon.use_group_config = true;
    cfg.trigger_weapon.ui_group = group_idx;
    TriggerCheats* trigger_cfg = &cfg.trigger_weapon.groups[static_cast<size_t>(group_idx)];

    ImVec2 avail = ImGui::GetContentRegionAvail();
    float side_margin = 0.0f, left_w = 0.0f, right_w = 0.0f, col_gap = 0.0f;
    CalcCenteredTwoColumnLayout(g_overlay_metrics, avail.x, 0.5f, 300.0f, 9999.0f, 300.0f, 1.0f,
                                &side_margin, &left_w, &right_w, &col_gap);

    PanelHeightBuilder trigger_left_height;
    // 基础扳机开关 + 骨骼判定四行 + 下方的判定范围开关，全部计入卡片高度。
    trigger_left_height.toggle((group_idx == static_cast<int>(EWeaponAimGroup::Sniper) ? 6 : 5) + 6)
                        .separator().spacer(0.20f)
                        .toggle(1).caption(1)
                        .custom(1.5f);
    PanelHeightBuilder trigger_right_height;
    trigger_right_height.slider(4)
                        .separator().section().spacer(0.20f)
                        .button(2).slider(1).toggle(1).custom(1.5f);
    float card_h = ImMax(trigger_left_height.build(), trigger_right_height.build());
    {
        const float bottom_margin = 16.0f * g_overlay_metrics.unit;
        card_h = ImMin(card_h, ImMax(120.0f * g_overlay_metrics.unit, avail.y - bottom_margin));
    }

    char title_buf[64];
    std::snprintf(title_buf, sizeof(title_buf), "%s扳机设置", kWeaponGroupsNav[page]);
    ImGui::Indent(side_margin);
    ImGui::BeginGroup();
    if (BeginCompactCard("##trg_left", title_buf, ICON_FA_BULLSEYE, ImVec2(left_w, card_h))) {
        const ImVec2 prev_sp_trl = ImGui::GetStyle().ItemSpacing;
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(prev_sp_trl.x, 0.0f));
        const bool trigger_switched_on =
            MiniToggle("启用扳机", &trigger_cfg->enabled) && trigger_cfg->enabled;
        const bool auto_switched_on =
            MiniToggle("自动扳机", &trigger_cfg->auto_trigger) && trigger_cfg->auto_trigger;
        const bool supports_touch = titan::driver::KernelDriverRequiresDedicatedTouch(
            titan::driver::GetKernelDriverConfig().kind);
        if (supports_touch && (trigger_switched_on || auto_switched_on)) {
            titan::codv::SelectTriggerTouchOutput(cfg, true);
        }
        bool trigger_touch = titan::codv::ChannelNeedsTouch(cfg.input.trigger);
        if (!supports_touch) ImGui::BeginDisabled();
        if (MiniToggle("内核触摸输出", &trigger_touch)) {
            titan::codv::SelectTriggerTouchOutput(cfg, trigger_touch);
        }
        if (!supports_touch) ImGui::EndDisabled();
        MiniToggle("磁性扳机", &trigger_cfg->magnetic_trigger);
        MiniToggle("释放时开火", &trigger_cfg->release_to_fire);
        MiniToggle("仅急停时触发", &trigger_cfg->stop_trigger);
        if (group_idx == static_cast<int>(EWeaponAimGroup::Sniper)) {
            MiniToggle("稳定后触发扳机", &trigger_cfg->no_spread_trigger);
        }
        int trigger_parts = SelectedTriggerBones(*trigger_cfg);
        bool trigger_head = (trigger_parts & 0x01) != 0;
        bool trigger_neck = (trigger_parts & 0x02) != 0;
        bool trigger_pelvis = (trigger_parts & 0x04) != 0;
        bool trigger_all_bones = trigger_parts == 0x7fff;
        if (MiniToggle("全身骨骼判定", &trigger_all_bones)) {
            trigger_parts = trigger_all_bones ? 0x7fff : 0;
            SetSelectedTriggerBones(*trigger_cfg, trigger_parts);
            g_ui_edit_save_pending = true;
        }
        if (trigger_all_bones) ImGui::BeginDisabled();
        if (MiniToggle("头部判定", &trigger_head)) {
            trigger_parts ^= 0x01;
            SetSelectedTriggerBones(*trigger_cfg, trigger_parts);
            g_ui_edit_save_pending = true;
        }
        if (MiniToggle("颈部判定", &trigger_neck)) {
            trigger_parts ^= 0x02;
            SetSelectedTriggerBones(*trigger_cfg, trigger_parts);
            g_ui_edit_save_pending = true;
        }
        if (MiniToggle("骨盆判定", &trigger_pelvis)) {
            trigger_parts ^= 0x04;
            SetSelectedTriggerBones(*trigger_cfg, trigger_parts);
            g_ui_edit_save_pending = true;
        }
        if (trigger_all_bones) ImGui::EndDisabled();

        UI::Spacer(6.0f);
        ImGui::Separator();
        UI::Spacer(6.0f);
        MiniToggle("显示扳机判定范围", &cfg.show_trigger_circle);
        // 扳机的闸门链过去只往 logcat 打 WARN,屏幕上什么都不显示,用户看到的就是
        // "开了扳机点了没反应"。这里把 RunTrigger 当帧的拦截原因直接摆出来。
        UI::Caption(TriggerStatusCaption(trigger_cfg->enabled, trigger_cfg->auto_trigger));

        ImGui::PopStyleVar();
    }
    EndCompactCard();
    ImGui::EndGroup();
    ImGui::SameLine(0.0f, col_gap);
    if (BeginCompactCard("##trg_right", "扳机参数", ICON_FA_SLIDERS, ImVec2(right_w, card_h))) {
        const ImVec2 prev_sp_trr = ImGui::GetStyle().ItemSpacing;
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(prev_sp_trr.x, 0.0f));
        MiniSlider("扳机判定范围", &trigger_cfg->trigger_radius_percent, 1.0f, 100.0f, "%.0f%%");
        int delay_ms = static_cast<int>(trigger_cfg->trigger_delay_ms);
        int fire_ms = static_cast<int>(trigger_cfg->fire_time_ms);
        int interval_ms = static_cast<int>(trigger_cfg->fire_interval_ms);
        if (MiniIntSlider("触发延迟", &delay_ms, 0, 500)) trigger_cfg->trigger_delay_ms = static_cast<uint32_t>(delay_ms);
        if (MiniIntSlider("按下时长", &fire_ms, 10, 1000)) trigger_cfg->fire_time_ms = static_cast<uint32_t>(fire_ms);
        if (MiniIntSlider("触发间隔", &interval_ms, 0, 500)) {
            trigger_cfg->fire_interval_ms = static_cast<uint32_t>(interval_ms);
        }
        UI::Spacer(6.0f);
        ImGui::Separator();
        UI::Spacer(6.0f);
        UI::SectionTitle("触摸位置");
        UI::Spacer(4.0f);
        // 与「设置 › 触摸调整」是同一份配置,搬到扳机页省得为了挪开火点来回切页。
        // 这两个是两个不同的点:触摸位置=自瞄/压枪滑动的落点(默认在左摇杆附近),
        // 开火点=扳机点击的开火键(默认在右下)。校准界面会把另一个点画成灰色虚影。
        if (UI::SecondaryButton("校准自瞄落点",
                                ImVec2(0.0f, 38.0f * g_overlay_metrics.unit))) {
            CommitOverlayConfig(cfg, state.auto_save);
            StartTouchPointCalibration(CalibrationKind::TouchPoint);
        }
        if (UI::SecondaryButton("校准触发落点",
                                ImVec2(0.0f, 38.0f * g_overlay_metrics.unit))) {
            CommitOverlayConfig(cfg, state.auto_save);
            StartTouchPointCalibration(CalibrationKind::FirePosition);
        }
        MiniSlider("触摸区域大小", &cfg.touch.touch_range, 20.0f, 600.0f, "%.0fpx");
        MiniToggle("隐藏触摸范围圈", &cfg.touch.hide_touch_range_circle);
        ImGui::PopStyleVar();
    }
    EndCompactCard();
    ImGui::Unindent(side_margin);

    if (VisibleWeaponPageIsJusticeGuardian(page)) {
        SyncJusticeGuardianTrigger(cfg);
    }
    ImGui::SetWindowFontScale(1.0f);
    g_overlay_metrics = saved_trigger_metrics;
    CommitOverlayConfig(cfg, state.auto_save);
}

static float DrawPlayerRosterBadge(ImDrawList* dl,
                                   ImFont* font,
                                   float font_size,
                                   ImVec2 pos,
                                   const char* text,
                                   const ImVec4& fill,
                                   const ImVec4& text_col,
                                   float unit) {
    if (!dl || !font || !text || !text[0]) {
        return 0.0f;
    }
    const ImVec2 ts = CalcStaticTextSizeCached(font, font_size, text);
    const float pad_x = 6.0f * unit;
    const float pad_y = 2.0f * unit;
    const float h = ts.y + pad_y * 2.0f;
    const float w = ts.x + pad_x * 2.0f;
    const float radius = h * 0.5f;
    const ImVec2 mn = pos;
    const ImVec2 mx(pos.x + w, pos.y + h);
    dl->AddRectFilled(mn, mx, ColorU32(fill, 0.92f), radius);
    dl->AddRect(mn, mx, ColorU32(text_col, 0.28f), radius, 0, 1.0f);
    dl->AddText(font, font_size,
                SnapText(ImVec2(mn.x + pad_x, mn.y + pad_y)),
                ColorU32(text_col, 0.98f),
                text);
    return w;
}

static void DrawPlayerRosterRow(const titan::codv::PlayerRosterEntry& player,
                                int row_index,
                                float row_h,
                                float row_gap) {
    const OverlayMetrics& m = g_overlay_metrics;
    const float width = ImMax(1.0f, ImGui::GetContentRegionAvail().x);
    ImGui::Dummy(ImVec2(width, row_h));

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 row_min = ImGui::GetItemRectMin();
    const ImVec2 row_max = ImGui::GetItemRectMax();
    const ImVec4 side_color = player.is_self ? UI::T.accent
                              : player.is_teammate ? UI::T.success
                                                   : UI::T.danger;
    const ImVec4 bg_color = player.is_self ? UI::T.accent_soft
                            : ((row_index & 1) != 0 ? UI::T.surface_alt : UI::T.surface);
    const float radius = 10.0f * m.unit;

    dl->AddRectFilled(row_min, row_max, ColorU32(bg_color, player.is_self ? 0.48f : 0.40f),
                      radius);
    dl->AddRect(row_min, row_max, ColorU32(side_color, 0.22f), radius, 0, 1.0f);
    dl->AddRectFilled(row_min, ImVec2(row_min.x + 3.5f * m.unit, row_max.y),
                      ColorU32(side_color, 0.94f), 1.8f * m.unit,
                      ImDrawFlags_RoundCornersLeft);

    const char* side_label = player.is_self ? "自己" : (player.is_teammate ? "队友" : "敌人");
    const char* player_name = !player.player_name.empty()
        ? player.player_name.c_str()
        : (player.is_bot ? "机器人" : "未知玩家");
    const char* hero_name = codv::id_catalog::LookupHeroDisplayName(player.hero_id);
    if (!hero_name || !hero_name[0]) {
        hero_name = "未知特工";
    }
    const char* weapon_name = titan::codv::EspAssetManager::instance().GetWeaponName(player.weapon_id);
    if (!weapon_name || !weapon_name[0]) {
        weapon_name = player.weapon_id > 0 ? "未知武器" : "无武器";
    }

    // Zenith-style primary line: [side] [hero] name  uid:...
    char primary[192]{};
    if (player.is_bot) {
        std::snprintf(primary, sizeof(primary), "[%s] [%s] %s  [机器人]",
                      side_label, hero_name, player_name);
    } else if (player.uid > 0) {
        std::snprintf(primary, sizeof(primary), "[%s] [%s] %s  uid:%lld",
                      side_label, hero_name, player_name,
                      static_cast<long long>(player.uid));
    } else {
        std::snprintf(primary, sizeof(primary), "[%s] [%s] %s",
                      side_label, hero_name, player_name);
    }

    // Secondary: weapon / distance / spike
    char secondary[160]{};
    {
        const int hp_cur = static_cast<int>(std::lround(player.current_hp));
        const int hp_max = static_cast<int>(std::lround(
            player.max_hp > 0.5f ? player.max_hp : player.current_hp));
        const int armor_i = static_cast<int>(std::lround(player.armor));
        if (player.max_hp > 0.5f || player.current_hp > 0.5f) {
            if (player.has_distance) {
                std::snprintf(secondary, sizeof(secondary),
                              "生命值 %d/%d  ·  护甲 %d  ·  %s  ·  %.1fm%s",
                              hp_cur, hp_max, armor_i, weapon_name, player.distance_m,
                              player.has_spike ? "  ·  携带爆能器" : "");
            } else {
                std::snprintf(secondary, sizeof(secondary),
                              "生命值 %d/%d  ·  护甲 %d  ·  %s%s",
                              hp_cur, hp_max, armor_i, weapon_name,
                              player.has_spike ? "  ·  携带爆能器" : "");
            }
        } else if (player.has_distance) {
            std::snprintf(secondary, sizeof(secondary),
                          "%s  ·  %s  ·  %.1fm%s",
                          player.is_alive ? "存活" : "已淘汰",
                          weapon_name, player.distance_m,
                          player.has_spike ? "  ·  携带爆能器" : "");
        } else {
            std::snprintf(secondary, sizeof(secondary),
                          "%s  ·  %s%s",
                          player.is_alive ? "存活" : "已淘汰",
                          weapon_name,
                          player.has_spike ? "  ·  携带爆能器" : "");
        }
    }

    ImFont* font = ImGui::GetFont();
    const float avatar_d = 40.0f * m.unit;
    const float avatar_x = row_min.x + 10.0f * m.unit;
    const float avatar_y = row_min.y + (row_h - avatar_d) * 0.5f;
    const ImVec2 avatar_c(avatar_x + avatar_d * 0.5f, avatar_y + avatar_d * 0.5f);

    // Avatar circle (hero portrait) — fallback to monogram if texture missing.
    bool drew_avatar = false;
    if (const titan::codv::EspTextureAsset* avatar =
            titan::codv::EspAssetManager::instance().GetHeroAvatar(player.hero_id)) {
        if (avatar->valid()) {
            ESP::DrawHeadIconPortrait(dl,
                                      avatar_c,
                                      avatar_d * 0.5f,
                                      (ImTextureID)avatar->texture_id,
                                      static_cast<int>(avatar->width),
                                      static_cast<int>(avatar->height));
            drew_avatar = true;
        }
    }
    if (!drew_avatar) {
        dl->AddCircleFilled(avatar_c, avatar_d * 0.5f, ColorU32(side_color, 0.22f), 32);
        dl->AddCircle(avatar_c, avatar_d * 0.5f, ColorU32(side_color, 0.70f), 32, 1.5f * m.unit);
        char mono[8]{};
        if (hero_name && hero_name[0]) {
            // First UTF-8 code unit cluster for monogram (1-3 bytes for CJK/latin).
            const unsigned char c0 = static_cast<unsigned char>(hero_name[0]);
            if (c0 < 0x80) {
                mono[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(hero_name[0])));
                mono[1] = '\0';
            } else if ((c0 & 0xE0) == 0xC0 && hero_name[1]) {
                mono[0] = hero_name[0];
                mono[1] = hero_name[1];
                mono[2] = '\0';
            } else if ((c0 & 0xF0) == 0xE0 && hero_name[1] && hero_name[2]) {
                mono[0] = hero_name[0];
                mono[1] = hero_name[1];
                mono[2] = hero_name[2];
                mono[3] = '\0';
            } else {
                mono[0] = '?';
                mono[1] = '\0';
            }
        } else {
            mono[0] = '?';
            mono[1] = '\0';
        }
        const float mono_size = ImGui::GetFontSize() * 0.78f;
        const ImVec2 mono_sz = CalcStaticTextSizeCached(font, mono_size, mono);
        dl->AddText(font, mono_size,
                    SnapText(ImVec2(avatar_c.x - mono_sz.x * 0.5f, avatar_c.y - mono_sz.y * 0.5f)),
                    ColorU32(side_color, 0.95f), mono);
    }
    // Side ring tint over avatar.
    dl->AddCircle(avatar_c, avatar_d * 0.5f + 1.2f * m.unit,
                  ColorU32(side_color, player.is_alive ? 0.85f : 0.35f), 36, 1.6f * m.unit);

    const float text_x = avatar_x + avatar_d + 9.0f * m.unit;
    const float right_pad = 8.0f * m.unit;
    const float stats_w = 138.0f * m.unit;
    const float text_right = row_max.x - right_pad - stats_w;
    const float name_size = ImGui::GetFontSize() * 0.82f;
    const float detail_size = ImGui::GetFontSize() * 0.68f;
    const float badge_size = ImGui::GetFontSize() * 0.58f;
    const float text_top = row_min.y + 7.0f * m.unit;

    // Right-side numeric summary (局内 HP / 甲 / 距离)
    {
        char hp_txt[32]{};
        char ar_txt[32]{};
        if (player.max_hp > 0.5f || player.current_hp > 0.5f) {
            std::snprintf(hp_txt, sizeof(hp_txt), "%d",
                          static_cast<int>(std::lround(player.current_hp)));
        } else {
            std::snprintf(hp_txt, sizeof(hp_txt), "%s", player.is_alive ? "--" : "0");
        }
        std::snprintf(ar_txt, sizeof(ar_txt), "%d",
                      static_cast<int>(std::lround(player.armor)));

        const float stats_x = row_max.x - right_pad - stats_w;
        const float value_size = ImGui::GetFontSize() * 0.96f;
        const float label_size = ImGui::GetFontSize() * 0.70f;
        const ImVec4 hp_col = !player.is_alive ? UI::T.muted
            : (player.current_hp <= 30.0f ? UI::T.danger
               : (player.current_hp <= 70.0f ? UI::T.warn : UI::T.success));

        dl->AddRectFilled(ImVec2(stats_x, row_min.y + 6.0f * m.unit),
                          ImVec2(row_max.x - right_pad, row_max.y - 6.0f * m.unit),
                          ColorU32(UI::T.surface, 0.62f), 8.0f * m.unit);

        const float col0 = stats_x + 8.0f * m.unit;
        const float col1 = stats_x + stats_w * 0.52f;
        const float y = row_min.y + 12.0f * m.unit;

        dl->AddText(font, label_size, SnapText(ImVec2(col0, y)), ColorU32(UI::T.muted, 0.92f), "状态");
        dl->AddText(font, value_size, SnapText(ImVec2(col0, y + label_size + 1.0f * m.unit)),
                    ColorU32(hp_col, 0.98f), hp_txt);
        dl->AddText(font, label_size, SnapText(ImVec2(col1, y)), ColorU32(UI::T.muted, 0.92f), "护甲");
        dl->AddText(font, value_size, SnapText(ImVec2(col1, y + label_size + 1.0f * m.unit)),
                    ColorU32(player.armor > 0.5f ? UI::T.accent : UI::T.muted, 0.98f), ar_txt);

        if (player.has_distance) {
            char dist_txt[24]{};
            std::snprintf(dist_txt, sizeof(dist_txt), "%.0fm", player.distance_m);
            const float dist_size = ImGui::GetFontSize() * 0.66f;
            const ImVec2 dist_sz = CalcStaticTextSizeCached(font, dist_size, dist_txt);
            dl->AddText(font, dist_size,
                        SnapText(ImVec2(stats_x + (stats_w - dist_sz.x) * 0.5f,
                                row_max.y - 8.0f * m.unit - dist_sz.y)),
                        ColorU32(UI::T.muted, 0.95f), dist_txt);
        }
    }

    // Primary + secondary text with clip
    const ImVec2 text_clip_min(text_x, row_min.y);
    const ImVec2 text_clip_max(text_right - 6.0f * m.unit, row_max.y);
    const float primary_size = FitTextSize(
        font, primary, name_size, ImMax(16.0f * m.unit, text_clip_max.x - text_x), 0.48f);
    dl->PushClipRect(text_clip_min, text_clip_max, true);
    dl->AddText(font, primary_size, SnapText(ImVec2(text_x, text_top)),
                ColorU32(player.is_alive ? UI::T.text : UI::T.muted, 0.96f), primary);
    dl->AddText(font, detail_size,
                SnapText(ImVec2(text_x, text_top + primary_size + 3.0f * m.unit)),
                ColorU32(UI::T.muted, 0.92f), secondary);
    dl->PopClipRect();

    // Bottom annotation chips: side / bot / dead / spike
    float chip_x = text_x;
    const float chip_y = row_max.y - 18.0f * m.unit - badge_size;
    chip_x += DrawPlayerRosterBadge(dl, font, badge_size, ImVec2(chip_x, chip_y),
                                    side_label, side_color, ImVec4(1, 1, 1, 1), m.unit) +
              5.0f * m.unit;
    if (player.is_bot) {
        chip_x += DrawPlayerRosterBadge(dl, font, badge_size, ImVec2(chip_x, chip_y),
                                        "机器人", UI::T.warn, ImVec4(0.12f, 0.10f, 0.05f, 1), m.unit) +
                  5.0f * m.unit;
    } else {
        chip_x += DrawPlayerRosterBadge(dl, font, badge_size, ImVec2(chip_x, chip_y),
                                        "存活玩家", UI::T.success, ImVec4(0.05f, 0.12f, 0.08f, 1), m.unit) +
                  5.0f * m.unit;
    }
    if (!player.is_alive) {
        chip_x += DrawPlayerRosterBadge(dl, font, badge_size, ImVec2(chip_x, chip_y),
                                        "已淘汰", UI::T.muted, ImVec4(0.95f, 0.95f, 0.95f, 1), m.unit) +
                  5.0f * m.unit;
    }
    if (player.has_spike) {
        chip_x += DrawPlayerRosterBadge(dl, font, badge_size, ImVec2(chip_x, chip_y),
                                        "携带爆能器", UI::T.danger, ImVec4(1, 1, 1, 1), m.unit) +
                  5.0f * m.unit;
    }
    (void)chip_x;

    if (row_gap > 0.0f) {
        ImGui::Dummy(ImVec2(width, row_gap));
    }
}

static void DrawPlayerRosterGroupHeader(const char* label, int count, const ImVec4& color) {
    const OverlayMetrics& m = g_overlay_metrics;
    const float width = ImMax(1.0f, ImGui::GetContentRegionAvail().x);
    const float height = 24.0f * m.unit;
    ImGui::Dummy(ImVec2(width, height));

    char title[48]{};
    std::snprintf(title, sizeof(title), "%s  %d", label, count);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImFont* font = ImGui::GetFont();
    const float font_size = ImGui::GetFontSize() * 0.70f;
    const ImVec2 mn = ImGui::GetItemRectMin();
    const ImVec2 mx = ImGui::GetItemRectMax();
    const ImVec2 title_size = CalcStaticTextSizeCached(font, font_size, title);
    const float text_y = mn.y + (height - title_size.y) * 0.5f;
    const float line_y = (mn.y + mx.y) * 0.5f;
    const float text_x = mn.x + 2.0f * m.unit;
    dl->AddCircleFilled(ImVec2(text_x + 3.0f * m.unit, line_y), 3.2f * m.unit,
                        ColorU32(color, 0.95f), 12);
    dl->AddText(font, font_size, SnapText(ImVec2(text_x + 12.0f * m.unit, text_y)),
                ColorU32(color, 0.94f), title);
    dl->AddLine(ImVec2(text_x + 12.0f * m.unit + title_size.x + 10.0f * m.unit, line_y),
                ImVec2(mx.x - 2.0f * m.unit, line_y),
                ColorU32(color, 0.28f), 1.0f);
}

static void DrawPlayerRosterCard(float width, float height) {
    const titan::codv::PlayerRosterSnapshot& roster = titan::codv::GetPlayerRosterSnapshot();
    // BeginChild starts at CompactCard's inner cursor. Keep the roster's own
    // content aligned with that cursor and prevent the global 12u ItemSpacing
    // from being added on top of the explicit row gaps below.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
    const float list_h = ImMax(1.0f,
                               height - g_overlay_metrics.title_overhang -
                                     g_overlay_metrics.panel_pad_y * 2.0f);
    ImGui::BeginChild("##player_roster_scroll", ImVec2(width, list_h), false,
                      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar |
                          ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::SetCursorPosX(0.0f);

    if (roster.players.empty()) {
        const char* empty_text = "暂无玩家数据";
        const ImVec2 text_size = ImGui::CalcTextSize(empty_text);
        const ImVec2 avail = ImGui::GetContentRegionAvail();
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImMax(0.0f, (avail.x - text_size.x) * 0.5f));
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + ImMax(0.0f, (avail.y - text_size.y) * 0.42f));
        ImGui::TextColored(UI::T.muted, "%s", empty_text);
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        return;
    }

    int friendly_count = 0;
    int enemy_count = 0;
    int alive_enemy = 0;
    for (const auto& player : roster.players) {
        if (player.is_self || player.is_teammate) {
            ++friendly_count;
        } else {
            ++enemy_count;
            if (player.is_alive) {
                ++alive_enemy;
            }
        }
    }

    // Summary strip: 我方/敌方/存活敌
    {
        const OverlayMetrics& mm = g_overlay_metrics;
        char summary[96]{};
        std::snprintf(summary, sizeof(summary),
                      "玩家 %d  ·  我方 %d  ·  敌方 %d  ·  存活 %d",
                      static_cast<int>(roster.players.size()),
                      friendly_count, enemy_count, alive_enemy);
        ImFont* font = ImGui::GetFont();
        const float fs = ImGui::GetFontSize() * 0.70f;
        const ImVec2 ts = CalcStaticTextSizeCached(font, fs, summary);
        ImGui::Dummy(ImVec2(ImMax(1.0f, ImGui::GetContentRegionAvail().x),
                             ts.y + 6.0f * mm.unit));
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 mn = ImGui::GetItemRectMin();
        const ImVec2 mx = ImGui::GetItemRectMax();
        dl->AddRectFilled(mn, mx, ColorU32(UI::Opaque(UI::T.track)), 8.0f * mm.unit);
        dl->AddText(font, fs,
                    SnapText(ImVec2(mn.x + 10.0f * mm.unit,
                           mn.y + (mx.y - mn.y - ts.y) * 0.5f)),
                    ColorU32(UI::T.muted, 0.95f), summary);
        ImGui::Dummy(ImVec2(0.0f, 2.0f * mm.unit));
    }

    // 5v5 is presented as two independent columns. Each child owns its width
    // and clip region, so the enemy team can never push the friendly team below
    // the visible card or get collapsed into one long row.
    const float team_gap = 10.0f * g_overlay_metrics.unit;
    const float team_w = ImMax(1.0f,
                               (ImGui::GetContentRegionAvail().x - team_gap) * 0.5f);
    const float team_h = ImMax(1.0f, ImGui::GetContentRegionAvail().y);
    const ImGuiWindowFlags team_flags = ImGuiWindowFlags_NoBackground |
                                        ImGuiWindowFlags_NoScrollbar |
                                        ImGuiWindowFlags_NoScrollWithMouse;

    auto draw_team = [&](const char* id,
                         const char* label,
                         const ImVec4& color,
                         bool friendly,
                         int total_count) {
        const int shown_count = std::min(total_count, 5);
        ImGui::BeginChild(id, ImVec2(team_w, team_h), false, team_flags);
        ImGui::SetCursorPosX(0.0f);
        DrawPlayerRosterGroupHeader(label, shown_count, color);
        const int layout_slots = 5;
        const float header_h = 24.0f * g_overlay_metrics.unit;
        const float row_gap = 6.0f * g_overlay_metrics.unit;
        const float row_h = shown_count > 0
            ? ImMax(52.0f * g_overlay_metrics.unit,
                    (team_h - header_h - row_gap * static_cast<float>(layout_slots - 1)) /
                        static_cast<float>(layout_slots))
            : 0.0f;
        int team_index = 0;
        for (const auto& player : roster.players) {
            const bool belongs = friendly
                ? (player.is_self || player.is_teammate)
                : (!player.is_self && !player.is_teammate);
            if (!belongs || team_index >= 5) {
                continue;
            }
            const int row = team_index++;
            DrawPlayerRosterRow(player, row, row_h,
                                row + 1 < layout_slots ? row_gap : 0.0f);
        }
        if (team_index == 0) {
            UI::Caption(friendly ? "暂无我方玩家" : "暂无敌方玩家");
        }
        ImGui::EndChild();
    };

    draw_team("##roster_friendly", "我方玩家", UI::T.success,
              true, friendly_count);
    ImGui::SameLine(0.0f, team_gap);
    draw_team("##roster_enemy", "敌方玩家", UI::T.danger,
               false, enemy_count);
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
}

static void DrawVisualPanel(TitanMenuState& state) {

    CheatConfig cfg = titan::codv::GetOverlayConfigSnapshot();
    const int page = state.page;

    if (page == 0) {
        ResetPanelControlWidth();
        const OverlayMetrics saved_metrics = g_overlay_metrics;
        const float unit = saved_metrics.unit;
        // Scoped spacing keeps the other pages' existing geometry intact.
        g_overlay_metrics.panel_pad_x = 20.0f * unit;
        g_overlay_metrics.panel_pad_y = 20.0f * unit;
        g_overlay_metrics.card_header_h = 48.0f * unit;
        g_overlay_metrics.title_overhang = 56.0f * unit;
        auto draw_card = [&](const char* id, const char* title, const char* icon,
                             float width, auto&& content) {
            // EndCompactCard measures the real body, including wrapped captions.
            const float min_height = g_overlay_metrics.title_overhang +
                                     g_overlay_metrics.panel_pad_y * 2.0f;
            if (BeginCompactCard(id, title, icon, ImVec2(width, min_height))) {
                content();
                // Row helpers may end with SetCursorScreenPos rather than an item.
                ImGui::Dummy(ImVec2(0.0f, 0.0f));
            }
            EndCompactCard();
        };

        auto outline = [&]() {
            DenseVisualRow("玩家方框", &cfg.player.draw_box,
                                      cfg.player.box_color.data(),
                                      cfg.player.cover_box_color.data());
            DenseVisualRow("玩家骨骼", &cfg.player.draw_bone,
                                      cfg.player.bone_color.data(),
                                      cfg.player.cover_bone_color.data());
            DenseVisualRow("射线", &cfg.player.draw_snap_line,
                                      cfg.player.snap_line_color.data(),
                                      cfg.player.cover_snap_line_color.data());
            DenseVisualRow("生命值", &cfg.player.draw_blood,
                                      cfg.player.health_color.data(),
                                      cfg.player.cover_health_color.data());
            DenseVisualRow("护甲", &cfg.player.draw_armor,
                                      cfg.player.armor_color.data(),
                                      cfg.player.cover_armor_color.data());
        };

        auto identity = [&]() {
            DenseVisualRow("特工图标", &cfg.player.draw_head_icon);
            DenseVisualRow("玩家名称", &cfg.player.draw_player_name,
                                      cfg.player.name_color.data());
            DenseVisualRow("玩家距离", &cfg.player.draw_distance,
                                      cfg.player.distance_color.data(),
                                      cfg.player.cover_info_color.data());
            DenseVisualRow("机器人标记", &cfg.player.draw_ai_label,
                                      cfg.player.ai_color.data());
            DenseVisualRow("武器图标", &cfg.player.draw_weapon_icon,
                                      cfg.player.weapon_color.data());
            DenseVisualRow("弹药数量", &cfg.player.draw_ammo);
            DenseVisualRow("敌人预警", &cfg.misc.early_warning);
        };

        auto skills = [&]() {
            WorldListRow("闪光技能", &cfg.skill.flash,
                         cfg.skill.flash_enemy_color.data(),
                         cfg.skill.flash_team_color.data());
            WorldListRow("伤害技能", &cfg.skill.damage,
                         cfg.skill.damage_enemy_color.data(),
                         cfg.skill.damage_team_color.data());
            WorldListRow("辅助技能", &cfg.skill.utility,
                         cfg.skill.utility_enemy_color.data(),
                         cfg.skill.utility_team_color.data());
            WorldListRow("烟雾技能", &cfg.skill.smoke,
                         cfg.skill.smoke_enemy_color.data(),
                         cfg.skill.smoke_team_color.data());
        };

        auto objects = [&]() {
            WorldListRow("可破坏物体", &cfg.skill.destroyable,
                         cfg.skill.destroyable_enemy_color.data(),
                         cfg.skill.destroyable_team_color.data());
            WorldListRow("掉落武器", &cfg.skill.pickup_weapon,
                         cfg.skill.pickup_weapon_color.data(), nullptr);
            WorldListRow("壹绝球体", &cfg.skill.iso_ball);
            WorldListRow("经验球", &cfg.skill.exp_ball);
            WorldCompactSlider("标注文字大小", &cfg.skill.text_size,
                               8.0f, 48.0f, "%.0fpx");
        };

        auto spike_marker = [&]() {
            WorldPlainToggleRow("爆能器世界标记", &cfg.world.draw_spike);
            WorldPlainToggleRow("爆能器使用图标", &cfg.world.spike_icon);
            WorldPlainToggleRow("爆能器距离", &cfg.world.spike_distance);
            WorldPlainToggleRow("标记爆能器携带者",
                                &cfg.player.draw_spike_marker);
            WorldPlainToggleRow("高亮携带者",
                                &cfg.player.spike_carrier_red_name);
            WorldCompactSlider("爆能器标记大小", &cfg.world.spike_size,
                               8.f, 60.f, "%.0fpx");
        };

        auto spike_panel = [&]() {
            WorldPlainToggleRow("爆能器状态面板", &cfg.world.draw_spike_status);
            WorldPlainToggleRow("爆能器倒计时", &cfg.world.draw_spike_countdown);
            WorldCompactSlider("爆能器面板缩放", &cfg.world.spike_panel_scale,
                               .85f, 1.35f, "%.2f");
            UI::Spacer(8.0f * unit);
            if (ImGui::Button("重置爆能器面板位置",
                              ImVec2(g_panel_control_width, 40.0f * unit))) {
                cfg.world.spike_panel_x = cfg.world.spike_panel_y = -1.f;
            }
            UI::Spacer(8.0f * unit);
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + g_panel_control_width);
            UI::Caption("开菜单后可拖动计时面板，松手自动保存");
            ImGui::PopTextWrapPos();
        };

        auto entities = [&]() {
            WorldPlainToggleRow("显示实体模型",
                                &cfg.world.debug_show_model);
            WorldPlainToggleRow("显示实体类名",
                                &cfg.world.debug_show_class);
        };

        DrawWorkbenchCards(ImGui::GetContentRegionAvail().x, unit, 7, [&](int index, float width) {
            switch (index) {
                case 0: draw_card("##visual_outline", "轮廓与状态", ICON_FA_DRAW_POLYGON, width, outline); break;
                case 1: draw_card("##visual_identity", "识别与装备", ICON_FA_USERS, width, identity); break;
                case 2: draw_card("##visual_skills", "技能标注", ICON_FA_GLOBE, width, skills); break;
                case 3: draw_card("##visual_objects", "场景物体", ICON_FA_CUBE, width, objects); break;
                case 4: draw_card("##visual_spike_marker", "爆能器标记", ICON_FA_LOCATION_CROSSHAIRS, width, spike_marker); break;
                case 5: draw_card("##visual_spike_panel", "爆能器面板", ICON_FA_BULLSEYE, width, spike_panel); break;
                case 6: draw_card("##visual_entities", "实体调试", ICON_FA_CUBE, width, entities); break;
            }
        });
        g_overlay_metrics = saved_metrics;
        ResetPanelControlWidth();
        CommitOverlayConfig(cfg, state.auto_save);
        return;
    }
    if (page == 1) {
        ResetPanelControlWidth();
        const OverlayMetrics& mm = g_overlay_metrics;
        const ImVec2 avail = ImGui::GetContentRegionAvail();
        // Match the visibility-preview card's left edge: it uses the shared
        // fixed 8u content inset rather than centering a capped-width card.
        const float side_margin = 8.0f * mm.unit;
        const float roster_w = ImMax(1.0f,
                                     ImMin(avail.x - side_margin, 1040.0f * mm.unit));
        // A 5v5 roster needs the whole page: two group headers, the summary
        // strip, and ten compact rows. The old 620u ceiling guaranteed that the
        // lower team was clipped on normal landscape displays.
        const float roster_h = ImMax(60.0f, avail.y - 2.0f * mm.unit);

        ImGui::Indent(side_margin);
        if (BeginCompactCard("##visual_player_roster", "玩家列表", ICON_FA_USERS,
                             ImVec2(roster_w, roster_h))) {
            DrawPlayerRosterCard(g_panel_control_width, roster_h);
        }
        EndCompactCard();
        ImGui::Unindent(side_margin);
        return;
    }
}

// This row lives outside the scroll child; notices never cover a control.
static void DrawInlineSaveStatus(const ImVec2& min, const ImVec2& size, float unit) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddLine(min, ImVec2(min.x + size.x, min.y), ColorU32(UI::T.divider));
    const bool persistent = g_save_notice_tone == OverlayNoticeTone::Error;
    if (!g_save_notice_label[0] || (!persistent && ImGui::GetTime() >= g_save_notice_until)) return;
    ImVec4 tone = UI::T.success;
    switch (g_save_notice_tone) {
        case OverlayNoticeTone::Info: tone = UI::T.accent; break;
        case OverlayNoticeTone::Warning: tone = UI::T.warn; break;
        case OverlayNoticeTone::Error: tone = UI::T.danger; break;
        default: break;
    }
    const float alpha = ImGui::GetStyle().Alpha;
    const float font_size = ImGui::GetFontSize() * 0.72f;
    const ImVec2 text_min(min.x + 4.0f * unit, min.y + 5.0f * unit);
    dl->PushClipRect(min, ImVec2(min.x + size.x, min.y + size.y), true);
    dl->AddText(ImGui::GetFont(), font_size, SnapText(text_min), ColorU32(tone, alpha),
                g_save_notice_label, nullptr, ImMax(1.0f, size.x - 8.0f * unit));
    dl->PopClipRect();
}

static void DrawSystemPanel(TitanMenuState& state) {
    CheatConfig cfg = titan::codv::GetOverlayConfigSnapshot();
    float half_w, full_w, row_h, gap;
    BeginCardGrid(&half_w, &full_w, &row_h, &gap);

    ImVec2 avail = ImGui::GetContentRegionAvail();
    float side_margin = 0.0f;
    float left_w = 0.0f;
    float right_w = 0.0f;
    float col_gap = 0.0f;
    CalcCenteredTwoColumnLayout(g_overlay_metrics, avail.x, 0.5f, 300.0f, 9999.0f,
                                300.0f, 1.0f, &side_margin, &left_w, &right_w,
                                &col_gap);

        PanelHeightBuilder aux_left_height;
        aux_left_height.slider(3).toggle(1).button(1).spacer(0.15f);
        PanelHeightBuilder aux_right_height;
        aux_right_height.toggle(3).combo(1);

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                            ImVec2(ImGui::GetStyle().ItemSpacing.x, 0.0f));
        float aux_h = ImMax(aux_left_height.build(), aux_right_height.build());
        ImGui::PopStyleVar();

        const float bottom_margin = 16.0f * g_overlay_metrics.unit;
        aux_h = ImMin(aux_h, ImMax(120.0f * g_overlay_metrics.unit, avail.y - bottom_margin));
        const float aux_left_h = aux_h;
        const float aux_right_h = aux_h;
        ImGui::Indent(side_margin);
        ImGui::BeginGroup();
        if (BeginCompactCard("##settings_aux_left", "界面设置", ICON_FA_SLIDERS, ImVec2(left_w, aux_left_h))) {
            const ImVec2 prev_sp_l = ImGui::GetStyle().ItemSpacing;
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(prev_sp_l.x, 0.0f));
            float render_fps = static_cast<float>(std::clamp(cfg.misc.fps, 30, 240));
            if (PanelSliderFloat("绘制帧率", &render_fps, 30.0f, 240.0f, "%.0f", 1.0f)) {
                cfg.misc.fps = std::clamp(static_cast<int>(std::round(render_fps)), 30, 240);
            }
            static bool s_dpi_slider_active = false;
            static float s_dpi_pending = 1.0f;
            if (!s_dpi_slider_active) {
                s_dpi_pending = ImClamp(state.menu_scale, 80.0f, 160.0f) / 100.0f;
            }
            if (PanelSliderFloat("界面缩放", &s_dpi_pending, 0.80f, 1.60f, "%.2f", 0.01f)) {
                s_dpi_slider_active = true;
            }
            const bool dpi_now_active = ImGui::IsItemActive();
            if (dpi_now_active) {
                ImDrawList* fg = ImGui::GetForegroundDrawList();
                const ImVec2 rmin = ImGui::GetItemRectMin();
                const ImVec2 rmax = ImGui::GetItemRectMax();
                const float hint_unit = g_overlay_metrics.unit;
                ImFont* hint_font = ImGui::GetFont();
                const float hint_fs = ImGui::GetFontSize() * 0.80f;
                char hint[48];
                std::snprintf(hint, sizeof(hint), "%.2f · 松开后应用", s_dpi_pending);
                const ImVec2 ts = hint_font->CalcTextSizeA(hint_fs, FLT_MAX, 0.0f, hint);
                const float hpad_x = 12.0f * hint_unit;
                const float hpad_y = 7.0f * hint_unit;
                const ImVec2 bb_min((rmin.x + rmax.x - ts.x) * 0.5f - hpad_x,
                                    rmin.y - ts.y - hpad_y * 2.0f - 8.0f * hint_unit);
                const ImVec2 bb_max(bb_min.x + ts.x + hpad_x * 2.0f,
                                    bb_min.y + ts.y + hpad_y * 2.0f);
                const float bb_r = g_overlay_metrics.r_ctl;
                fg->AddRectFilled(ImVec2(bb_min.x + 1.5f, bb_min.y + 2.5f),
                                  ImVec2(bb_max.x + 1.5f, bb_max.y + 2.5f),
                                  ColorU32(ImVec4(0.0f, 0.0f, 0.0f, 1.0f), 0.16f), bb_r);
                fg->AddRectFilled(bb_min, bb_max, ColorU32(UI::Opaque(UI::T.surface_alt)), bb_r);
                fg->AddRect(bb_min, bb_max, ColorU32(UI::Opaque(UI::T.accent)), bb_r, 0, 1.0f);
                fg->AddText(hint_font, hint_fs,
                            SnapText(ImVec2(bb_min.x + hpad_x, bb_min.y + hpad_y)),
                            ColorU32(UI::T.text, 0.96f), hint);
            }
            if (ImGui::IsItemDeactivatedAfterEdit()) {
                state.menu_scale = ImClamp(s_dpi_pending, 0.80f, 1.60f) * 100.0f;
                SaveUiPrefs(state);
            }
            s_dpi_slider_active = dpi_now_active;
            float island_offset_y = cfg.misc.dynamic_island_offset_y;
            if (PanelSliderFloat("WBC 状态栏位置", &island_offset_y, -120.0f, 240.0f, "%.0f", 1.0f)) {
                cfg.misc.dynamic_island_offset_y = ImClamp(island_offset_y, -120.0f, 240.0f);
            }
            PanelToggleSwitch("WBC 状态栏", "关闭", "开启", &cfg.misc.dynamic_island);
            UI::Spacer(6.0f);
            if (PanelActionRow("##reacquire_process", ICON_FA_ROTATE, "重新获取游戏进程", "进程扫描", false, false)) {
                GameState::Reset();
            }
            ImGui::PopStyleVar();  // 配对 line 4319 push 的 ItemSpacing.y=0
        }
        EndCompactCard();
        ImGui::EndGroup();
        ImGui::SameLine(0.0f, col_gap);
        if (BeginCompactCard("##settings_aux_right", "运行设置", ICON_FA_GEARS, ImVec2(right_w, aux_right_h))) {
            const ImVec2 prev_sp_r = ImGui::GetStyle().ItemSpacing;
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(prev_sp_r.x, 0.0f));
            constexpr float kPrefLabelScale = 1.12f;   // 偏好设置行标题「大一点点」
            constexpr float kCoordControlScale = 1.22f;
            bool coord_keep_fog = (cfg.misc.coord_range == 1);
            if (PanelToggleSwitch("坐标扫描范围", "全局范围", "迷雾范围", &coord_keep_fog,
                                  kPrefLabelScale, UI::C.accent, kCoordControlScale)) {
                cfg.misc.coord_range = coord_keep_fog ? 1 : 0;
            }
            static const char* kCoordinateDecryptModes[] = {"不解密", "解密1", "解密2"};
            MiniCombo("坐标解密", &cfg.misc.coordinate_decrypt_mode,
                      kCoordinateDecryptModes, IM_ARRAYSIZE(kCoordinateDecryptModes));
            bool record_guard = permeate_record;
            if (PanelToggleSwitch("截图保护", "允许截图", "禁止截图", &record_guard, kPrefLabelScale)) {
                permeate_record = record_guard;
                permeate_record_ini = true;
                // The primary layer is recreated on the next frame. Its mirror
                // cache is released only after that replacement has succeeded,
                // so a transient protected-surface failure cannot blank the UI.
            }
            PanelToggleSwitch("绘制", "关闭", "开启", &cfg.misc.enable_esp, kPrefLabelScale);
            ImGui::PopStyleVar();  // 配对右卡内 push 的 ItemSpacing.y=0
        }
        EndCompactCard();
        ImGui::Unindent(side_margin);
    CommitOverlayConfig(cfg, state.auto_save);
}

static void DrawFunctionPanel(TitanMenuState& state) {
    CheatConfig cfg = titan::codv::GetOverlayConfigSnapshot();
    float half_w, full_w, row_h, gap;
    BeginCardGrid(&half_w, &full_w, &row_h, &gap);
    ImVec2 avail = ImGui::GetContentRegionAvail();
    float side_margin = 0.0f;
    float left_w = 0.0f;
    float right_w = 0.0f;
    float col_gap = 0.0f;
    CalcCenteredTwoColumnLayout(g_overlay_metrics, avail.x, 0.5f, 300.0f, 9999.0f, 300.0f, 1.0f,
                                &side_margin, &left_w, &right_w, &col_gap);
    PanelHeightBuilder left_hb;
    PanelHeightBuilder right_hb;
    if (state.page == 0) {
        left_hb.toggle(4).caption(3).custom(0.5f);
        right_hb.slider(7).custom(0.5f);
    } else if (state.page == 1) {
        // 背闪:左卡 2 开关 + 4 滑条,右卡 1 开关 + 8 时机滑条。
        left_hb.toggle(2).slider(4).spacer(0.3f).custom(0.5f);
        right_hb.toggle(1).slider(8).custom(0.5f);
    } else if (state.page == 2) {
        left_hb.toggle(7).custom(1.0f);
        // 显示调节右侧:骨骼/关节/名字/头像/武器/血条/护甲/间距/文字 9 滑条
        // + 头像固定大小 / 图标固定大小 2 个开关。
        right_hb.slider(9).toggle(2).custom(1.0f);
    } else {
        left_hb.custom(0.5f);
        right_hb.custom(0.5f);
    }
    float card_h = ImMax(left_hb.build(), right_hb.build());
    card_h = ImMin(card_h, ImMax(120.0f * g_overlay_metrics.unit, avail.y - 16.0f * g_overlay_metrics.unit));
    ImGui::Indent(side_margin);
    ImGui::BeginGroup();
    const char* left_titles[] = {"雷达开关", "防闪设置", "显示开关"};
    const char* left_title = (state.page >= 0 && state.page < 3) ? left_titles[state.page] : "功能设置";
    auto& radar_store = titan::radar::RuntimeSettingsStore::Instance();
    if (BeginCompactCard("##function_left",
                         left_title,
                         state.page == 0 ? ICON_FA_CIRCLE_NODES : ICON_FA_SLIDERS,
                         ImVec2(left_w, card_h))) {
        const ImVec2 prev_sp = ImGui::GetStyle().ItemSpacing;
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(prev_sp.x, 0.0f));
        if (state.page == 0) {
            // 快照要拷 4 个 std::string(broker_url/room_code/share_url/ws_last_error)
            // 并走一次互斥量。只有本页读它,原先提在卡片外 = 背闪页/显示页每帧也白拷一遍。
            auto radar_snapshot = radar_store.Snapshot();
            bool radar_on = cfg.radar.enabled;
            if (MiniToggle("启用网页雷达", &radar_on)) {
                cfg.radar.enabled = radar_on;
                radar_store.SetEnabled(radar_on);
                radar_snapshot.enabled = radar_on;
                if (!radar_on) {
                    radar_snapshot.room_code.clear();
                } else {
                    radar_snapshot = radar_store.Snapshot();
                }
            }
            bool small_map = cfg.radar.small_map_mode;
            if (MiniToggle("小地图模式", &small_map)) {
                cfg.radar.small_map_mode = small_map;
                radar_store.SetSmallMapMode(small_map);
                radar_snapshot.small_map_mode = small_map;
            }
            bool radar_agent_icon = cfg.radar.radar_agent_icon;
            if (MiniToggle("显示特工图标", &radar_agent_icon)) {
                cfg.radar.radar_agent_icon = radar_agent_icon;
                radar_store.SetRadarAgentIcon(radar_agent_icon);
                radar_snapshot.radar_agent_icon = radar_agent_icon;
            }
            MiniToggle("悬浮窗小地图", &cfg.misc.show_overlay_minimap);
            UI::Spacer(8.0f);
            ImGui::PushStyleColor(ImGuiCol_Text, UI::T.success);
            ImGui::TextUnformatted("完成雷达范围校准后即可显示目标坐标");
            ImGui::TextUnformatted("在网页端打开共享链接即可连接");
            char room_line[96];
            std::snprintf(room_line, sizeof(room_line), "房间码：%s",
                          radar_snapshot.room_code.empty() ? "雷达未连接" : radar_snapshot.room_code.c_str());
            ImGui::TextUnformatted(room_line);
            if (!radar_snapshot.share_url.empty()) {
                ImGui::TextWrapped("共享链接：%s", radar_snapshot.share_url.c_str());
            }
            ImGui::PopStyleColor();
        } else if (state.page == 1) {
            // 背闪。1:1 对齐 ZEN 菜单(docs/antiflash/20_SPEC_consolidated.md §5):
            // 左卡 = 开关 + 背闪参数,右卡 = 闪光时机。
            if (MiniToggle("启用防闪", &cfg.anti_flash.enabled)) {
                // ZEN 0x41046EB08:勾开背闪会强制打开闪光弹显示;反向不联动。
                if (cfg.anti_flash.enabled) cfg.skill.flash = true;
            }
            MiniToggle("忽略队友闪光", &cfg.anti_flash.skip_team);
            UI::Spacer(6.0f);
            MiniSlider("防闪偏转角度", &cfg.anti_flash.angle, 90.0f, 180.0f, "%.0f°");
            MiniSlider("防闪响应倍率", &cfg.anti_flash.speed, 1.0f, 10.0f, "%.0fx");
            MiniSliderStep("视角复位时机", &cfg.anti_flash.return_delay, 50.0f, 2000.0f, "%.0fms", 50.0f);
            MiniSlider("偏转扰动角度", &cfg.anti_flash.pitch_random, 0.0f, 35.0f, "%.0f°");
        } else if (state.page == 2) {
            MiniToggle("绘制总开关", &cfg.misc.enable_esp);
            MiniToggle("显示自瞄范围圈", &cfg.show_aim_circle);
            MiniToggle("显示触摸落点", &cfg.touch.show_touch_point);
            MiniToggle("显示屏幕中心点", &cfg.show_center_dot);
            MiniToggle("显示武器图标", &cfg.player.draw_weapon_icon);
            MiniToggle("显示玩家名称", &cfg.player.draw_player_name);
            // 全局项(非每枪),背闪落地后从原「背闪设置」占位处迁到显示页。
            MiniToggle("仅持枪时显示范围圈", &cfg.aim_circle_gun_only);
        }
        ImGui::PopStyleVar();
    }
    EndCompactCard();
    ImGui::EndGroup();
    ImGui::SameLine(0.0f, col_gap);
    const char* right_titles[] = {"雷达参数", "防闪时机", "绘制参数"};
    const char* right_title = (state.page >= 0 && state.page < 3) ? right_titles[state.page] : "参数设置";
    const OverlayMetrics saved_draw_params_metrics = g_overlay_metrics;
    const bool compact_draw_params = state.page == 2;
    if (compact_draw_params) {
        // 该卡包含多条标注/图标滑条；只在本卡轻微缩小文字并收紧上下留白，
        // 让“标注文字大小”等末行落在卡片内容区内。
        g_overlay_metrics.row_pad_y *= 0.72f;
        ImGui::SetWindowFontScale(0.92f);
    }
    if (BeginCompactCard("##function_right",
                         right_title,
                         ICON_FA_SLIDERS,
                         ImVec2(right_w, card_h))) {
        const ImVec2 prev_sp = ImGui::GetStyle().ItemSpacing;
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(prev_sp.x, 0.0f));
        if (state.page == 0) {
            float radar_x = cfg.radar.radar_x;
            float radar_y = cfg.radar.radar_y;
            float radar_size = cfg.radar.radar_size;
            float radar_scale = cfg.radar.radar_scale;
            float radar_icon_size = cfg.radar.radar_icon_size;
            float hz = static_cast<float>(cfg.radar.send_hz);
            float web_fps = static_cast<float>(cfg.radar.web_fps);
            if (MiniSlider("雷达 X 坐标", &radar_x, titan::radar::kRadarXMin, titan::radar::kRadarXMax, "%.0f")) {
                cfg.radar.radar_x = radar_x;
                radar_store.SetRadarX(radar_x);
            }
            if (MiniSlider("雷达 Y 坐标", &radar_y, titan::radar::kRadarYMin, titan::radar::kRadarYMax, "%.0f")) {
                cfg.radar.radar_y = radar_y;
                radar_store.SetRadarY(radar_y);
            }
            if (MiniSlider("雷达覆盖范围", &radar_size, titan::radar::kRadarSizeMin, titan::radar::kRadarSizeMax, "%.0f%%")) {
                cfg.radar.radar_size = radar_size;
                radar_store.SetRadarSize(radar_size);
            }
            if (MiniSlider("地图缩放", &radar_scale, titan::radar::kRadarScaleMin, titan::radar::kRadarScaleMax, "%.0f")) {
                cfg.radar.radar_scale = radar_scale;
                radar_store.SetRadarScale(radar_scale);
            }
            if (MiniSlider("目标图标大小", &radar_icon_size,
                           titan::radar::kRadarIconSizeMin,
                           titan::radar::kRadarIconSizeMax,
                           "%.1f")) {
                cfg.radar.radar_icon_size = radar_icon_size;
                radar_store.SetRadarIconSize(radar_icon_size);
            }
            if (MiniSlider("坐标共享频率", &hz,
                           static_cast<float>(titan::radar::kSendHzMin),
                           static_cast<float>(titan::radar::kSendHzMax),
                           "%.0fFPS")) {
                cfg.radar.send_hz = static_cast<int>(hz + 0.5f);
                radar_store.SetSendHz(cfg.radar.send_hz);
            }
            if (MiniSlider("网页雷达帧率", &web_fps,
                           static_cast<float>(titan::radar::kWebFpsMin),
                           static_cast<float>(titan::radar::kWebFpsMax),
                           "%.0fFPS")) {
                cfg.radar.web_fps = static_cast<int>(web_fps + 0.5f);
                radar_store.SetWebFps(cfg.radar.web_fps);
            }
        } else if (state.page == 1) {
            // 闪光时机。ZEN 无 per-hero checkbox:滑条拖到 0 即该英雄关闭,显示 OFF
            // (ZEN `FCMP S0,#0.0; CSEL "OFF" / "%.0fms"`)。
            MiniToggle("自定义闪光响应时机", &cfg.anti_flash.custom_timing);
            const bool custom_off = !cfg.anti_flash.custom_timing;
            if (custom_off) ImGui::BeginDisabled();
            struct TimingRow { const char* label; float* value; float vmax; };
            const TimingRow rows[] = {
                {"不死鸟", &cfg.anti_flash.phoenix_timing,        1500.0f},
                {"铁壁",   &cfg.anti_flash.breach_timing,         1500.0f},
                {"夜露",   &cfg.anti_flash.yoru_timing,           1500.0f},
                {"KO低抛", &cfg.anti_flash.kayo_low_timing,       1500.0f},
                {"KO高抛", &cfg.anti_flash.kayo_high_timing,      2500.0f},
                {"KO碰后", &cfg.anti_flash.kayo_collision_timing, 1000.0f},
                {"斯凯",   &cfg.anti_flash.skye_timing,            500.0f},
                {"维斯",   &cfg.anti_flash.vyse_timing,           1500.0f},
            };
            for (const auto& row : rows) {
                const char* fmt = (*row.value > 0.0f) ? "%.0fms" : "OFF";
                MiniSliderStep(row.label, row.value, 0.0f, row.vmax, fmt, 50.0f);
            }
            if (custom_off) ImGui::EndDisabled();
        } else if (state.page == 2) {
            MiniSlider("骨骼线宽", &cfg.player.bone_thickness, 0.5f, 8.0f, "%.1f");
            MiniSlider("骨架节点大小", &cfg.player.bone_joint_radius, 0.5f, 6.0f, "%.1f");
            MiniSlider("玩家名称大小", &cfg.player.player_name_size, 8.0f, 32.0f, "%.0fpx");
            MiniToggle("特工图标固定大小", &cfg.player.head_icon_fixed_size);
            if (cfg.player.head_icon_fixed_size) {
                MiniSlider("特工图标大小", &cfg.player.head_icon_px, 10.0f, 64.0f, "%.0fpx");
            } else {
                MiniSlider("特工图标大小", &cfg.player.head_icon_size, 0.08f, 0.50f, "%.2f");
            }
            MiniToggle("武器图标固定大小", &cfg.player.weapon_icon_fixed_size);
            if (cfg.player.weapon_icon_fixed_size) {
                MiniSlider("武器图标大小", &cfg.player.weapon_icon_px, 10.0f, 64.0f, "%.0fpx");
            } else {
                MiniSlider("武器图标大小", &cfg.player.weapon_icon_size, 0.35f, 3.0f, "%.2f");
            }
            MiniSlider("生命条粗细", &cfg.player.health_bar_thickness, 1.0f, 14.0f, "%.1fpx");
            MiniSlider("护甲条粗细", &cfg.player.armor_bar_thickness, 1.0f, 14.0f, "%.1fpx");
            MiniSlider("生命值与护甲间距", &cfg.player.health_armor_gap, 1.0f, 10.0f, "%.1fpx");
            MiniSlider("标注文字大小", &cfg.skill.text_size, 8.0f, 48.0f, "%.0fpx");
        }
        ImGui::PopStyleVar();
    }
    EndCompactCard();
    if (compact_draw_params) {
        ImGui::SetWindowFontScale(1.0f);
        g_overlay_metrics = saved_draw_params_metrics;
    }
    ImGui::Unindent(side_margin);
    CommitOverlayConfig(cfg, state.auto_save);
}

static void DrawFeaturePanel(TitanMenuState& state) {
    if (state.module == 0) {
        DrawVisualPanel(state);
    } else if (state.module == 1) {
        DrawAimModule(state);
    } else if (state.module == 2) {
        DrawTriggerModule(state);
    } else if (state.module == 3) {
        DrawFunctionPanel(state);
    } else if (state.module == 4) {
        DrawSystemPanel(state);
    }
}

static float UnifiedAimCircleRadiusPx(const AimWeaponCheats& aim,
                                      const titan::codv::ControlRuntimeStatus& rt,
                                      bool runtime_status_fresh,
                                      float screen_w, float screen_h) {
    float r = runtime_status_fresh ? rt.effective_aim_radius_px : 0.0f;
    if (r <= 1.0f) {
        // The runtime radius is unavailable while the core is idle or the input
        // channel has not reported yet. Keep the configured weapon radius visible.
        const bool scoped = runtime_status_fresh && rt.self_valid && rt.aiming_scoped;
        r = scoped
            ? (aim.scope_radius > 1.0f ? aim.scope_radius : aim.range)
            : (aim.hip_radius > 1.0f ? aim.hip_radius : aim.range);
    }
    if (r <= 1.0f) return 0.0f;
    return ImClamp(r, 12.0f, ImMin(screen_w, screen_h) * 0.48f);
}


static void DrawControlOverlays(const CheatConfig& cfg, float screen_w, float screen_h) {
    if (screen_w <= 0.0f || screen_h <= 0.0f) return;
    const bool any_aim_channel = cfg.gyro.enabled || cfg.touch.enabled;
    const titan::codv::ControlRuntimeStatus rt_status =
        titan::codv::GetControlRuntimeStatusSnapshot();
    const uint64_t now_ms = GameState::NowMs();
    const bool runtime_status_fresh =
        rt_status.last_update_ms != 0 &&
        (now_ms == 0 || now_ms < rt_status.last_update_ms ||
         now_ms - rt_status.last_update_ms <= 1000);
    const int ui_group_idx = std::clamp(cfg.aim_weapon.ui_group, 0,
                                        static_cast<int>(kWeaponAimGroupCount - 1));
    const int rt_group_idx = std::clamp(rt_status.weapon_group, 0,
                                        static_cast<int>(kWeaponAimGroupCount - 1));
    const int group_idx = (runtime_status_fresh && rt_status.self_valid) ? rt_group_idx : ui_group_idx;
    const AimWeaponCheats& aim = cfg.aim_weapon.use_group_config
        ? cfg.aim_weapon.groups[static_cast<size_t>(group_idx)]
        : cfg.aim_weapon.groups[static_cast<size_t>(EWeaponAimGroup::Other)];

    const bool aim_algorithm_armed = aim.enabled;
    const bool global_full_circle = titan::codv::GetGlobalAimFullCircleEnabled();
    const bool wants_aim_circle =
        !global_full_circle && cfg.show_aim_circle && aim.show_aim_circle && !aim.box_aim &&
        any_aim_channel && aim_algorithm_armed;
    const bool touch_zone_preview =
        now_ms != 0 && now_ms < g_touch_zone_preview_until_ms;
    const bool wants_touch_point = cfg.touch.show_touch_point || touch_zone_preview;
    const bool wants_touch_range_circle =
        wants_touch_point && !cfg.touch.hide_touch_range_circle;
    // 扳机判定圈:半径由运行态发布(当前离准星最近那个目标的实际判定像素半径)。
    // 判定范围是按目标距离缩放的,没有固定大小,所以场上没目标时半径为 0 → 不画。
    const bool wants_trigger_circle =
        cfg.show_trigger_circle && runtime_status_fresh && rt_status.self_valid &&
        rt_status.trigger_enabled && rt_status.trigger_radius_px > 1.0f;
    const bool wants_sniper_crosshair =
        cfg.misc.sniper_crosshair &&
        group_idx == static_cast<int>(EWeaponAimGroup::Sniper);
    const bool wants_weapon_visual =
        cfg.show_center_dot || aim.draw_reticle || aim.draw_crosshair || aim.draw_reticleline || wants_sniper_crosshair;
    if (!wants_aim_circle && !wants_touch_point && !wants_weapon_visual &&
        !wants_trigger_circle) {
        return;
    }

    ImDrawList* dl = ImGui::GetForegroundDrawList();

    // 自瞄圈显隐走「显式黑名单 fail-open」而非正向枪械分类:读不到武器 id(id=0/
    // self 无效)默认显示圈,只有 positively 读到的已知近战/道具(刀、spike)才隐藏,
    // 大招有真实吸附始终显示。杜绝"读不到 id→当成非枪→掐圈"的 fail-closed 回归。
    const bool holding_known_melee =
        runtime_status_fresh &&
        rt_status.self_valid &&
        rt_status.held_known_non_aim_item;
    const bool holding_skill_ultimate =
        runtime_status_fresh &&
        rt_status.self_valid &&
        rt_status.held_ultimate_weapon_mode;
    const bool circle_weapon_ok =
        !cfg.aim_circle_gun_only || !holding_known_melee || holding_skill_ultimate;
    if (wants_aim_circle && circle_weapon_ok) {
        // 对齐 ZEN sub_4104B43C0 @0x4104B48E0：圈中心 = 屏幕中心 +
        // sub_410465E3C 弹道偏移。数据无效时偏移为 0。
        const float offset_x = runtime_status_fresh ? rt_status.aim_circle_offset_x : 0.0f;
        const float offset_y = runtime_status_fresh ? rt_status.aim_circle_offset_y : 0.0f;
        const ImVec2 center(screen_w * 0.5f + offset_x,
                            screen_h * 0.5f + offset_y);
        const float r = UnifiedAimCircleRadiusPx(aim, rt_status, runtime_status_fresh,
                                                 screen_w, screen_h);
        if (r > 1.0f) {
            const ImU32 col = IM_COL32(255, 255, 255, 230);
            dl->AddCircle(center, r, col, 40, 2.0f);
        }
    }
    if (wants_trigger_circle) {
        // 与自瞄圈同一个中心(屏幕中心 + 弹道偏移):update_trigger 就是拿骨骼投影
        // 到 ComputeAimCenter 的距离去比这个半径的。
        const ImVec2 center(screen_w * 0.5f + rt_status.aim_circle_offset_x,
                            screen_h * 0.5f + rt_status.aim_circle_offset_y);
        const float r = ImClamp(rt_status.trigger_radius_px, 2.0f,
                                ImMax(screen_w, screen_h));
        const ImU32 col = rt_status.trigger_hit ? IM_COL32(120, 255, 150, 235)
                                                : IM_COL32(120, 255, 150, 130);
        dl->AddCircle(center, r, col, 48, rt_status.trigger_hit ? 2.2f : 1.5f);
    }
    if (wants_touch_point) {
        const float dot_r = ImClamp(cfg.touch.touch_size, 4.0f, 120.0f);
        const float mark = ImClamp(dot_r * 0.38f, 5.0f, 12.0f);
        // 两个注入点各画各的、给标签:触摸点 = 自瞄/压枪滑动落点(kAimTouchSlot),
        // 开火点 = 扳机点击的开火键(kTriggerTouchSlot)。它们不是同一个坐标,
        // 不标出来用户会以为「调节触摸位置」和「调节开火点」调的是一个东西。
        auto draw_point = [&](float px, float py, bool clamp_safe, ImU32 col,
                              const char* label) {
            const ImVec2 p = TouchPortraitToLandscape(px, py, screen_w, screen_h, clamp_safe);
            dl->AddLine(ImVec2(p.x - mark, p.y), ImVec2(p.x + mark, p.y), col, 2.0f);
            dl->AddLine(ImVec2(p.x, p.y - mark), ImVec2(p.x, p.y + mark), col, 2.0f);
            const ImVec2 lsz = ImGui::CalcTextSize(label);
            dl->AddText(ImVec2(p.x - lsz.x * 0.5f, p.y + mark + 3.0f), col, label);
            return p;
        };
        const ImU32 touch_col = wants_touch_range_circle
            ? IM_COL32(255, 90, 130, 235)
            : IM_COL32(255, 255, 255, 185);
        if (wants_touch_range_circle) {
            const ImVec2 p = TouchPortraitToLandscape(cfg.touch.touch_x, cfg.touch.touch_y,
                                                      screen_w, screen_h, true);
            const float activity_r = ImClamp(cfg.touch.touch_range * 0.5f, dot_r + 4.0f,
                                             ImMin(screen_w, screen_h) * 0.35f);
            dl->AddCircle(p, activity_r, IM_COL32(255, 180, 70, 150), 64, 1.6f);
        }
        draw_point(cfg.touch.touch_x, cfg.touch.touch_y, true, touch_col, "触摸位置");
        draw_point(cfg.trigger.fire_x, cfg.trigger.fire_y, false,
                   IM_COL32(120, 210, 255, 210), "开火位置");
    }

    if (wants_weapon_visual) {
        const ImVec2 center(screen_w * 0.5f, screen_h * 0.5f);

        if (aim.draw_reticle) {
            const float inner_r = std::max(8.0f, std::min(aim.hip_radius, aim.scope_radius) * 0.6f);
            dl->AddCircle(center, inner_r, IM_COL32(120, 220, 255, 200), 40, 1.6f);
        }

        if (cfg.show_center_dot || aim.draw_crosshair || wants_sniper_crosshair) {
            dl->AddCircleFilled(center, 3.0f, IM_COL32(255, 255, 255, 240), 16);
        }

        if (aim.draw_reticleline) {
            if (rt_status.has_target) {
                const ImVec2 target(std::clamp(rt_status.target_screen_x, 0.0f, screen_w),
                                    std::clamp(rt_status.target_screen_y, 0.0f, screen_h));
                dl->AddLine(center, target, IM_COL32(255, 215, 0, 220), 1.4f);
                dl->AddCircleFilled(target, 3.5f, IM_COL32(255, 215, 0, 230), 16);
            }
        }
    }

}

// 状态栏独立绘制；仅在需要控制提示时读取配置快照。
// 触摸校准保留自己的可变副本和前置开关。
static void DrawTitanFrameOverlays(float screen_w,
                                   float screen_h,
                                   float layout_scale,
                                   bool draw_dynamic_island = true,
                                   bool draw_control_overlays = true) {
    if (draw_dynamic_island) {
        DrawDynamicIsland();
    }
    if (draw_control_overlays) {
        const CheatConfig& cfg = titan::codv::GetOverlayConfigSnapshotRef();
        DrawControlOverlays(cfg, screen_w, screen_h);
        DrawTouchPointCalibrationOverlay(screen_w, screen_h, layout_scale);
    }
}

// 灵动岛是常驻开关：菜单展开后仍保留在前景。主菜单窗口后创建会盖住
// ##island_hit 的输入层，这里把它提回最前，保证「再点一次关闭」始终可点。
static void BringDynamicIslandHitToFront() {
    if (!IsDynamicIslandEnabled()) {
        return;
    }
    if (ImGuiWindow* island_hit = ImGui::FindWindowByName("##island_hit")) {
        ImGui::BringWindowToDisplayFront(island_hit);
    }
}

static void DrawPreviewPanel(TitanMenuState& state,
                             const ImVec2& content_size,
                             const ImVec2& card_min,
                             const ImVec2& card_size) {
    g_preview_layout_frame = -1;
    g_preview_screen_min = ImVec2(0.0f, 0.0f);
    g_preview_screen_max = ImVec2(0.0f, 0.0f);
    g_preview_clip_min = ImVec2(0.0f, 0.0f);
    g_preview_clip_max = ImVec2(0.0f, 0.0f);
    EnsurePreviewImageLoaded();
    if (IsTextureValid(Preview_image)) {
        const ImVec2 natural_avail = ImGui::GetContentRegionAvail();
        const ImVec2 avail(ImMin(natural_avail.x, content_size.x),
                           ImMin(natural_avail.y, content_size.y));
        const float unit = g_overlay_metrics.unit;
        const ImVec2 start = ImGui::GetCursorScreenPos();
        // ESP 头像/姓名位于人物框上方，裁到图片矩形会只剩半个头像。
        // 裁剪范围应是整张卡的内容区；立绘本身仍按 contain 居中，不改变比例。
        g_preview_clip_min = start;
        g_preview_clip_max = ImVec2(start.x + avail.x, start.y + avail.y);
        // Keep a clear footer for the ESP distance label.  The previous contain
        // fit used nearly the entire card height, so the feet occupied the same
        // pixels as the distance row.
        const ImVec2 image_avail(ImMax(1.0f, avail.x - 20.0f * unit),
                                 ImMax(1.0f, avail.y - 36.0f * unit));
        const float contain_scale = ImMin(image_avail.x / static_cast<float>(Preview_image.w),
                                          image_avail.y / static_cast<float>(Preview_image.h));
        // Hallmark: the preview is the focal point. The old shrink factor left
        // a large dead moat and made the model look broken on the real device.
        const float image_scale = contain_scale * 0.97f;
        const ImVec2 image_size(ImMax(1.0f, Preview_image.w * image_scale),
                                ImMax(1.0f, Preview_image.h * image_scale));
        // Anchor the artwork to the outer card geometry, never to the current ImGui
        // cursor or the parent window's remaining width. This prevents the preview
        // from drifting left when the neighboring controls or tabs change width.
        // Use the exact geometric center of the card. Keep this free of optical
        // offsets so scaling and neighboring-card changes cannot move the model.
        const ImVec2 content_center(start.x + avail.x * 0.5f,
                                    start.y + avail.y * 0.5f);
        const ImVec2 image_pos(content_center.x - image_size.x * 0.5f,
                               content_center.y - image_size.y * 0.5f);
        ImGui::SetCursorScreenPos(image_pos);
        DrawImageContain((ImTextureID)Preview_image.DS, Preview_image.w, Preview_image.h,
                         image_size,
                         &g_preview_screen_min, &g_preview_screen_max);
        if (g_preview_screen_max.x > g_preview_screen_min.x + 4.0f &&
            g_preview_screen_max.y > g_preview_screen_min.y + 4.0f) {
            g_preview_layout_frame = ImGui::GetFrameCount();
            DrawPreviewEspDemoIfNeeded(state);
        }
        ImGui::SetCursorScreenPos(start);
        ImGui::Dummy(avail);
    } else {
        UI::Caption("人物预览图尚未载入");
        g_preview_screen_min = ImVec2(0.0f, 0.0f);
        g_preview_screen_max = ImVec2(0.0f, 0.0f);
        g_preview_clip_min = ImVec2(0.0f, 0.0f);
        g_preview_clip_max = ImVec2(0.0f, 0.0f);
    }

    (void)state;
    (void)card_min;
    (void)card_size;
}

static void DrawPersistentPreviewWindow(TitanMenuState& state,
                                        const ImVec2& pos,
                                        const ImVec2& size,
                                        float layout_scale,
                                        float alpha) {
    if (size.x < 120.0f || size.y < 160.0f || alpha <= 0.01f) {
        return;
    }

    ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    const bool selection_page = state.module == 2 ||
        (state.module == 1 && state.page != kAimCorrectionPage);
    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoSavedSettings |
        (selection_page && g_menu_visible.load() ? ImGuiWindowFlags_None : ImGuiWindowFlags_NoInputs) |
        ImGuiWindowFlags_NoBackground;
    ImGui::Begin("##TitanEspPreview", nullptr, flags);

    const ImVec2 mn = ImGui::GetWindowPos();
    const ImVec2 sz = ImGui::GetWindowSize();
    const ImVec2 mx(mn.x + sz.x, mn.y + sz.y);
    const float round = g_overlay_metrics.rounding;
    const float header_h = ImMax(58.0f, 60.0f * layout_scale);
    const float pad = ImMax(12.0f, 14.0f * layout_scale);
    const float rule = ImMax(1.0f, 1.0f * layout_scale);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    dl->PushClipRectFullScreen();
    const float shadow = 7.0f * layout_scale;
    dl->AddRectFilled(ImVec2(mn.x + 2.0f * layout_scale,
                             mn.y + 3.0f * layout_scale),
                      ImVec2(mx.x + shadow, mx.y + shadow),
                      ColorU32(UI::T.text, 0.10f * alpha),
                      round + shadow);
    dl->PopClipRect();
    dl->AddRectFilled(mn, mx, ColorU32(UI::Opaque(UI::T.bg), alpha), round);
    dl->AddRectFilled(mn, ImVec2(mx.x, mn.y + header_h),
                      ColorU32(UI::Opaque(UI::T.surface), alpha),
                      round, ImDrawFlags_RoundCornersTop);
    dl->AddLine(ImVec2(mn.x, mn.y + header_h),
                ImVec2(mx.x, mn.y + header_h),
                ColorU32(UI::T.divider, 0.96f * alpha), rule);
    dl->AddRect(mn, mx, ColorU32(UI::T.edge, 0.98f * alpha),
                round, 0, rule);

    ImFont* font = ImGui::GetFont();
    const float title_fs = ImGui::GetFontSize() * 0.86f;
    const char* title = selection_page ? (state.module == 2 ? "扳机部位" : "自瞄部位") : "ESP PREVIEW";
    const ImVec2 title_sz = CalcStaticTextSizeCached(font, title_fs, title);
    const float title_y = mn.y + (header_h - title_sz.y) * 0.5f + 1.0f * layout_scale;
    dl->AddText(font, title_fs,
                SnapText(ImVec2(mn.x + pad, title_y)),
                ColorU32(UI::T.text, 0.98f * alpha), title);

    const float live_fs = ImGui::GetFontSize() * 0.62f;
    const CheatConfig preview_cfg = titan::codv::GetOverlayConfigSnapshot();
    const int preview_group = state.module == 1 && state.page == kAimCurvePage
        ? PrimaryGroupToVisibleWeaponPage(preview_cfg.aim_weapon.ui_group)
        : std::clamp(state.page, 0, kVisibleWeaponPageCount - 1);
    const char* live = selection_page ? kWeaponGroupsNav[preview_group] : "LIVE";
    const ImVec2 live_sz = CalcStaticTextSizeCached(font, live_fs, live);
    const float dot_r = ImMax(2.5f, 2.8f * layout_scale);
    const float live_x = mx.x - pad - live_sz.x;
    const float center_y = mn.y + header_h * 0.5f;
    dl->AddCircleFilled(ImVec2(live_x - 8.0f * layout_scale - dot_r, center_y),
                        dot_r, ColorU32(UI::T.success, 0.96f * alpha), 12);
    dl->AddText(font, live_fs,
                SnapText(ImVec2(live_x, center_y - live_sz.y * 0.5f)),
                ColorU32(UI::T.muted, 0.88f * alpha), live);

    const ImVec2 content_pos(mn.x + pad, mn.y + header_h + pad);
    const ImVec2 content_size(ImMax(1.0f, sz.x - pad * 2.0f),
                              ImMax(1.0f, sz.y - header_h - pad * 2.0f));
    ImGui::SetCursorScreenPos(content_pos);
    DrawPreviewPanel(state, content_size, mn, sz);
    ImGui::End();
}

static void DrawSidebarIdentityCard(float width, float height, float unit) {
    LoadLocalQqProfileIfNeeded();
    const TextureInfo& avatar = g_local_qq.avatar;
    const char* title = g_local_qq.uin.empty() ? kTitanBrand : g_local_qq.uin.c_str();
    const auto& driver_ui = GetCachedDriverUiStatus();
    const auto& drv_status = driver_ui.backend;
    char subtitle[64];
    std::snprintf(subtitle, sizeof(subtitle), "%s · %s",
                  titan::driver::DriverKindName(drv_status.selected),
                  driver_ui.startup_ready ? "输入通道已就绪" : "等待输入通道");

    ImVec2 p = ImGui::GetCursorScreenPos();
    ImVec2 q(p.x + width, p.y + height);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float r = g_overlay_metrics.panel_rounding;

    // 身份卡保持实色单边框，和顶栏工具按钮使用同一层级。
    dl->AddRectFilled(p, q, ColorU32(UI::Opaque(UI::T.surface_alt)), r);
    dl->AddRect(p, q, ColorU32(UI::Opaque(UI::T.edge)), r, 0, 1.0f);

    const float av = ImClamp(height * 0.62f, 36.0f * unit, 52.0f * unit);
    const ImVec2 av_pos(p.x + 10.0f * unit, p.y + (height - av) * 0.5f);
    ImGui::SetCursorScreenPos(av_pos);
    if (avatar.DS && avatar.w > 0 && avatar.h > 0) {
        DrawCircularAvatar((ImTextureID)avatar.DS, avatar.w, avatar.h, ImVec2(av, av), 1.0f,
                           ColorU32(UI::T.accent, 0.92f), 2.0f * unit);
    } else {
        dl->AddCircleFilled(ImVec2(av_pos.x + av * 0.5f, av_pos.y + av * 0.5f), av * 0.5f,
                            ColorU32(UI::T.surface), 40);
        dl->AddCircle(ImVec2(av_pos.x + av * 0.5f, av_pos.y + av * 0.5f), av * 0.5f,
                      ColorU32(UI::T.accent, 0.78f), 36, 1.6f * unit);
    }

    ImFont* font = ImGui::GetFont();
    const float fs = ImGui::GetFontSize();
    const bool compact = height < 48.0f * unit;
    const float title_fs = fs * (compact ? 0.78f : 0.92f);
    const float sub_fs = fs * 0.74f;
    const float text_x = av_pos.x + av + 8.0f * unit;
    const float text_right = q.x - 8.0f * unit;
    const float text_gap = compact ? 0.0f : 3.0f * unit;
    const float text_block_h = compact ? title_fs : (title_fs + text_gap + sub_fs);
    const float text_down = compact ? 0.0f : 2.0f * unit;
    const float title_y = p.y + (height - text_block_h) * 0.5f + text_down;
    const float sub_y = title_y + title_fs + text_gap;
    const float title_max_w = ImMax(24.0f * unit, text_right - text_x - 8.0f * unit);
    struct IdentityTitleCache {
        char source[64] = {};
        char clipped[64] = {};
        float title_fs = 0.0f;
        float max_w = 0.0f;
    };
    static IdentityTitleCache s_title_cache;
    const char* title_src = title ? title : "";
    if (std::strcmp(s_title_cache.source, title_src) != 0 ||
        std::fabs(s_title_cache.title_fs - title_fs) > 0.01f ||
        std::fabs(s_title_cache.max_w - title_max_w) > 0.5f) {
        std::snprintf(s_title_cache.source, sizeof(s_title_cache.source), "%s", title_src);
        std::snprintf(s_title_cache.clipped, sizeof(s_title_cache.clipped), "%s", title_src);
        s_title_cache.title_fs = title_fs;
        s_title_cache.max_w = title_max_w;
        while (s_title_cache.clipped[0] &&
               font->CalcTextSizeA(title_fs, FLT_MAX, 0.0f, s_title_cache.clipped).x > title_max_w) {
            size_t n = std::strlen(s_title_cache.clipped);
            if (n <= 2) break;
            s_title_cache.clipped[n - 1] = '\0';
        }
    }
    dl->PushClipRect(ImVec2(text_x, p.y + 2.0f * unit),
                     ImVec2(text_right, q.y - 2.0f * unit), true);
    dl->AddText(font, title_fs, SnapText(ImVec2(text_x, title_y)), ColorU32(UI::T.text, 0.96f), s_title_cache.clipped);
    if (!compact) {
        const float sub_max_w = ImMax(20.0f * unit, text_right - text_x - 4.0f * unit);
        const float sub_draw_fs = FitTextSize(font, subtitle, sub_fs, sub_max_w);
        dl->AddText(font, sub_draw_fs, SnapText(ImVec2(text_x, sub_y)),
                    ColorU32(UI::T.muted, 0.82f), subtitle);
    }
    dl->PopClipRect();

    ImGui::Dummy(ImVec2(width, height));
}

static void DrawPreviewBoneSelections(const TitanMenuState& state, const ESP::Target& demo,
                                     ImVec2 image_min, ImVec2 image_size) {
    const bool aim_page = state.module == 1 && state.page != kAimCorrectionPage;
    const bool trigger_page = state.module == 2;
    if (!aim_page && !trigger_page) return;
    CheatConfig cfg = titan::codv::GetOverlayConfigSnapshot();
    const int page = aim_page && state.page == kAimCurvePage
        ? PrimaryGroupToVisibleWeaponPage(cfg.aim_weapon.ui_group)
        : std::clamp(state.page, 0, kVisibleWeaponPageCount - 1);
    const int group = VisibleWeaponPageToPrimaryGroup(page);
    auto& aim = cfg.aim_weapon.groups[static_cast<size_t>(group)];
    auto& trigger = cfg.trigger_weapon.groups[static_cast<size_t>(group)];
    const int slots[] = {ESP::JOINT_HEAD, ESP::JOINT_NECK, ESP::JOINT_PELVIS,
        ESP::JOINT_L_SHOULDER, ESP::JOINT_R_SHOULDER, ESP::JOINT_L_ELBOW, ESP::JOINT_R_ELBOW,
        ESP::JOINT_L_WRIST, ESP::JOINT_R_WRIST, ESP::JOINT_L_HIP, ESP::JOINT_R_HIP,
        ESP::JOINT_L_KNEE, ESP::JOINT_R_KNEE, ESP::JOINT_L_ANKLE, ESP::JOINT_R_ANKLE};
    static_assert(IM_ARRAYSIZE(slots) + 1 == kAimPartCount);
    ImVec2 points[kAimPartCount];
    const int point_count = aim_page ? kAimPartCount : IM_ARRAYSIZE(slots);
    for (int part = 0; part < point_count; ++part) {
        if (aim_page && part == kAimPartChest) {
            const ImVec2 neck = demo.joints[slots[1]], pelvis = demo.joints[slots[2]];
            points[part] = ImVec2(neck.x * 0.7f + pelvis.x * 0.3f,
                                 neck.y * 0.7f + pelvis.y * 0.3f);
        } else {
            points[part] = demo.joints[slots[aim_page ? AimPartBoneSlot(part) : part]];
        }
    }
    uint32_t mask = static_cast<uint32_t>(aim_page ? SelectedAimParts(aim) : SelectedTriggerBones(trigger));
    static ui_editor::BodyPointSelector selector;
    const ImVec2 cursor = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(image_min);
    ImGui::PushID(state.module);
    ImGui::PushID(group);
    const auto result = selector.DrawPoints("##preview_bone_selection", image_size, points,
                                            point_count, mask, g_overlay_metrics.unit);
    ImGui::PopID();
    ImGui::PopID();
    ImGui::SetCursorScreenPos(cursor);
    if (result.changed) {
        if (aim_page) {
            SetSelectedAimParts(aim, static_cast<int>(mask));
            cfg.aim_weapon.use_group_config = true;
            cfg.aim_weapon.ui_group = group;
            if (VisibleWeaponPageIsJusticeGuardian(page)) SyncJusticeGuardianAim(cfg);
        } else {
            SetSelectedTriggerBones(trigger, static_cast<int>(mask));
            cfg.trigger_weapon.use_group_config = true;
            cfg.trigger_weapon.ui_group = group;
            if (VisibleWeaponPageIsJusticeGuardian(page)) SyncJusticeGuardianTrigger(cfg);
        }
        CommitOverlayConfig(cfg, false);
        titan::codv::SaveOverlayConfigSnapshot(); // Click completes on release; save the latest real snapshot.
    }
}

static void DrawPreviewEspDemoIfNeeded(const TitanMenuState& state) {
    const bool side_preview_visible = true;
    if (!side_preview_visible ||
        g_menu_alpha <= 0.001f ||
        g_preview_layout_frame != ImGui::GetFrameCount() ||
        g_preview_screen_max.x <= g_preview_screen_min.x + 4.0f ||
        g_preview_screen_max.y <= g_preview_screen_min.y + 4.0f) {
        return;
    }

    static float esp_anim_t = 0.0f;
    esp_anim_t += ImGui::GetIO().DeltaTime;

    ImVec2 img_min = g_preview_screen_min;
    ImVec2 img_max = g_preview_screen_max;
    ImVec2 img_sz(img_max.x - img_min.x, img_max.y - img_min.y);

    ESP::Target demo;
    // 新立绘裁切更紧：框覆盖发顶、双手和鞋底，骨骼锚点使用新图归一化坐标。
    demo.box_min   = ImVec2(img_min.x + img_sz.x * 0.005f, img_min.y + img_sz.y * 0.002f);
    demo.box_max   = ImVec2(img_min.x + img_sz.x * 0.995f, img_min.y + img_sz.y * 0.998f);
    demo.health    = 0.55f + 0.30f * sinf(esp_anim_t * 0.6f);
    demo.armor     = 0.30f + 0.40f * cosf(esp_anim_t * 0.4f);
    demo.ammo_cur  = 10;
    demo.ammo_max  = 30;
    demo.distance_m = 15.0f;
    demo.player_name = "贤者";
    if (ESP::g_settings.head_icon) {
        EnsureHeroSageImageLoaded();
    }
    demo.has_head_icon = IsTextureValid(Hero_Sage_image);
    demo.head_icon_id  = (ImTextureID)Hero_Sage_image.DS;
    demo.head_icon_w   = Hero_Sage_image.w;
    demo.head_icon_h   = Hero_Sage_image.h;
    demo.has_skeleton  = ESP::g_settings.skeleton;

    auto IP = [&](float fx, float fy){ return PreviewPoint(img_min, img_sz, fx, fy); };
    demo.joints[ESP::JOINT_HEAD]       = IP(0.500f, 0.110f);
    demo.joints[ESP::JOINT_NECK]       = IP(0.500f, 0.170f);
    demo.joints[ESP::JOINT_L_SHOULDER] = IP(0.278f, 0.208f);
    demo.joints[ESP::JOINT_R_SHOULDER] = IP(0.722f, 0.208f);
    demo.joints[ESP::JOINT_L_ELBOW]    = IP(0.150f, 0.330f);
    demo.joints[ESP::JOINT_L_WRIST]    = IP(0.055f, 0.475f);
    demo.joints[ESP::JOINT_R_ELBOW]    = IP(0.850f, 0.330f);
    demo.joints[ESP::JOINT_R_WRIST]    = IP(0.945f, 0.475f);
    demo.joints[ESP::JOINT_PELVIS]     = IP(0.500f, 0.520f);
    demo.joints[ESP::JOINT_L_HIP]      = IP(0.340f, 0.535f);
    demo.joints[ESP::JOINT_R_HIP]      = IP(0.660f, 0.535f);
    demo.joints[ESP::JOINT_L_KNEE]     = IP(0.320f, 0.690f);
    demo.joints[ESP::JOINT_R_KNEE]     = IP(0.680f, 0.690f);
    demo.joints[ESP::JOINT_L_ANKLE]    = IP(0.275f, 0.875f);
    demo.joints[ESP::JOINT_R_ANKLE]    = IP(0.725f, 0.875f);

    ESP::Settings preview_settings = ESP::g_settings;
    preview_settings.enabled = true;
    preview_settings.box = ESP::g_settings.box;
    preview_settings.skeleton = ESP::g_settings.skeleton;
    preview_settings.snap_line = false;
    preview_settings.health_bar = ESP::g_settings.health_bar;
    preview_settings.armor_bar = ESP::g_settings.armor_bar;
    preview_settings.head_icon = ESP::g_settings.head_icon;
    preview_settings.distance = ESP::g_settings.distance;
    preview_settings.player_name = ESP::g_settings.player_name;
    preview_settings.skeleton_thickness = ESP::g_settings.skeleton_thickness;
    preview_settings.joint_radius = ESP::g_settings.joint_radius;
    preview_settings.box_thickness = ESP::g_settings.box_thickness;
    // ESP 默认画到前景层；裁到预览卡内容区，而不是立绘图片矩形。
    // 头像/姓名需要使用图片上方的留白，但仍不能越过右卡覆盖相邻内容。
    // The image and its ESP overlay share one draw list so page transitions cannot desync them.
    ImDrawList* preview_dl = ImGui::GetWindowDrawList();
    preview_dl->PushClipRect(g_preview_clip_min, g_preview_clip_max, true);
    ESP::DrawTargets(&demo, 1, preview_settings, preview_dl);
    DrawPreviewBoneSelections(state, demo, img_min, img_sz);
    preview_dl->PopClipRect();
}

// PID 只有一个权威来源：TitanMaint 循环里的 GameState::ResolveProcess
// （它带 GetProcessStartTime 会话校验，pid 复用能被识破）。渲染线程曾经自己
// 又扫一遍 /proc —— 同一件事的第二份实现，且没有会话校验。现在只读发布结果，
// render 线程零同步 IO。
static bool IsTargetGameRunning() {
    if (GameState::GetPid() > 0) {
        return true;
    }

    // Before the driver gate has passed GameState has not started TitanMaint
    // yet, so its PID is still zero. Poll the configured backend separately at
    // a low cadence; this keeps the status island available without allowing
    // landscape orientation alone to open the startup UI.
    static BaseRW process_probe;
    static uint64_t next_probe_ms = 0;
    static bool last_present = false;
    const uint64_t now_ms = GameState::NowMs();
    if (now_ms != 0 && now_ms < next_probe_ms) {
        return last_present;
    }
    next_probe_ms = now_ms + 500;
    const int pid = process_probe.find_process(UE4::Offsets::CODV::PackageName);
    const bool present = pid > 0;
    if (present != last_present) {
        std::printf("[WBC] target process %s%s\n",
                    present ? "detected pid=" : "gone",
                    present ? std::to_string(pid).c_str() : "");
        std::fflush(stdout);
    }
    last_present = present;
    return present;
}

bool IsOverlayMenuDrawn() {
    // Read only by the render thread, after Layout_tick_UI and frame submission.
    return g_menu_alpha > 0.0f;
}

void Layout_tick_UI(bool *main_thread_flag) {
    // 自动保存必须独立于菜单是否展开。过去只在完整菜单的帧尾 flush，用户改完
    // 设置立即收起菜单、切换横竖屏或停在启动页时会提前 return，pending 永远不落盘。
    FlushPendingOverlayConfigSave(false);
    static bool s_force_full_menu_reopen = false;
    if (ConsumeOverlaySurfaceRecreatedFlag() && g_menu_visible.load()) {
        s_force_full_menu_reopen = true;
    }
    {
        const ImVec2 gate_disp = GetUiDisplaySize();
        const bool is_landscape = gate_disp.x > gate_disp.y;

        static int  s_prev_landscape = -1;
        static bool s_visible_before_portrait = true;
        if (s_prev_landscape == -1) {
            s_prev_landscape = is_landscape ? 1 : 0;
        }
        if (!is_landscape && s_prev_landscape == 1) {
            s_visible_before_portrait = g_menu_visible.load();
            g_menu_visible.store(false);
        } else if (is_landscape && s_prev_landscape == 0) {
            if (s_visible_before_portrait) {
                g_menu_visible.store(true);
                s_force_full_menu_reopen = true;
            }
        }
        s_prev_landscape = is_landscape ? 1 : 0;

        if (!is_landscape) {
            g_menu_visible.store(false);
            g_menu_alpha = 0.0f;
            // Portrait keeps only the WBC status island visible. The full menu,
            // ESP and input layers remain disabled in this orientation.
            ApplyTitanTheme();
            const ImVec2 portrait_ui = GetUiDisplaySize();
            const OverlayMetrics portrait_metrics =
                CalcOverlayMetrics(portrait_ui.x, portrait_ui.y, 1.0f);
            g_overlay_metrics = portrait_metrics;
            ImGui::GetIO().FontGlobalScale = portrait_metrics.ui_scale;
            TickDynamicIsland(false);
            DrawDynamicIsland();
            ImGui::GetIO().FontGlobalScale = 1.0f;
            return;
        }
    }

    // The status island is the only visible surface while the game is absent.
    // Startup splash, driver gate and the full ImGui window begin only after
    // the target process has been observed.
    static bool s_game_was_present = false;
    const bool game_present = IsTargetGameRunning();
    if (!game_present) {
        s_game_was_present = false;
        g_menu_visible.store(false);
        g_menu_alpha = 0.0f;
        ApplyTitanTheme();
        const ImVec2 idle_ui = GetUiDisplaySize();
        const OverlayMetrics idle_metrics =
            CalcOverlayMetrics(idle_ui.x, idle_ui.y, 1.0f);
        g_overlay_metrics = idle_metrics;
        ImGui::GetIO().FontGlobalScale = idle_metrics.ui_scale;
        TickDynamicIsland(false);
        DrawDynamicIsland();
        ImGui::GetIO().FontGlobalScale = 1.0f;
        return;
    }
    if (!s_game_was_present) {
        s_game_was_present = true;
        g_menu_visible.store(true);
    }

    if (IsStartupSplashActive()) {
        const ImVec2 disp = GetUiDisplaySize();
        if (DrawStartupSplash(disp.x, disp.y)) {
            g_menu_alpha = 0.0f;
            return;
        }
    }

    if (DrawStartupDriverGate(main_thread_flag)) {
        return;
    }

    // 驱动 gate 通过后 DrawFrame 才会启动 TitanMaint；PID 发布发生在维护线程，
    // 因此这里等待时只跳过当前帧，不能清掉用户的菜单可见状态。
    if (!IsTargetGameRunning()) {
        g_menu_alpha = 0.0f;
        return;
    }

    TitanMenuState& state = GetTitanMenuState();
    EnsureUiPrefsLoaded();
    ApplyTitanTheme();
    // User-facing scale remains 80-160%, then the complete workbench is
    // enlarged by 1.25x. CalcOverlayMetrics still applies the screen-fit guard.
    const float menu_scale =
        ImClamp(state.menu_scale, 80.0f, 160.0f) / 100.0f * 1.25f;

    const ImVec2 ui_display = GetUiDisplaySize();
    const float screen_w = ui_display.x;
    const float screen_h = ui_display.y;
    const OverlayMetrics metrics = CalcOverlayMetrics(screen_w, screen_h, menu_scale);
    g_overlay_metrics = metrics;
    const float layout_scale = metrics.unit;
    ImGui::GetIO().FontGlobalScale = metrics.ui_scale;
    TickDynamicIsland(true);

    static float s_di_menu_anim = 1.0f;
    static bool s_di_menu_collapsing = false;
    static bool s_di_anim_inited = false;

    const bool menu_visible = g_menu_visible.load();

    if (s_force_full_menu_reopen && menu_visible) {
        // A portrait pass deliberately renders only the status island. Once
        // landscape returns, rehydrate the full menu instead of relying on a
        // stale animation value from the discarded ImGui context.
        s_di_menu_anim = 1.0f;
        s_di_menu_collapsing = false;
        s_di_anim_inited = true;
        s_force_full_menu_reopen = false;
    }

    if (!s_di_anim_inited) {
        s_di_anim_inited = true;
        s_di_menu_anim = menu_visible ? 1.0f : 0.0f;
        s_di_menu_collapsing = !menu_visible;
    }

    const float dt = UI::FrameDeltaTime();

    if (menu_visible) {
        s_di_menu_collapsing = false;
    } else if (s_di_menu_anim > 0.0f) {
        s_di_menu_collapsing = true;
    }

    if (s_di_menu_collapsing) {
        s_di_menu_anim -= 5.5f * dt;
        if (s_di_menu_anim < 0.0f) s_di_menu_anim = 0.0f;
    } else if (menu_visible && s_di_menu_anim < 1.0f) {
        s_di_menu_anim += 5.5f * dt;
        if (s_di_menu_anim > 1.0f) s_di_menu_anim = 1.0f;
    }

    if (s_di_menu_anim <= 0.001f && !menu_visible) {
        g_menu_alpha = 0.0f;
        DrawTitanFrameOverlays(screen_w, screen_h, layout_scale);
        return;
    }

    const ImVec2 target_size = metrics.window_size;
    const float preview_gap = ImMax(18.0f, 22.0f * layout_scale);
    const float screen_margin = ImMax(8.0f, 10.0f * layout_scale);
    const float desired_preview_w = ImClamp(target_size.x * 0.32f,
                                            340.0f * layout_scale,
                                            480.0f * layout_scale);
    const float preview_space =
        screen_w - target_size.x - preview_gap - screen_margin * 2.0f;
    const float preview_w = ImMin(desired_preview_w,
                                  ImMax(180.0f * layout_scale, preview_space));
    const ImVec2 preview_size(preview_w, target_size.y);
    const float group_w = target_size.x + preview_gap + preview_size.x;
    const float group_x = ImMax(screen_margin, (screen_w - group_w) * 0.5f);
    const ImVec2 target_pos(
        group_x,
        ImMax(8.0f * layout_scale, (screen_h - target_size.y) * 0.5f));
    const ImVec2 preview_pos(target_pos.x + target_size.x + preview_gap,
                             target_pos.y);
    // The previous island-to-window morph, cell glyph and expanding shell are
    // intentionally disabled. Opening and closing now use opacity only.
    const float fade_linear = ImClamp(s_di_menu_anim, 0.0f, 1.0f);
    const float fade_eased =
        fade_linear * fade_linear * (3.0f - 2.0f * fade_linear);
    const ImVec2 window_size = target_size;
    const ImVec2 window_pos = target_pos;
    const float menu_alpha = fade_eased;
    g_menu_alpha = menu_alpha;

    const float panel_rounding = 18.0f * layout_scale;
    const float window_rounding = panel_rounding;
    const float shell_alpha = 1.0f;
    const float content_alpha = 1.0f;
    // Custom ImDrawList colors do not inherit ImGuiStyle::Alpha. Draw normally
    // and apply the menu fade exactly once to all of its new geometry below.
    UI::DrawOpacityScope menu_fade(menu_alpha);
    ImGui::SetNextWindowSize(window_size, ImGuiCond_Always);
    ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always);

    UI::PushTheme();
    const int overlay_colors = UI::PushOverlayColors(content_alpha);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, window_rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha,        content_alpha);

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize
                           | ImGuiWindowFlags_NoMove    | ImGuiWindowFlags_NoScrollbar
                           | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBackground;
    if (!menu_visible || menu_alpha < 0.02f) flags |= ImGuiWindowFlags_NoInputs; // 收起 / 完全透明时禁止接收输入
    ImGui::Begin("##TitanControlUI", nullptr, flags);

    if (ConsumeRestoreRootWindowAfterRecreate()) {
        ImGui::SetWindowPos({LastCoordinate.Pos_x, LastCoordinate.Pos_y});
        ImGui::SetWindowSize({LastCoordinate.Size_x, LastCoordinate.Size_y});
    }
    g_window = ImGui::GetCurrentWindow();

    const char* module_icons[5] = {
        ICON_FA_LAYER_GROUP,
        ICON_FA_CROSSHAIRS,
        ICON_FA_BOLT,
        ICON_FA_MICROCHIP,
        ICON_FA_SLIDERS
    };
    static int s_module_page_memory[5] = {0, 0, 0, 0, 0};
    const char* module_names[5] = {"绘制", "自瞄", "扳机", "功能", "设置"};

    const ImVec2 root_min = ImGui::GetWindowPos();
    const ImVec2 root_size = ImGui::GetWindowSize();
    const ImVec2 root_max(root_min.x + root_size.x, root_min.y + root_size.y);
    g_titan_root_min = root_min;
    g_titan_root_size = root_size;
    ImDrawList* root_dl = ImGui::GetWindowDrawList();

    const float pad = ImMax(12.0f, 14.0f * layout_scale);
    const float rail_w = ImClamp(root_size.x * 0.218f,
                                 198.0f * layout_scale,
                                 252.0f * layout_scale);
    const float rail_right = root_min.x + rail_w;
    const float rail_header_h = ImMax(62.0f, 64.0f * layout_scale);
    const float content_header_h = rail_header_h;
    const float outer_round = metrics.rounding;
    const float rule = ImMax(1.0f, 1.0f * layout_scale);

    root_dl->PushClipRectFullScreen();
    const float shadow = 7.0f * layout_scale;
    root_dl->AddRectFilled(
        ImVec2(root_min.x + 2.0f * layout_scale,
               root_min.y + 3.0f * layout_scale),
        ImVec2(root_max.x + shadow, root_max.y + shadow),
        ColorU32(UI::T.text, 0.10f * shell_alpha),
        outer_round + shadow);
    root_dl->PopClipRect();
    root_dl->AddRectFilled(root_min, root_max,
                           ColorU32(UI::Opaque(UI::T.bg), shell_alpha),
                           outer_round);
    root_dl->AddRectFilled(root_min, ImVec2(rail_right, root_max.y),
                           ColorU32(UI::Opaque(UI::T.surface), content_alpha),
                           outer_round, ImDrawFlags_RoundCornersLeft);
    root_dl->AddRectFilled(ImVec2(rail_right, root_min.y),
                           ImVec2(root_max.x, root_min.y + content_header_h),
                           ColorU32(UI::Opaque(UI::T.surface), content_alpha),
                           outer_round, ImDrawFlags_RoundCornersTopRight);
    root_dl->AddLine(ImVec2(rail_right, root_min.y),
                     ImVec2(rail_right, root_max.y),
                     ColorU32(UI::T.divider, 0.98f * content_alpha), rule);
    root_dl->AddLine(ImVec2(rail_right, root_min.y + content_header_h),
                     ImVec2(root_max.x, root_min.y + content_header_h),
                     ColorU32(UI::T.divider, 0.98f * content_alpha), rule);
    root_dl->AddRect(root_min, root_max,
                     ColorU32(UI::T.edge, 0.98f * shell_alpha),
                     outer_round, 0, rule);

    // Left rail: brand, expandable module groups, then the identity/status block.
    const float brand_fs = ImGui::GetFontSize() * 1.12f;
    const ImVec2 brand_sz = CalcTitanBrandSize(brand_fs);
    const float brand_x = root_min.x + (rail_w - brand_sz.x) * 0.5f;
    DrawTitanBrand(root_dl,
                   ImVec2(brand_x,
                          root_min.y + (rail_header_h - brand_sz.y) * 0.5f +
                              1.0f * layout_scale),
                   brand_fs, content_alpha);
    root_dl->AddLine(
        ImVec2(root_min.x + 12.0f * layout_scale,
               root_min.y + rail_header_h),
        ImVec2(rail_right - 12.0f * layout_scale,
               root_min.y + rail_header_h),
        ColorU32(UI::T.divider, content_alpha), rule);

    const float identity_h = ImMax(62.0f, 66.0f * layout_scale);
    const float status_h = ImMax(26.0f, 28.0f * layout_scale);
    const float rail_inner_pad = ImMax(8.0f, 9.0f * layout_scale);
    const float status_y = root_max.y - rail_inner_pad - status_h;
    const float identity_y = status_y - identity_h - 5.0f * layout_scale;
    const ImVec2 nav_origin(root_min.x + rail_inner_pad,
                            root_min.y + rail_header_h + 5.0f * layout_scale);
    const ImVec2 nav_size(
        rail_w - rail_inner_pad * 2.0f,
        ImMax(80.0f, identity_y - nav_origin.y - 7.0f * layout_scale));
    DrawWorkbenchNavigation(state, metrics, nav_origin, nav_size,
                            module_names, module_icons, s_module_page_memory);

    ImGui::SetCursorScreenPos(
        ImVec2(root_min.x + rail_inner_pad, identity_y));
    DrawSidebarIdentityCard(rail_w - rail_inner_pad * 2.0f,
                            identity_h, layout_scale);

    {
        const auto& driver_ui = GetCachedDriverUiStatus();
        const bool driver_ready = driver_ui.startup_ready;
        const float dot_r = ImMax(2.8f, 3.0f * layout_scale);
        const float status_center_y = status_y + status_h * 0.5f;
        const float status_left = root_min.x + rail_inner_pad + 3.0f * layout_scale;
        root_dl->AddCircleFilled(
            ImVec2(status_left + dot_r, status_center_y),
            dot_r,
            ColorU32(driver_ready ? UI::T.success : UI::T.warn, 0.96f),
            12);
        const char* status_text = driver_ready ? "运行中" : "等待驱动";
        const float status_fs = ImGui::GetFontSize() * 0.67f;
        const ImVec2 status_sz =
            CalcStaticTextSizeCached(ImGui::GetFont(), status_fs, status_text);
        root_dl->AddText(
            ImGui::GetFont(), status_fs,
            SnapText(ImVec2(status_left + dot_r * 2.0f + 7.0f * layout_scale,
                            status_center_y - status_sz.y * 0.5f)),
            ColorU32(UI::T.muted, 0.88f), status_text);

        char fps_text[24];
        std::snprintf(fps_text, sizeof(fps_text), "%.0f FPS",
                      (double)ImGui::GetIO().Framerate);
        const ImVec2 fps_sz =
            CalcStaticTextSizeCached(ImGui::GetFont(), status_fs, fps_text);
        root_dl->AddText(
            ImGui::GetFont(), status_fs,
            SnapText(ImVec2(rail_right - rail_inner_pad - fps_sz.x,
                            status_center_y - fps_sz.y * 0.5f)),
            ColorU32(UI::T.muted, 0.78f), fps_text);
    }

    // Right header: breadcrumb and close action; configuration saves automatically.
    const float tool_size = ImMax(42.0f, 42.0f * layout_scale);
    const float tool_y =
        root_min.y + (content_header_h - tool_size) * 0.5f + 1.0f * layout_scale;
    const ImVec2 close_min(root_max.x - pad - tool_size, tool_y);
    if (DrawTitanHeaderToolButton("WorkbenchClose", ICON_FA_XMARK,
                                  close_min, tool_size, layout_scale, UI::T.danger, true)) {
        RequestTitanOverlayExit(main_thread_flag, &state);
    }
    ImFont* header_font = ImGui::GetFont();
    const int safe_module = std::clamp(state.module, 0, 4);
    const char* module_name = module_names[safe_module];
    const char* module_icon = module_icons[safe_module];
    const char* page_name = TitanPageNameForModule(state, state.page);
    if (!page_name || !page_name[0]) page_name = "功能总览";
    const float crumb_icon_fs = ImGui::GetFontSize() * 0.96f;
    const float crumb_fs = ImGui::GetFontSize() * 0.86f;
    const float crumb_x = rail_right + pad;
    const float crumb_center_y = root_min.y + content_header_h * 0.5f + 1.0f * layout_scale;
    const ImVec2 crumb_icon_sz =
        CalcStaticTextSizeCached(header_font, crumb_icon_fs, module_icon);
    root_dl->AddText(
        header_font, crumb_icon_fs,
        SnapText(ImVec2(crumb_x, crumb_center_y - crumb_icon_sz.y * 0.5f)),
        ColorU32(UI::T.text, 0.96f), module_icon);
    float crumb_cursor = crumb_x + crumb_icon_sz.x + 9.0f * layout_scale;
    const ImVec2 module_sz =
        CalcStaticTextSizeCached(header_font, crumb_fs, module_name);
    root_dl->AddText(
        header_font, crumb_fs,
        SnapText(ImVec2(crumb_cursor, crumb_center_y - module_sz.y * 0.5f)),
        ColorU32(UI::T.text, 0.96f), module_name);
    crumb_cursor += module_sz.x + 9.0f * layout_scale;
    const char* chevron = ">";
    const ImVec2 chevron_sz =
        CalcStaticTextSizeCached(header_font, crumb_fs, chevron);
    root_dl->AddText(
        header_font, crumb_fs,
        SnapText(ImVec2(crumb_cursor, crumb_center_y - chevron_sz.y * 0.5f)),
        ColorU32(UI::T.muted, 0.70f), chevron);
    crumb_cursor += chevron_sz.x + 9.0f * layout_scale;
    const ImVec2 page_sz =
        CalcStaticTextSizeCached(header_font, crumb_fs, page_name);
    const float crumb_clip_right = close_min.x - 14.0f * layout_scale;
    root_dl->PushClipRect(
        ImVec2(rail_right + pad, root_min.y),
        ImVec2(crumb_clip_right, root_min.y + content_header_h), true);
    root_dl->AddText(
        header_font, crumb_fs,
        SnapText(ImVec2(crumb_cursor, crumb_center_y - page_sz.y * 0.5f)),
        ColorU32(UI::T.accent, 0.98f), page_name);
    root_dl->PopClipRect();

    // Workbench canvas. Existing page renderers and all of their bindings stay intact.
    const float content_x = rail_right + pad;
    const float content_y =
        root_min.y + content_header_h + 12.0f * layout_scale;
    const float content_w = ImMax(
        240.0f, root_max.x - pad - content_x);
    const float notice_h = ImMax(44.0f, 44.0f * layout_scale);
    const float notice_y = root_max.y - pad - notice_h;
    const float content_h = ImMax(
        1.0f, notice_y - 8.0f * layout_scale - content_y);
    ImGui::SetCursorScreenPos(ImVec2(content_x, content_y));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, WithAlpha(UI::T.edge, 0.86f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize,
                        ImMax(7.0f, 7.0f * layout_scale));
    ImGui::BeginChild("##workbench_canvas", ImVec2(content_w, content_h),
                      false, ImGuiWindowFlags_AlwaysVerticalScrollbar |
                             ImGuiWindowFlags_NoBackground);
    static int s_scroll_module = -1;
    static int s_scroll_page = -1;
    const bool scroll_context_changed =
        s_scroll_module != state.module || s_scroll_page != state.page;
    if (scroll_context_changed) {
        ImGui::SetScrollY(0.0f);
        s_scroll_module = state.module;
        s_scroll_page = state.page;
    }
    const bool any_popup_open = ImGui::IsPopupOpen(
        nullptr,
        ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    g_workbench_scroll.Prepare(scroll_context_changed || any_popup_open,
                               layout_scale);
    g_workbench_widget_owns_pointer = false;
    ImGui::Dummy(ImVec2(0.0f, g_subtab_page_offset));
    ImGui::PushStyleVar(
        ImGuiStyleVar_Alpha,
        ImGui::GetStyle().Alpha * g_subtab_page_alpha);
    DrawFeaturePanel(state);
    ImGui::PopStyleVar();
    g_workbench_scroll.Update(g_workbench_widget_owns_pointer,
                              !any_popup_open,
                              scroll_context_changed, layout_scale);
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3);
    if (g_ui_edit_save_pending && !ImGui::GetIO().MouseDown[0]) {
        titan::codv::SaveOverlayConfigSnapshot();
        g_ui_edit_save_pending = false;
    }
    DrawInlineSaveStatus(ImVec2(content_x, notice_y), ImVec2(content_w, notice_h), layout_scale);

    ImGui::End();

    // A permanent, read-only companion window. It is deliberately detached
    // from the main shell, has no close affordance, and keeps a clear gutter.
    DrawPersistentPreviewWindow(state, preview_pos, preview_size,
                                layout_scale, content_alpha);

    ImGui::PopStyleVar(3); // WindowPadding + WindowRounding + Alpha
    UI::PopOverlayColors(overlay_colors);
    UI::PopTheme();
    menu_fade.Apply(); // Do not fade gameplay or the status island.
    MaybePersistUiPrefs(state);
    ImGui::GetIO().FontGlobalScale = 1.0f;

    // 菜单全开时灵动岛仍常驻：点一次展开、再点一次收起；关闭菜单后岛也继续在。
    // Keep the island above the expanded menu, but gameplay
    // FOV/trigger/touch visuals must never paint across configuration cards.
    DrawTitanFrameOverlays(screen_w, screen_h, layout_scale, true, false);
    BringDynamicIslandHitToFront();
}

namespace UI {
void RequestTitanOverlayExit(bool* main_thread_flag) {
    ::RequestTitanOverlayExit(main_thread_flag, nullptr);
}
}  // namespace UI
