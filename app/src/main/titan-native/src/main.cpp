#include "draw.h"
#include "AndroidImgui.h"
#include "GraphicsManager.h"
#include "kernel_driver.h"
#include "CODV/codv_bridge.h"
#include "CODV/config/runtime_config.h"
#include "CODV/config/touch_output_policy.h"
#include "CODV/radar/radar_settings.h"
#include "CODV/runtime/overlay_config_state.h"
#include "CODV/state/cheat_state.h"
#include "runtime/native_launch_config.h"
#include "runtime/native_diagnostics.h"
#include "runtime/volume_key_monitor.h"

#include <atomic>
#include <algorithm>
#include <cstdio>
#include <string>
#include <time.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/system_properties.h>
#include <android/log.h>

std::atomic<bool> g_menu_visible{true};
std::atomic<bool> g_app_running{true};

static void DisableOemDisplayTrace() {
    (void)::setenv("DEBUG_ATRACE_TAG", "0", 1);
    (void)::setenv("ATRACE_TAG", "0", 1);
    (void)__system_property_set("debug.atrace.tags.enableflags", "0");
    (void)__system_property_set("persist.debug.atrace.tags.enableflags", "0");
}

static void SetupCgroupBypass() {
    const pid_t pid = ::getpid();
    char cgroup_path[256];
    std::snprintf(cgroup_path, sizeof(cgroup_path),
                  "/sys/fs/cgroup/uid_0/pid_%d", pid);

    constexpr uid_t kSystemUid = 1000;
    constexpr gid_t kSystemGid = 1000;

    {
        std::string partial(cgroup_path);
        for (size_t i = 1; i < partial.size(); ++i) {
            if (partial[i] != '/') continue;
            partial[i] = '\0';
            if (::mkdir(partial.c_str(), 0775) != 0 && errno != EEXIST) {
                __android_log_print(ANDROID_LOG_WARN, "TitanCgroup",
                                    "mkdir parent %s failed errno=%d", partial.c_str(), errno);
            }
            partial[i] = '/';
        }
        if (::mkdir(partial.c_str(), 0775) != 0 && errno != EEXIST) {
            __android_log_print(ANDROID_LOG_WARN, "TitanCgroup",
                                "mkdir %s failed errno=%d", cgroup_path, errno);
            return;  // 失败直接退出 setup，剩余步骤无意义。
        }
    }

    if (::chown(cgroup_path, kSystemUid, kSystemGid) != 0) {
        __android_log_print(ANDROID_LOG_WARN, "TitanCgroup",
                            "chown dir %s failed errno=%d", cgroup_path, errno);
    }
    if (::chmod(cgroup_path, 0775) != 0) {
        __android_log_print(ANDROID_LOG_WARN, "TitanCgroup",
                            "chmod dir %s failed errno=%d", cgroup_path, errno);
    }

    if (DIR* dir = ::opendir(cgroup_path)) {
        while (dirent* entry = ::readdir(dir)) {
            if (entry->d_name[0] == '.') continue;  // 跳过 . 和 ..
            char child_path[512];
            std::snprintf(child_path, sizeof(child_path), "%s/%s", cgroup_path, entry->d_name);
            (void)::chown(child_path, kSystemUid, kSystemGid);
            (void)::chmod(child_path, 0775);
        }
        ::closedir(dir);
    }

    char procs_path[300];
    std::snprintf(procs_path, sizeof(procs_path), "%s/cgroup.procs", cgroup_path);
    if (FILE* f = std::fopen(procs_path, "w")) {
        std::fprintf(f, "%d\n", pid);
        std::fclose(f);
    } else {
        __android_log_print(ANDROID_LOG_WARN, "TitanCgroup",
                            "cgroup.procs write failed errno=%d (pid stays in parent cgroup)", errno);
    }
}
namespace {
constexpr long kNanosPerSecond = 1000000000L;
constexpr long long kFramePacingResetDriftNs = 50000000LL;
constexpr float kNoDrawableIdleFps = 5.0f;
// drawBegin/NewFrame/EndFrame 失败绝大多数是 swapchain OUT_OF_DATE(转屏、分辨率变化),
// 正确处理是下一帧立刻重建。原来的 16ms<<streak 指数退避会一路涨到 200ms,
// 和 overlay_surface 的重建退避叠在一起就是几秒钟的黑屏/冻结。
constexpr int kDrawRetryDelayUs = 2000;
// 退避从"最长 200ms/次"降到 2ms/次后，300 次只有 0.6 秒就退出了。
// 放宽到 3000 次 ≈ 6 秒，保持"表面彻底死了才退"的原意。
constexpr int kDrawFailStreakLimit = 3000;

inline void AddNanoseconds(timespec* t, long ns) {
    if (!t) return;
    t->tv_nsec += ns;
    while (t->tv_nsec >= kNanosPerSecond) {
        t->tv_nsec -= kNanosPerSecond;
        t->tv_sec += 1;
    }
}

inline long long DiffNanoseconds(const timespec& lhs, const timespec& rhs) {
    return (lhs.tv_sec - rhs.tv_sec) * 1000000000LL +
           (lhs.tv_nsec - rhs.tv_nsec);
}

void PaceOverlayFrame(float target_fps, timespec* next_frame) {
    if (!next_frame || !(target_fps > 0.0f) || target_fps >= 300.0f) {
        if (next_frame) {
            clock_gettime(CLOCK_MONOTONIC, next_frame);
        }
        return;
    }
    const long frame_ns = static_cast<long>(1000000000.0 / static_cast<double>(target_fps));
    AddNanoseconds(next_frame, frame_ns);
    timespec now{};
    clock_gettime(CLOCK_MONOTONIC, &now);
    if (DiffNanoseconds(*next_frame, now) > 0) {
        while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, next_frame, nullptr) == EINTR) {
        }
        clock_gettime(CLOCK_MONOTONIC, &now);
        if (DiffNanoseconds(now, *next_frame) > kFramePacingResetDriftNs) {
            *next_frame = now;
        }
    } else {
        // 已经错过 deadline 了，再主动睡 1ms 只是把延迟叠得更厚。直接重置时基跑下一帧。
        clock_gettime(CLOCK_MONOTONIC, &now);
        *next_frame = now;
    }
}

