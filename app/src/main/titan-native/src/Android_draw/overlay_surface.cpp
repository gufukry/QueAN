#include "draw.h"

#include "kernel_driver.h"
#include "runtime/control_runtime.h"

#include <algorithm>
#include <android/log.h>
#include <chrono>

bool permeate_record = false;
bool permeate_record_ini = false;
struct Last_ImRect LastCoordinate = {0, 0, 0, 0};

std::unique_ptr<AndroidImgui> graphics;
ANativeWindow *window = NULL;
android::ANativeWindowCreator::DisplayInfo displayInfo;
ImGuiWindow *g_window = NULL;
int abs_ScreenX = 0, abs_ScreenY = 0;
int native_window_screen_x = 0, native_window_screen_y = 0;

bool g_draw_needs_resize = false;

namespace {

OverlaySurfaceResetCachesFn g_reset_renderer_ui_caches = nullptr;
bool g_restore_root_window_after_recreate = false;
bool g_surface_recreated_since_last_frame = false;
int g_active_surface_w = 0;
int g_active_surface_h = 0;
int g_pending_surface_w = 0;
int g_pending_surface_h = 0;
int g_pending_surface_stable_frames = 0;
int g_recreate_fail_backoff_frames = 0;
constexpr int kSurfaceResizeStableFrames = 3;
constexpr int32_t kOverlayLayer = 900000;
constexpr auto kDisplayInfoRefreshInterval = std::chrono::milliseconds(250);

void ResetRendererUiCachesForSurface(bool rescan_profile) {
    if (g_reset_renderer_ui_caches) {
        g_reset_renderer_ui_caches(rescan_profile);
    } else {
        ::g_window = nullptr;
    }
}

bool RecreateOverlaySurface(bool restore_root_window) {
    if (!::graphics || !::window) {
        return false;
    }
    if (restore_root_window && ::g_window != nullptr) {
        LastCoordinate.Pos_x = ::g_window->Pos.x;
        LastCoordinate.Pos_y = ::g_window->Pos.y;
        LastCoordinate.Size_x = ::g_window->Size.x;
        LastCoordinate.Size_y = ::g_window->Size.y;
    }

    ANativeWindow* old_window = ::window;
    ANativeWindow* new_window = android::ANativeWindowCreator::Create("AImGui",
                                                                      native_window_screen_x,
                                                                      native_window_screen_y,
                                                                      permeate_record);
    if (!new_window) {
        __android_log_print(ANDROID_LOG_ERROR, "TitanSurface",
                            "recreate failed: Create returned null size=%dx%d",
                            native_window_screen_x, native_window_screen_y);
        return false;
    }
    android::ANativeWindowCreator::SetLayer(new_window, kOverlayLayer);

    // Keep the old SurfaceControl alive until the replacement renderer is ready.
    // Android 16 can reject a just-created protected surface for a frame while
    // SurfaceFlinger settles; destroying the old surface first left only the
    // independent status island visible.
    ResetRendererUiCachesForSurface(true);
    graphics->Shutdown();
    if (!graphics->Init_Render(new_window, native_window_screen_x, native_window_screen_y)) {
        __android_log_print(ANDROID_LOG_ERROR, "TitanSurface",
                            "recreate failed: Init_Render size=%dx%d; restoring previous surface",
                            native_window_screen_x, native_window_screen_y);
        ResetRendererUiCachesForSurface(true);
        android::ANativeWindowCreator::Destroy(new_window);
        if (graphics->Init_Render(old_window, g_active_surface_w, g_active_surface_h)) {
            ::window = old_window;
            ::init_My_drawdata();
        } else {
            __android_log_print(ANDROID_LOG_ERROR, "TitanSurface",
                                "recreate rollback failed for previous surface");
        }
        return false;
    }
    ::window = new_window;
    android::ANativeWindowCreator::Destroy(old_window);
    // Mirrors refer to the old SurfaceControl. Rebuild them lazily from the
    // new primary layer after the replacement is fully initialized.
    android::ANativeWindowCreator::ClearAllMirrorSurfaces();
    ::init_My_drawdata();
    g_active_surface_w = native_window_screen_x;
    g_active_surface_h = native_window_screen_y;
    g_restore_root_window_after_recreate = restore_root_window;
    g_surface_recreated_since_last_frame = true;
    return true;
}

} // namespace

