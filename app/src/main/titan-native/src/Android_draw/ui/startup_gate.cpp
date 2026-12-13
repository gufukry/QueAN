#include "ui_common.h"
#include "draw.h"

#include "kernel_driver.h"
#include "runtime/codv_runtime.h"
#include "runtime/overlay_config_state.h"
#include "runtime_config.h"
#include "../../runtime/native_diagnostics.h"

#include "TouchHelperA.h"
#include "AndroidImgui.h"
#include "my_imgui.h"

#include "My_font/fontawesome-brands.h"
#include "My_font/fontawesome-regular.h"
#include "My_font/fontawesome-solid.h"
#include "My_font/gui_icon.h"

#include <cstdio>
#include <cstring>

namespace UI {
namespace {

struct StartupDriverOption {
    const char* id;
    const char* name;
    const char* detail;
    const char* probe_path;
};

enum class StartupDriverStage {
    Select,
    Initializing,
    Ready,
    Failed
};

const char* StartupDriverIdForKind(titan::driver::KernelDriverKind kind) {
    switch (kind) {
        case titan::driver::KernelDriverKind::Paradise: return "paradise";
        case titan::driver::KernelDriverKind::RtHookNoBuffer: return "rt_hook_no_buffer";
        default: return nullptr;
    }
}
int StartupDriverIndexForKind(const StartupDriverOption* drivers,
                              int driver_count,
                              titan::driver::KernelDriverKind kind) {
    const char* id = StartupDriverIdForKind(kind);
    if (!id) {
        return -1;
    }
    for (int i = 0; i < driver_count; ++i) {
        if (std::strcmp(drivers[i].id, id) == 0) {
            return i;
        }
    }
    return -1;
}

bool TryInitStartupDriver(const StartupDriverOption& driver, char* reason, size_t reason_size) {
    titan::diagnostics::Log("startup_gate.begin", "requested=%s", driver.id);
    titan::driver::KernelDriverConfig config = titan::driver::GetKernelDriverConfig();
    if (!titan::driver::TryParseDriverKindString(driver.id, config)) {
        std::snprintf(reason, reason_size, "unknown driver: %s", driver.id);
        titan::diagnostics::Log("startup_gate.end", "ok=0 reason=unknown_driver");
        return false;
    }
    config.use_system_touch =
        titan::driver::KernelDriverUsesSystemTouchByDefault(config.kind);
    config.use_system_gyro =
        titan::driver::KernelDriverUsesSystemGyroByDefault(config.kind);
    config = titan::driver::NormalizeKernelDriverConfig(config);

    titan::codv::Shutdown();
    titan::driver::ShutdownKernelDriverServices();
    titan::driver::ConfigureKernelDriver(config);
    titan::driver::InitKernelDriverServices({(float)::abs_ScreenX, (float)::abs_ScreenY});
    titan::diagnostics::Log("startup_gate.touch_reader.begin");
    const bool touch_reader_ready = Touch::Init({(float)::abs_ScreenX, (float)::abs_ScreenY}, true);
    titan::diagnostics::Log("startup_gate.touch_reader.end", "ok=%d", touch_reader_ready);
    Touch::setOrientation((int)displayInfo.orientation);
    titan::driver::SetKernelDriverTouchOrientation((int)displayInfo.orientation);

    if (!titan::driver::KernelDriverRuntimeBootstrapReady()) {
        titan::driver::SetKernelDriverGatePassed(false);
        const auto status = titan::driver::GetKernelDriverBackendStatus();
        if (!status.memory_ready) {
            std::snprintf(reason, reason_size,
                          "%s connection failed: %s", driver.name, status.last_error);
        } else if (status.target_pid > 0 && status.touch_enabled && !status.touch_ready) {
            std::snprintf(reason, reason_size,
                          "%s touch initialization failed: %s", driver.name, status.last_error);
        } else if (status.target_pid > 0 && status.gyro_enabled && !status.gyro_ready) {
            std::snprintf(reason, reason_size,
                          "%s gyro initialization failed: %s", driver.name, status.last_error);
        } else {
            std::snprintf(reason, reason_size, "%s",
                          titan::driver::KernelDriverBackendStatusSummary());
        }
        titan::diagnostics::Log("startup_gate.end", "ok=0 reason=%s", reason);
        return false;
    }

    titan::driver::SetKernelDriverGatePassed(true);
    titan::diagnostics::Log("startup_gate.config.begin");
    titan::codv::TitanRuntimeConfig disk = titan::codv::LoadRuntimeConfig();
    if (!disk.raw_json.empty()) {
        CheatConfig snapshot = titan::codv::GetOverlayConfigSnapshot();
        titan::codv::ApplyRuntimeConfig(disk, snapshot);
        titan::codv::SetOverlayConfigSnapshotFromDisk(snapshot);
    }
    std::snprintf(reason, reason_size, "%s ready", driver.name);
    titan::diagnostics::Log("startup_gate.end", "ok=1");
    titan::diagnostics::SnapshotMappings();
    return true;
}

bool TryAutoInitConfiguredStartupDriver(const StartupDriverOption* drivers,
                                        int driver_count,
                                        int* selected,
                                        char* status_text,
                                        size_t status_size) {
    const auto kind = titan::driver::GetKernelDriverConfig().kind;
    const int index = StartupDriverIndexForKind(drivers, driver_count, kind);
    if (index < 0) {
        return false;
    }
    if (selected) {
        *selected = index;
    }
    char reason[160] = {};
    if (TryInitStartupDriver(drivers[index], reason, sizeof(reason))) {
        std::snprintf(status_text, status_size, "%s 已按 APK 配置就绪", drivers[index].name);
        return true;
    }
    std::snprintf(status_text, status_size, "%s", reason);
    return false;
}

void DrawStatusDot(ImVec4 color, float alpha = 1.0f) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float r = ImGui::GetTextLineHeight() * 0.28f;
    ImVec2 c(p.x + r + 2.0f, p.y + ImGui::GetTextLineHeight() * 0.5f);
    dl->AddCircleFilled(c, r * 1.85f, ImGui::ColorConvertFloat4ToU32(ImVec4(color.x, color.y, color.z, 0.16f * alpha)), 18);
    dl->AddCircleFilled(c, r, ImGui::ColorConvertFloat4ToU32(ImVec4(color.x, color.y, color.z, color.w * alpha)), 18);
    ImGui::Dummy(ImVec2((r + 2.0f) * 2.0f, ImGui::GetTextLineHeight()));
}

bool DrawStartupDriverOptionCard(const StartupDriverOption& driver,
                                 bool active,
                                 ImVec2 size,
                                 float index_seed,
                                 float gate_scale,
                                 float alpha = 1.0f) {
    (void)index_seed;
    gate_scale = ImClamp(gate_scale, 1.0f, 1.70f);
    ImGui::PushID(driver.id);
    const bool clicked = ImGui::InvisibleButton("##startup_driver_option", size, ImGuiButtonFlags_PressedOnClick);
    const bool hovered = ImGui::IsItemHovered() && ImGui::IsMouseDown(ImGuiMouseButton_Left);
    const ImVec2 mn = ImGui::GetItemRectMin();
    const ImVec2 mx = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    const float r = 10.0f * gate_scale;
    dl->AddRectFilled(ImVec2(mn.x, mn.y + 2.0f), ImVec2(mx.x, mx.y + 2.0f),
                      ColorU32(ImVec4(0.0f, 0.0f, 0.0f, 1.0f), 0.10f * alpha), r);
    const ImVec4 fill = active ? T.accent_soft
                                : (hovered ? T.hover_soft : T.surface_alt);
    const ImVec4 border = active ? T.accent : T.border;
    // 驱动卡直接盖在游戏画面上,半透明底会把画面透上来 = 磨砂感。参考菜单卡片是实底。
    dl->AddRectFilled(mn, mx, ColorU32(Opaque(fill), alpha), r);
    dl->AddRect(mn, mx, ColorU32(Opaque(border), (active ? 1.0f : 0.62f) * alpha), r, 0, active ? 2.0f : 1.2f);

    if (active) {
        const float bar_x0 = mn.x + 8.0f * gate_scale;
        const float bar_x1 = bar_x0 + 4.0f * gate_scale;
        const float bar_y0 = mn.y + 14.0f * gate_scale;
        const float bar_y1 = mx.y - 14.0f * gate_scale;
        dl->AddRectFilled(ImVec2(bar_x0, bar_y0), ImVec2(bar_x1, bar_y1),
                          ColorU32(T.accent, alpha), 2.0f * gate_scale);
    }

    ImFont* font = ImGui::GetFont();
    ImFont* icon_font = ::icon_font_2 ? ::icon_font_2 : font;
    const char* icon = ICON_FA_MICROCHIP;
    const float icon_fs = ImGui::GetFontSize() * 1.05f;
    const ImVec2 icon_sz = CalcStaticTextSizeCached(icon_font, icon_fs, icon);
    const ImVec2 icon_pos(mn.x + 22.0f * gate_scale, mn.y + 18.0f * gate_scale);
    dl->AddText(icon_font, icon_fs, icon_pos,
                ColorU32(active ? T.accent : T.muted, alpha), icon);

    const float title_fs = ImGui::GetFontSize() * 1.14f;
    const float sub_fs = ImGui::GetFontSize() * 0.88f;
    dl->AddText(font, title_fs,
                ImVec2(mn.x + 22.0f * gate_scale + icon_sz.x + 10.0f * gate_scale,
                       mn.y + 16.0f * gate_scale),
                ColorU32(active ? T.text : T.text, alpha), driver.name);
    dl->AddText(font, sub_fs,
                ImVec2(mn.x + 22.0f * gate_scale,
                       mn.y + 20.0f * gate_scale + title_fs + 7.0f * gate_scale),
                ColorU32(active ? T.muted : T.faint, alpha), driver.detail);

    if (active) {
        const char* check = ICON_FA_CHECK;
        const float check_fs = ImGui::GetFontSize() * 0.82f;
        const ImVec2 check_sz = CalcStaticTextSizeCached(icon_font, check_fs, check);
        const ImVec2 check_c(mx.x - 22.0f * gate_scale, mx.y - 22.0f * gate_scale);
        dl->AddCircleFilled(check_c, 12.0f * gate_scale, ColorU32(T.accent, alpha));
        dl->AddCircle(check_c, 14.5f * gate_scale, ColorU32(T.accent, 0.45f * alpha), 24, 1.4f);
        dl->AddText(icon_font, check_fs,
                    ImVec2(check_c.x - check_sz.x * 0.5f, check_c.y - check_sz.y * 0.5f),
                    ColorU32(Opaque(T.accent_ink), alpha), check);
    }

    ImGui::PopID();
    return clicked;
}

}  // namespace