// 悬浮窗自己的绘制节拍。只有"功能全关"这一档降频 —— 那是稳定状态，不会在局中反复触发。
// 原来的 300ms/500ms 迟滞机会让帧率在 configured/30/5 之间来回跳(敌人进出视野、快照
// 偶发 stale 都能触发)，跳变那一帧的输入延迟从 8ms 变 200ms，就是"忽卡忽顺"。
float ResolveOverlayRenderFps(const CheatConfig& cfg) {
    const float configured_fps = static_cast<float>(std::clamp(cfg.misc.fps, 30, 240));
    // A close request changes the input target before its final transparent
    // frame. Dropping to 5 FPS here would stretch the remaining fade into steps.
    if (g_menu_visible.load(std::memory_order_relaxed) || IsOverlayMenuDrawn()) {
        return configured_fps;
    }
    if (!cfg.misc.enable_esp && !cfg.misc.show_overlay_minimap) {
        return kNoDrawableIdleFps;
    }
    return configured_fps;
}
}  // namespace

int main(int argc, char *argv[]) {
    // The launcher redirects stdout to a file. Keep newline-terminated prints
    // visible promptly instead of retaining a full stdio buffer until exit.
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
    titan::diagnostics::Initialize();
    titan::diagnostics::Log("startup.platform.begin");
    DisableOemDisplayTrace();
    SetupCgroupBypass();
    titan::diagnostics::Log("startup.platform.end");
    titan::diagnostics::Log("startup.resources.begin");
    const bool resource_ready = titan::codv::EnsureTitanResourceContract();
    titan::diagnostics::Log("startup.resources.end", "ok=%d", resource_ready);

    titan::diagnostics::Log("startup.config.begin");
    const titan::runtime::NativeLaunchConfig launch_config =
        titan::runtime::LoadNativeLaunchConfig(argc, argv);
    titan::diagnostics::Log("startup.config.end", "renderer=%d", static_cast<int>(launch_config.graphics_api));
    permeate_record = launch_config.block_recording;
    titan::radar::RuntimeSettingsStore::Instance().SetEnabled(launch_config.radar_enabled);
    titan::driver::SetKernelDriverGatePassed(false);
    titan::driver::ConfigureKernelDriver(launch_config.driver);

    titan::diagnostics::Log("startup.graphics.begin");
    GraphicsManager::GraphicsAPI graphics_api = launch_config.graphics_api;
    ::graphics = GraphicsManager::getGraphicsInterface(graphics_api);
    if (!::graphics) {
        ::graphics = GraphicsManager::getGraphicsInterface(GraphicsManager::OPENGL);
        graphics_api = GraphicsManager::OPENGL;
    }

    if (!CreateOverlaySurface()) {
        titan::diagnostics::Log("process.exit", "reason=surface_create_failed code=2");
        return 2;
    }
    if (!graphics || !InitOverlaySurfaceRenderer()) {
        if (graphics_api != GraphicsManager::VULKAN) {
            titan::diagnostics::Log("startup.graphics.fallback", "from=opengl to=vulkan");
            __android_log_print(ANDROID_LOG_WARN, "TitanNative", "OpenGL renderer init failed, falling back to Vulkan");
            graphics_api = GraphicsManager::VULKAN;
            ::graphics = GraphicsManager::getGraphicsInterface(GraphicsManager::VULKAN);
            if (!::graphics || !InitOverlaySurfaceRenderer()) {
                __android_log_print(ANDROID_LOG_ERROR, "TitanNative", "Vulkan fallback failed");
                DestroyOverlaySurface();
                titan::diagnostics::Log("process.exit", "reason=vulkan_fallback_failed code=2");
                return 2;
            }
        } else {
            __android_log_print(ANDROID_LOG_ERROR, "TitanNative", "Vulkan renderer init failed");
            DestroyOverlaySurface();
            titan::diagnostics::Log("process.exit", "reason=vulkan_init_failed code=2");
            return 2;
        }
    }
    titan::diagnostics::Log("startup.graphics.end", "renderer=%d", static_cast<int>(graphics_api));

    titan::diagnostics::Log("startup.touch_reader.begin", "screen=%dx%d", ::abs_ScreenX, ::abs_ScreenY);
    const bool touch_reader_ready = Touch::Init({(float)::abs_ScreenX, (float)::abs_ScreenY},
                titan::driver::KernelDriverTouchInputReadOnly(launch_config.driver));
    Touch::setOrientation(displayInfo.orientation);
    titan::driver::SetKernelDriverTouchOrientation((int)displayInfo.orientation);
    titan::diagnostics::Log("startup.touch_reader.end", "ok=%d", touch_reader_ready);

    titan::diagnostics::Log("startup.ui.begin");
    ::init_My_drawdata();
    titan::diagnostics::Log("startup.ui.end");

    titan::runtime::VolumeKeyMonitor volume_key_monitor(g_menu_visible);
    titan::diagnostics::Log("startup.volume_keys.begin");
    const bool volume_keys_ready = volume_key_monitor.Start();
    titan::diagnostics::Log("startup.volume_keys.end", "ok=%d", volume_keys_ready);
    titan::diagnostics::SnapshotMappings();

    bool flag = true;
    const char* exit_reason = "requested";
    g_app_running.store(true);
    int draw_fail_streak = 0;
    timespec next_frame_time{};
    clock_gettime(CLOCK_MONOTONIC, &next_frame_time);
    titan::diagnostics::Log("main.loop.enter");
    while (flag) {
        if (!g_app_running.load()) {
            flag = false;
            break;
        }
        if (!drawBegin()) {
            if (!g_app_running.load() || !flag) {
                break;
            }
            ++draw_fail_streak;
            if (draw_fail_streak > kDrawFailStreakLimit) {
                __android_log_print(ANDROID_LOG_ERROR, "TitanNative",
                                    "drawBegin failed %d times, exiting", draw_fail_streak);
                exit_reason = "draw_begin_failure_limit";
                break;
            }
            usleep(kDrawRetryDelayUs);
            continue;
        }
        // Android 14+ recorders render into a separate VirtualDisplay layer stack.
        // A recordable overlay must mirror itself there even when the legacy
        // mirrorDisplay preference was never written to disk.
        ProcessOverlayMirrorDisplay(launch_config.mirror_display_enabled || !permeate_record);
        const bool resize_this_frame = ConsumeOverlayResizeFlag();
        if (!graphics->NewFrame(resize_this_frame)) {
            if (resize_this_frame) {
                g_draw_needs_resize = true;
            }
            ++draw_fail_streak;
            if (draw_fail_streak > kDrawFailStreakLimit) {
                __android_log_print(ANDROID_LOG_ERROR, "TitanNative",
                                    "NewFrame failed %d times, exiting", draw_fail_streak);
                exit_reason = "new_frame_failure_limit";
                break;
            }
            usleep(kDrawRetryDelayUs);
            continue;
        }
        (void)titan::codv::DrawFrame((float)::abs_ScreenX, (float)::abs_ScreenY);

        Layout_tick_UI(&flag);

        const bool frame_presented = graphics->EndFrame();
        // Menu and disk reloads can change the route without restarting WBC.
        // Derive from all three roles; gyro aim must not mask trigger touch.
        titan::driver::RequestKernelDriverTouchEnabled(
            titan::codv::InputChannelsNeedTouch(
                titan::codv::GetOverlayConfigSnapshotRef().input));
        titan::driver::PumpKernelDriverMainThread();
        if (!flag || !g_app_running.load()) {
            break;
        }
        if (!frame_presented) {
            ++draw_fail_streak;
            if (draw_fail_streak > kDrawFailStreakLimit) {
                __android_log_print(ANDROID_LOG_ERROR, "TitanNative",
                                    "EndFrame failed %d times, exiting", draw_fail_streak);
                exit_reason = "end_frame_failure_limit";
                break;
            }
            usleep(kDrawRetryDelayUs);
            continue;
        }
        draw_fail_streak = 0;
        // 不再给 SurfaceFlinger 投刷新率票：cfg.misc.fps 是悬浮窗自己的绘制帧率，
        // 拿它当全屏图层的 refresh-rate 诉求会把整机(含游戏)的合成刷新率一起拖低。
        PaceOverlayFrame(ResolveOverlayRenderFps(::titan::codv::GetOverlayConfigSnapshotRef()),
                         &next_frame_time);
    }
    // Keep the existing exit code/behavior; record WHY the loop ended instead
    // of incorrectly labelling every disappearing overlay as a segmentation fault.
    titan::diagnostics::Log("main.loop.exit", "reason=%s draw_fail_streak=%d", exit_reason, draw_fail_streak);
    g_app_running.store(false);
    titan::diagnostics::Log("shutdown.surface.begin");
    DestroyOverlaySurface();
    titan::diagnostics::Log("shutdown.surface.end");
    titan::diagnostics::Log("shutdown.volume_keys.begin");
    volume_key_monitor.Stop();
    titan::diagnostics::Log("shutdown.volume_keys.end");
    // 配置落盘在 writer 线程上，_exit(0) 不跑析构，所以这里必须显式等它写完。
    titan::diagnostics::Log("shutdown.config_writer.begin");
    titan::codv::ShutdownOverlayConfigWriter();
    titan::diagnostics::Log("shutdown.config_writer.end");
    titan::codv::Shutdown();
    titan::driver::ShutdownKernelDriverServices();
    titan::diagnostics::Log("shutdown.touch_reader.begin");
    Touch::Close();
    titan::diagnostics::Log("shutdown.touch_reader.end");
    titan::diagnostics::Log("process.exit", "reason=%s code=0", exit_reason);
    _exit(0);
}