void SetOverlaySurfaceResetCachesCallback(OverlaySurfaceResetCachesFn callback) {
    g_reset_renderer_ui_caches = callback;
}

bool CreateOverlaySurface() {
    screen_config();
    if (::window != nullptr) {
        android::ANativeWindowCreator::Destroy(::window);
        ::window = nullptr;
    }
    ::window = android::ANativeWindowCreator::Create("AImGui",
                                                     native_window_screen_x,
                                                     native_window_screen_y,
                                                     permeate_record);
    if (!::window) {
        __android_log_print(ANDROID_LOG_ERROR, "TitanSurface",
                            "create failed size=%dx%d",
                            native_window_screen_x, native_window_screen_y);
        return false;
    }
    android::ANativeWindowCreator::SetLayer(::window, kOverlayLayer);
    g_active_surface_w = native_window_screen_x;
    g_active_surface_h = native_window_screen_y;
    g_pending_surface_w = 0;
    g_pending_surface_h = 0;
    g_pending_surface_stable_frames = 0;
    g_recreate_fail_backoff_frames = 0;
    return true;
}

bool InitOverlaySurfaceRenderer() {
    if (!::graphics || !::window) {
        return false;
    }
    return graphics->Init_Render(::window, native_window_screen_x, native_window_screen_y);
}

void ProcessOverlayMirrorDisplay(bool enabled) {
    static bool mirror_active = false;
    const bool should_mirror = enabled && !permeate_record;
    if (should_mirror) {
        android::ANativeWindowCreator::ProcessMirrorDisplay(false);
    } else if (mirror_active) {
        android::ANativeWindowCreator::ClearAllMirrorSurfaces();
    }
    mirror_active = should_mirror;
}

bool ConsumeOverlayResizeFlag() {
    const bool resize = ::g_draw_needs_resize;
    ::g_draw_needs_resize = false;
    return resize;
}

bool ConsumeOverlaySurfaceRecreatedFlag() {
    const bool recreated = g_surface_recreated_since_last_frame;
    g_surface_recreated_since_last_frame = false;
    return recreated;
}

void DestroyOverlaySurface() {
    // Texture handles must be released while the renderer/context is still alive.
    ResetRendererUiCachesForSurface(false);
    if (::graphics) {
        ::graphics->Shutdown();
        ::graphics.reset();
    }
    if (::window != nullptr) {
        android::ANativeWindowCreator::Destroy(::window);
        ::window = nullptr;
    }
    android::ANativeWindowCreator::ClearProcessMirrorDisplayCaches();
    g_active_surface_w = 0;
    g_active_surface_h = 0;
    g_pending_surface_w = 0;
    g_pending_surface_h = 0;
    g_pending_surface_stable_frames = 0;
    g_recreate_fail_backoff_frames = 0;
    g_surface_recreated_since_last_frame = false;
    ::g_draw_needs_resize = false;
}

bool ConsumeRestoreRootWindowAfterRecreate() {
    const bool restore = g_restore_root_window_after_recreate;
    g_restore_root_window_after_recreate = false;
    return restore;
}