bool DrawStartupDriverGate(bool* main_thread_flag) {
    static const StartupDriverOption kDrivers[] = {
        {"paradise", "待添加", "驱动待添加", ""},
        {"hook", "待添加", "驱动待添加", ""},
        {"rt_hook_no_buffer", "待添加", "驱动待添加", ""},
        {"twt", "待添加", "驱动待添加", ""},
    };

    static StartupDriverStage stage = StartupDriverStage::Select;
    static int selected = -1;
    static float gate_anim = 0.0f;
    static char status_text[160] = "请选择当前驱动。";
    static bool auto_config_attempted = false;
    static double next_connection_retry = 0.0;
    const int driver_count = (int)(sizeof(kDrivers) / sizeof(kDrivers[0]));

    if (!auto_config_attempted && stage == StartupDriverStage::Select) {
        auto_config_attempted = true;
        if (titan::driver::GetKernelDriverConfig().kind != titan::driver::KernelDriverKind::None) {
            stage = StartupDriverStage::Initializing;
            if (TryAutoInitConfiguredStartupDriver(kDrivers, driver_count, &selected,
                                                   status_text, sizeof(status_text))) {
                stage = StartupDriverStage::Ready;
            } else {
                stage = StartupDriverStage::Failed;
            }
        }
    }

    if (stage == StartupDriverStage::Failed && selected >= 0 &&
        ImGui::GetTime() >= next_connection_retry) {
        next_connection_retry = ImGui::GetTime() + 2.0;
        // A loader can finish after the first connection attempt. Re-probe
        // only the selected backend; do not rerun Touch::Init or tear down
        // the reader on every failed attempt.
        titan::driver::InitKernelDriverServices({(float)::abs_ScreenX, (float)::abs_ScreenY});
        if (titan::driver::KernelDriverRuntimeBootstrapReady()) {
            char reason[160] = {};
            if (TryInitStartupDriver(kDrivers[selected], reason, sizeof(reason))) {
                stage = StartupDriverStage::Ready;
            }
            std::snprintf(status_text, sizeof(status_text), "%s", reason);
        } else {
            const auto status = titan::driver::GetKernelDriverBackendStatus();
            std::snprintf(status_text, sizeof(status_text), "%s: %s",
                          kDrivers[selected].name, status.last_error);
        }
    }

    if (stage == StartupDriverStage::Ready) {
        gate_anim = 0.0f;
        return false;
    }

    float dt = ImGui::GetIO().DeltaTime;
    if (dt > 0.05f) dt = 0.05f;
    gate_anim = ImClamp(gate_anim + dt / 0.26f, 0.0f, 1.0f);
    const float gate_ease = gate_anim * gate_anim * (3.0f - 2.0f * gate_anim);
    const float gate_alpha = gate_ease;

    const ImVec2 ui_display = GetUiDisplaySize();
    const float screen_w = ui_display.x;
    const float screen_h = ui_display.y;
    const float short_edge = ImMin(screen_w, screen_h);
    const bool portrait_layout = screen_h > screen_w * 1.10f;
    const float gate_scale = ImClamp(short_edge / 720.0f, 1.0f, 1.55f);
    const int columns = 1;
    const int rows = (driver_count + columns - 1) / columns;
    const float pad = 22.0f * gate_scale;
    const float item_gap = 12.0f * gate_scale;
    const float item_h = (portrait_layout ? 104.0f : 112.0f) * gate_scale;
    const float driver_block_h = rows * item_h + (rows - 1) * item_gap;
    const float desired_w = portrait_layout
        ? ImMax(560.0f * gate_scale, screen_w * 0.86f)
        : ImMax(820.0f * gate_scale, screen_w * 0.38f);
    const float desired_h = pad * 2.0f
        + 76.0f * gate_scale
        + driver_block_h
        + 88.0f * gate_scale;
    const float max_w = screen_w * (portrait_layout ? 0.94f : 0.72f);
    const float max_h = screen_h * (portrait_layout ? 0.62f : 0.58f);
    ImVec2 window_size(ImMin(desired_w, max_w), ImMin(desired_h, max_h));
    window_size.x = ImMax(window_size.x, ImMin(540.0f * gate_scale, screen_w * 0.92f));
    window_size.y = ImMax(window_size.y, ImMin(330.0f * gate_scale, screen_h * 0.84f));
    ImVec2 window_pos((screen_w - window_size.x) * 0.5f, (screen_h - window_size.y) * 0.5f);
    window_pos.y += (1.0f - gate_ease) * 26.0f * gate_scale;
    // 与主悬浮窗同一圆角阶梯:面板 14,入场时从 24 收敛。
    const float gate_round = (14.0f + (1.0f - gate_ease) * 10.0f) * gate_scale;

    PushTheme();
    ImGui::SetNextWindowSize(window_size, ImGuiCond_Always);
    ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pad, pad));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * gate_alpha);
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize
                            | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar
                            | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBackground;
    ImGui::Begin("##StartupDriverGate", main_thread_flag, flags);
    ::g_window = ImGui::GetCurrentWindow();
    const float gate_text_scale = ImClamp(gate_scale * 0.94f, 1.0f, 1.28f);
    ImGui::SetWindowFontScale(gate_text_scale);

    ImDrawList* root_dl = ImGui::GetWindowDrawList();
    const ImVec2 root_min = ImGui::GetWindowPos();
    const ImVec2 root_max(root_min.x + ImGui::GetWindowSize().x, root_min.y + ImGui::GetWindowSize().y);

    root_dl->PushClipRectFullScreen();
    for (int i = 2; i >= 1; --i) {
        const float sp = (float)i * 5.0f * gate_scale;
        const ImVec2 sh_min(root_min.x - sp, root_min.y - sp + 4.0f * gate_scale);
        const ImVec2 sh_max(root_max.x + sp, root_max.y + sp + 4.0f * gate_scale);
        const float a = gate_alpha * (0.030f + 0.010f * (float)i);
        root_dl->AddRectFilled(sh_min, sh_max,
                               ColorU32(ImVec4(0.0f, 0.0f, 0.0f, 1.0f), a),
                               gate_round + sp);
    }
    root_dl->PopClipRect();

    root_dl->AddRectFilled(root_min, root_max, ColorU32(Opaque(T.surface), gate_alpha), gate_round);

    root_dl->AddRect(root_min, root_max, ColorU32(Opaque(T.edge), gate_alpha), gate_round, 0, 1.2f);
    root_dl->AddLine(ImVec2(root_min.x + pad, root_min.y + 70.0f * gate_scale),
                     ImVec2(root_max.x - pad, root_min.y + 70.0f * gate_scale),
                     ColorU32(T.divider, 0.54f * gate_alpha), 1.0f);

    ImGui::BeginGroup();
    ImGui::PushStyleColor(ImGuiCol_Text, T.text);
    ImGui::SetWindowFontScale(gate_text_scale * 1.18f);
    ImGui::TextUnformatted(ICON_FA_MICROCHIP "  选择驱动");
    ImGui::SetWindowFontScale(gate_text_scale);
    ImGui::PopStyleColor();
    ImGui::SameLine();
    const float exit_w = 128.0f * gate_scale;
    const float exit_h = 44.0f * gate_scale;
    const float badge_inline_pad = 10.0f * gate_scale;
    float right_align_x = ImGui::GetWindowContentRegionMax().x - exit_w - badge_inline_pad - 108.0f * gate_scale;
    if (right_align_x > ImGui::GetCursorPosX()) {
        ImGui::SetCursorPosX(right_align_x);
    }
    Badge(selected >= 0 ? kDrivers[selected].name : "尚未选择", T.accent, T.accent_soft);
    ImGui::SameLine(0.0f, badge_inline_pad);
    if (SecondaryButton(ICON_FA_POWER_OFF "  退出程序", ImVec2(exit_w, exit_h))) {
        RequestTitanOverlayExit(main_thread_flag);
    }
    ImGui::EndGroup();
    Caption("直接选择当前驱动，不执行刷入脚本；如需长期保存请到 APK 运行配置中保存。");

    Spacer(14.0f * gate_scale);

    // Four independent backends must remain reachable on short displays.
    // Keep the existing single-column cards, but scroll their own region.
    const float choices_h = ImMax(item_h, ImGui::GetContentRegionAvail().y - 88.0f * gate_scale);
    ImGui::BeginChild("##StartupDriverChoices", ImVec2(0.0f, choices_h), false);
    const float row_avail = ImGui::GetContentRegionAvail().x;
    const float item_w = (row_avail - item_gap * (columns - 1)) / (float)columns;
    for (int i = 0; i < driver_count; ++i) {
        if (i % columns != 0) ImGui::SameLine(0.0f, item_gap);
        const bool active = selected == i;
        const bool clicked = DrawStartupDriverOptionCard(kDrivers[i], active, ImVec2(item_w, item_h), (float)i, gate_scale, gate_alpha);
        if (clicked) {
            selected = i;
            stage = StartupDriverStage::Initializing;
            snprintf(status_text, sizeof(status_text), "正在激活 %s ...", kDrivers[i].name);
            char reason[128] = {};
            if (TryInitStartupDriver(kDrivers[i], reason, sizeof(reason))) {
                stage = StartupDriverStage::Ready;
                snprintf(status_text, sizeof(status_text), "%s 本次运行已就绪；长期保存请到 APK 运行配置。", kDrivers[i].name);
            } else {
                stage = StartupDriverStage::Failed;
                snprintf(status_text, sizeof(status_text), "%s", reason);
            }
        }
    }

    ImGui::EndChild();

    Spacer(14.0f * gate_scale);
    ImVec4 dot = T.muted;
    if (stage == StartupDriverStage::Initializing) dot = T.warn;
    if (stage == StartupDriverStage::Failed) dot = T.danger;
    DrawStatusDot(dot, gate_alpha);
    ImGui::SameLine(0.0f, 8.0f);
    {
        ImGui::PushStyleColor(ImGuiCol_Text, T.muted);
        const char* state_label = "等待驱动";
        if (stage == StartupDriverStage::Initializing) state_label = "正在初始化";
        if (stage == StartupDriverStage::Failed) state_label = "初始化失败";
        ImGui::TextUnformatted(state_label);
        ImGui::SameLine(0.0f, 8.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, T.faint);
        ImGui::TextWrapped("%s", status_text);
        ImGui::PopStyleColor();
        ImGui::PopStyleColor();

        if (stage == StartupDriverStage::Failed) {
            Spacer(10.0f * gate_scale);
            if (PrimaryButton(ICON_FA_XMARK "  关闭悬浮窗", ImVec2(0.0f, 38.0f * gate_scale))) {
                RequestTitanOverlayExit(main_thread_flag);
            }
        }
    }

    ImGui::SetWindowFontScale(1.0f);
    ImGui::End();
    ImGui::PopStyleVar(2);
    PopTheme();
    return true;
}

}  // namespace UI