void screen_config() {
    static auto s_last_display_refresh = std::chrono::steady_clock::time_point{};
    const auto now = std::chrono::steady_clock::now();
    if (s_last_display_refresh.time_since_epoch().count() == 0 ||
        now - s_last_display_refresh >= kDisplayInfoRefreshInterval ||
        ::displayInfo.width <= 0 ||
        ::displayInfo.height <= 0) {
        ::displayInfo = android::ANativeWindowCreator::GetDisplayInfo();
        s_last_display_refresh = now;
    }
    // native_window_screen_x/y 跟随当前真实显示方向；abs_ScreenX/Y 保留长边/短边语义，
    // 供驱动触摸、陀螺仪和游戏坐标继续使用原来的 landscape-domain 约定。
    const int display_w = std::max(1, ::displayInfo.width);
    const int display_h = std::max(1, ::displayInfo.height);
    ::displayInfo.width = display_w;
    ::displayInfo.height = display_h;
    ::native_window_screen_x = display_w;
    ::native_window_screen_y = display_h;
    ::abs_ScreenX = std::max(display_w, display_h);
    ::abs_ScreenY = std::min(display_w, display_h);
}

bool drawBegin() {
    const int prev_orientation = (int)::displayInfo.orientation;
    screen_config();
    if (g_active_surface_w <= 0 || g_active_surface_h <= 0) {
        g_active_surface_w = ::native_window_screen_x;
        g_active_surface_h = ::native_window_screen_y;
    }
    const bool window_size_changed =
        g_active_surface_w > 0 && g_active_surface_h > 0 &&
        (g_active_surface_w != ::native_window_screen_x || g_active_surface_h != ::native_window_screen_y);
    const bool orientation_changed = prev_orientation != (int)::displayInfo.orientation;
    bool stable_size_change = false;
    if (window_size_changed) {
        if (g_pending_surface_w == ::native_window_screen_x &&
            g_pending_surface_h == ::native_window_screen_y) {
            ++g_pending_surface_stable_frames;
        } else {
            g_pending_surface_w = ::native_window_screen_x;
            g_pending_surface_h = ::native_window_screen_y;
            g_pending_surface_stable_frames = 1;
        }
        stable_size_change = g_pending_surface_stable_frames >= kSurfaceResizeStableFrames;
    } else {
        g_pending_surface_w = 0;
        g_pending_surface_h = 0;
        g_pending_surface_stable_frames = 0;
    }

    const bool renderer_recreate_requested = ::graphics && ::graphics->NeedsRecreate();
    if (::permeate_record_ini || stable_size_change || renderer_recreate_requested) {
        if (g_recreate_fail_backoff_frames > 0) {
            --g_recreate_fail_backoff_frames;
            return false;
        }
        const bool recording_recreate = ::permeate_record_ini;
        const bool preserve_root_window =
            ::permeate_record_ini || (renderer_recreate_requested && !window_size_changed && !orientation_changed);
        if (RecreateOverlaySurface(preserve_root_window)) {
            if (recording_recreate) {
                ::permeate_record_ini = false;
            }
            g_pending_surface_w = 0;
            g_pending_surface_h = 0;
            g_pending_surface_stable_frames = 0;
            g_recreate_fail_backoff_frames = 0;
            ::g_draw_needs_resize = true;
        } else {
            // 退避 30 帧 = 转屏失败后半秒不再尝试重建，和 main.cpp 里 draw 失败
            // 的重试叠起来就是肉眼可见的黑屏冻结。重建失败几乎都是 surface 还没
            // 就绪的瞬时态，下一帧再试即可；3 帧只是防止在彻底坏掉的表面上空转。
            g_recreate_fail_backoff_frames = 3;
            return false;
        }
    } else if (window_size_changed || orientation_changed) {
        // 没走 recreate（permeate_record_ini=false 且仅方向变了，没改 native size），
        // ImGui io.DisplaySize 仍然要跟着切，否则命中测试坐标用错。
        ::g_draw_needs_resize = true;
    }

    static int orientation = -1;
    if (orientation_changed || orientation != (int)displayInfo.orientation) {
        orientation = (int)displayInfo.orientation;
        Touch::setOrientation((int)displayInfo.orientation);
        titan::codv::SetControlDisplayOrientation((int)displayInfo.orientation);
        titan::driver::SetKernelDriverTouchOrientation((int)displayInfo.orientation);
    }
    Touch::RefreshScreenSize({(float)::abs_ScreenX, (float)::abs_ScreenY});
    return true;
}
