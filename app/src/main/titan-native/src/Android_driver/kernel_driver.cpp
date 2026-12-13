#include "kernel_driver.h"

#include "paradise_api.h"
#include "touch_transform.h"
#include "rt_hook_no_buffer.h"
#include "../runtime/native_diagnostics.h"

#include <android/log.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <memory>
#include <mutex>

namespace titan::driver {
namespace {

constexpr int kTrackedTouchSlots = 16;
constexpr long long kRetryIntervalNs = 1'000'000'000LL;

KernelDriverConfig g_config{};
// g_config.kind 的无锁镜像。只在 ConfigureKernelDriver 持 g_driver_state_mutex 时与
// g_config 一起写入;启动/startup_gate 换驱动之后恒定。BaseRW 的每次内存读走它,
// 不再为取一个枚举去抢这把 recursive_mutex。初值须与 KernelDriverConfig::kind 默认一致。
std::atomic<KernelDriverKind> g_config_kind{KernelDriverKind::Paradise};
std::recursive_mutex g_driver_state_mutex;
std::atomic<bool> g_driver_gate_passed{false};
std::unique_ptr<paradise_driver> g_paradise;
bool g_rt_no_buffer_connected = false;
bool g_rt_no_buffer_target_ready = false;
int g_rt_no_buffer_target_pid = 0;
My_Vector2 g_screen_size{};
int g_target_pid = 0;
bool g_touch_ready = false;
bool g_touch_cleanup_pending = false;
bool g_gyro_ready = false;
bool g_paradise_target_ready = false;
int g_paradise_target_pid = 0;
int g_touch_orientation = 1;
bool g_touch_down_slots[kTrackedTouchSlots]{};
int g_touch_last_x[kTrackedTouchSlots]{};
int g_touch_last_y[kTrackedTouchSlots]{};
int64_t g_touch_last_ns[kTrackedTouchSlots]{};
long long g_last_recovery_ns = 0;
long long g_last_failure_log_ns = 0;
uint64_t g_gyro_output_attempts = 0;
uint64_t g_gyro_output_successes = 0;
uint64_t g_gyro_output_failures = 0;
uint64_t g_touch_down_attempts = 0;
uint64_t g_touch_down_successes = 0;
uint64_t g_touch_up_successes = 0;
int g_last_touch_errno = 0;
long long g_last_touch_failure_log_ns = 0;
float g_last_gyro_output_x = 0.0f;
float g_last_gyro_output_y = 0.0f;
char g_last_driver_error[160] = "not initialized";

long long NowNs() {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<long long>(ts.tv_sec) * 1'000'000'000LL + ts.tv_nsec;
}

void SetDriverStatusMessage(const char* fmt, ...) {
    if (!fmt || !fmt[0]) {
        g_last_driver_error[0] = '\0';
        return;
    }
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(g_last_driver_error, sizeof(g_last_driver_error), fmt, args);
    va_end(args);
}

void CopyStatusText(char* dst, size_t size, const char* src) {
    if (!dst || size == 0) return;
    std::snprintf(dst, size, "%s", src ? src : "");
}

int ClampCoord(float value, float max_value) {
    if (!std::isfinite(value)) return 0;
    return static_cast<int>(std::clamp(value, 0.0f, std::max(1.0f, max_value)));
}

int ClampPortraitX(float value) {
    return ClampCoord(value, std::min(g_screen_size.x, g_screen_size.y));
}

int ClampPortraitY(float value) {
    return ClampCoord(value, std::max(g_screen_size.x, g_screen_size.y));
}

bool IsTrackedSlot(int slot) {
    return slot >= 0 && slot < kTrackedTouchSlots;
}

int BackendTouchSlots(KernelDriverKind) {
    return 10;
}

bool IsBackendTouchSlot(int slot) {
    return IsTrackedSlot(slot) && slot < BackendTouchSlots(g_config.kind);
}

int CountTouchDownSlots() {
    return static_cast<int>(std::count(std::begin(g_touch_down_slots),
                                       std::end(g_touch_down_slots), true));
}

bool AnyTouchDown() {
    return CountTouchDownSlots() != 0;
}

void MarkTouchDown(int slot, bool down) {
    if (!IsTrackedSlot(slot)) return;
    g_touch_down_slots[slot] = down;
    if (!down) {
        g_touch_last_x[slot] = 0;
        g_touch_last_y[slot] = 0;
        g_touch_last_ns[slot] = 0;
    }
}

void RecordTouchDown(int slot, int x, int y) {
    if (!IsTrackedSlot(slot)) return;
    g_touch_down_slots[slot] = true;
    g_touch_last_x[slot] = x;
    g_touch_last_y[slot] = y;
    g_touch_last_ns[slot] = 0;
}

void ResetTouchMoveThrottle() {
    std::fill(std::begin(g_touch_last_x), std::end(g_touch_last_x), 0);
    std::fill(std::begin(g_touch_last_y), std::end(g_touch_last_y), 0);
    std::fill(std::begin(g_touch_last_ns), std::end(g_touch_last_ns), 0);
}

void InvalidateParadiseTouch(const char* reason) {
    // Confirmed in 631: anon_release -> paradise_touch_cleanup destroys all
    // synthetic slots. ENODEV in shushu_touch_handle means uninitialized, not
    // merely an invalid coordinate. No old contact remains to release.
    g_touch_ready = false;
    g_touch_cleanup_pending = false;
    std::fill(std::begin(g_touch_down_slots), std::end(g_touch_down_slots), false);
    ResetTouchMoveThrottle();
    SetDriverStatusMessage("paradise touch invalidated: %s; awaiting reinit", reason);
}

void RecordTouchFailure(const char* action, int error) {
    g_last_touch_errno = error;
    if (g_config.kind == KernelDriverKind::Paradise && error == ENODEV) {
        InvalidateParadiseTouch("kernel session lost");
    }
    const long long now_ns = NowNs();
    if (now_ns - g_last_touch_failure_log_ns >= kRetryIntervalNs) {
        g_last_touch_failure_log_ns = now_ns;
        __android_log_print(ANDROID_LOG_WARN, "TitanTouch",
                            "%s %s failed errno=%d touch_ready=%d; no successful input",
                            DriverKindName(g_config.kind), action, error, g_touch_ready ? 1 : 0);
    }
}

bool MaybeThrottleTouchMove(int slot, int x, int y) {
    constexpr int64_t kMinIntervalNs = 8'000'000;
    if (!IsTrackedSlot(slot) || !g_touch_down_slots[slot]) return false;
    const int64_t now_ns = NowNs();
    const int dx = x - g_touch_last_x[slot];
    const int dy = y - g_touch_last_y[slot];
    if (dx == 0 && dy == 0) return true;
    if (g_touch_last_ns[slot] != 0 &&
        now_ns - g_touch_last_ns[slot] < kMinIntervalNs &&
        dx > -2 && dx < 2 && dy > -2 && dy < 2) {
        return true;
    }
    return false;
}

bool MemoryBackendReady() {
    if (g_config.kind == KernelDriverKind::RtHookNoBuffer) return g_rt_no_buffer_connected;
    return g_config.kind == KernelDriverKind::Paradise && g_paradise != nullptr;
}

bool ParadiseTargetBound() {
    return g_config.kind == KernelDriverKind::Paradise && g_paradise &&
           g_target_pid > 0 &&
           g_paradise_target_ready && g_paradise_target_pid == g_target_pid;
}

void RecordGyroOutput(bool ok, float x, float y) {
    ++g_gyro_output_attempts;
    if (ok) {
        ++g_gyro_output_successes;
        g_last_gyro_output_x = x;
        g_last_gyro_output_y = y;
    } else {
        ++g_gyro_output_failures;
    }
}

void ResetParadiseTargetSession() {
    ShutdownKernelDriverTouch();
    if (g_paradise) {
        if (g_gyro_ready) {
            g_paradise->gyro_update(0.0f, 0.0f, PARADISE_GYRO_MASK_ALL, false);
        }
    }
    g_paradise_target_ready = false;
    g_paradise_target_pid = 0;
    g_gyro_ready = false;
}

bool EnsureParadiseConnected() {
    if (!g_paradise) {
        static diagnostics::AttemptState state;
        diagnostics::Attempt attempt(state, "driver.connect", "paradise", g_target_pid);
        g_paradise = std::make_unique<paradise_driver>();
        attempt.Finish(MemoryBackendReady(), errno, "service_object_created; target_probe_follows");
    }
    return MemoryBackendReady();
}

bool BindParadiseTarget() {
    if (g_target_pid <= 0 || !EnsureParadiseConnected()) {
        g_paradise_target_ready = false;
        g_paradise_target_pid = 0;
        return false;
    }
    if (ParadiseTargetBound()) return true;
    static diagnostics::AttemptState state;
    diagnostics::Attempt attempt(state, "driver.bind", "paradise", g_target_pid);
    if (g_paradise_target_pid > 0 && g_paradise_target_pid != g_target_pid) {
        ResetParadiseTargetSession();
    }
    g_paradise->initialize(g_target_pid);
    int alive = 0;
    if (!g_paradise->is_process_alive(g_target_pid, &alive) || alive == 0) {
        attempt.Finish(false, errno, "target_not_alive");
        SetDriverStatusMessage("paradise target bind failed pid=%d", g_target_pid);
        g_paradise_target_ready = false;
        g_paradise_target_pid = 0;
        return false;
    }
    g_paradise_target_pid = g_target_pid;
    g_paradise_target_ready = true;
    attempt.Finish(true, 0);
    return true;
}

bool EnableParadiseGyro() {
    if (!g_config.enable_gyro) {
        g_gyro_ready = false;
        return false;
    }
    if (!BindParadiseTarget()) {
        g_gyro_ready = false;
        SetDriverStatusMessage("paradise gyro waiting target pid");
        return false;
    }
    static diagnostics::AttemptState state;
    diagnostics::Attempt attempt(state, "driver.gyro.init", "paradise", g_target_pid);
    g_gyro_ready = g_paradise->gyro_update(
        0.0f, 0.0f, PARADISE_GYRO_MASK_ALL, true);
    attempt.Finish(g_gyro_ready, errno);
    if (g_gyro_ready) {
        g_last_recovery_ns = 0;
        SetDriverStatusMessage("paradise gyro ready pid=%d", g_target_pid);
    } else {
        SetDriverStatusMessage("paradise gyro enable failed pid=%d", g_target_pid);
    }
    return g_gyro_ready;
}

void DisplayToPhysicalScreen(int sx, int sy, int& px, int& py) {
    const TouchTransform::ScreenSize screen =
        TouchTransform::MakeScreenSize(g_screen_size);
    const My_Vector2 out = TouchTransform::DisplayToPhysicalNoScale(
        My_Vector2(static_cast<float>(sx), static_cast<float>(sy)),
        screen,
        g_touch_orientation);
    px = ClampCoord(out.x, screen.short_edge);
    py = ClampCoord(out.y, screen.long_edge);
}

enum class TouchAction { Down, Move };
enum class TouchSpace { Raw, Display };

bool TouchDispatch(TouchAction action, TouchSpace space,
                   int slot, int x, int y) {
    if (!g_config.enable_touch || !g_touch_ready || g_touch_cleanup_pending ||
        !IsBackendTouchSlot(slot)) {
        return false;
    }
    if (space == TouchSpace::Display) {
        DisplayToPhysicalScreen(x, y, x, y);
    }
    if (action == TouchAction::Move && MaybeThrottleTouchMove(slot, x, y)) {
        return true;
    }
    if (action == TouchAction::Down) ++g_touch_down_attempts;
    errno = 0; // never report stale errno from unrelated reader/gyro calls
    if (g_config.kind == KernelDriverKind::Paradise) {
        if (!ParadiseTargetBound()) return false;
        // SDK scales portrait pixels to ABS_MT. Do not scale them a second time.
        const bool ok = action == TouchAction::Down
            ? g_paradise->touch_down(slot, x, y)
            : g_paradise->touch_move(slot, x, y);
        if (!ok) {
            const int event_errno = errno;
            SetDriverStatusMessage("paradise touch event failed pid=%d errno=%d",
                                   g_target_pid, event_errno);
            RecordTouchFailure("event", event_errno);
            return false;
        }
        if (action == TouchAction::Down) ++g_touch_down_successes;
        g_last_touch_errno = 0;
        RecordTouchDown(slot, x, y);
        if (action == TouchAction::Move) g_touch_last_ns[slot] = NowNs();
        return true;
    }
    return false;
}

void DisableParadiseGyro() {
    if (g_paradise && g_paradise_target_ready) {
        g_paradise->gyro_update(0.0f, 0.0f, PARADISE_GYRO_MASK_ALL, false);
    }
    g_gyro_ready = false;
}

bool RtNoBufferTargetBound() {
    return g_config.kind == KernelDriverKind::RtHookNoBuffer &&
           g_rt_no_buffer_connected && g_target_pid > 0 &&
           g_rt_no_buffer_target_ready && g_rt_no_buffer_target_pid == g_target_pid;
}

void ResetRtNoBufferTargetSession() {
    // Not gated on g_gyro_ready: a failed update clears it while the module is
    // still injecting the last x/y.
    if (g_rt_no_buffer_connected) {
        (void)rt_no_buffer::client.gyro(0.0f, 0.0f, 0.0f, false);
    }
    g_rt_no_buffer_target_ready = false;
    g_rt_no_buffer_target_pid = 0;
    g_gyro_ready = false;
}

bool EnsureRtNoBufferConnected() {
    static diagnostics::AttemptState state;
    diagnostics::Attempt attempt(state, "driver.connect", "rt_hook_no_buffer", g_target_pid,
                                 !g_rt_no_buffer_connected);
    g_rt_no_buffer_connected = rt_no_buffer::client.connect();
    attempt.Finish(g_rt_no_buffer_connected, errno, "self_read_probe");
    if (!g_rt_no_buffer_connected) {
        SetDriverStatusMessage("rt_hook_no_buffer self-read probe failed errno=%d", errno);
    } else {
        rt_no_buffer::InstallTerminationGuard();
    }
    return g_rt_no_buffer_connected;
}

bool BindRtNoBufferTarget() {
    if (g_target_pid <= 0 || !EnsureRtNoBufferConnected()) {
        g_rt_no_buffer_target_ready = false;
        g_rt_no_buffer_target_pid = 0;
        return false;
    }
    if (RtNoBufferTargetBound()) return true;
    static diagnostics::AttemptState state;
    diagnostics::Attempt attempt(state, "driver.bind", "rt_hook_no_buffer", g_target_pid);
    if (g_rt_no_buffer_target_pid > 0 && g_rt_no_buffer_target_pid != g_target_pid) {
        ResetRtNoBufferTargetSession();
    }
    // This ABI carries the target PID in each memory request; there is no
    // separate bind/get-pid command. Discovery remains in BaseRW's /proc path.
    g_rt_no_buffer_target_pid = g_target_pid;
    g_rt_no_buffer_target_ready = true;
    attempt.Finish(true, 0, "pid_per_request_abi");
    return true;
}

bool EnableRtNoBufferGyro() {
    if (!g_config.enable_gyro || !BindRtNoBufferTarget()) {
        g_gyro_ready = false;
        return false;
    }
    static diagnostics::AttemptState state;
    diagnostics::Attempt attempt(state, "driver.gyro.init", "rt_hook_no_buffer", g_target_pid);
    g_gyro_ready = rt_no_buffer::client.gyro(0.0f, 0.0f, 0.0f, true);
    attempt.Finish(g_gyro_ready, errno);
    SetDriverStatusMessage("rt_hook_no_buffer gyro %s pid=%d errno=%d",
                           g_gyro_ready ? "ready" : "enable failed", g_target_pid, errno);
    return g_gyro_ready;
}

bool SelectedTargetBound() {
    switch (g_config.kind) {
        case KernelDriverKind::Paradise: return ParadiseTargetBound();
        case KernelDriverKind::RtHookNoBuffer: return RtNoBufferTargetBound();
        default: return false;
    }
}

bool BindSelectedTarget() {
    switch (g_config.kind) {
        case KernelDriverKind::Paradise: return BindParadiseTarget();
        case KernelDriverKind::RtHookNoBuffer: return BindRtNoBufferTarget();
        default: return false;
    }
}

void ResetSelectedTargetSession() {
    switch (g_config.kind) {
        case KernelDriverKind::Paradise: ResetParadiseTargetSession(); break;
        case KernelDriverKind::RtHookNoBuffer: ResetRtNoBufferTargetSession(); break;
        default: break;
    }
}

bool EnsureSelectedConnected() {
    switch (g_config.kind) {
        case KernelDriverKind::Paradise: return EnsureParadiseConnected();
        case KernelDriverKind::RtHookNoBuffer: return EnsureRtNoBufferConnected();
        default: return false;
    }
}

bool EnableSelectedGyro() {
    switch (g_config.kind) {
        case KernelDriverKind::Paradise: return EnableParadiseGyro();
        case KernelDriverKind::RtHookNoBuffer: return EnableRtNoBufferGyro();
        default: return false;
    }
}

void DisableSelectedGyro() {
    switch (g_config.kind) {
        case KernelDriverKind::Paradise: DisableParadiseGyro(); break;
        case KernelDriverKind::RtHookNoBuffer: ResetRtNoBufferTargetSession(); break;
        default: break;
    }
}

} // namespace

const char* DriverKindName(KernelDriverKind kind) {
    switch (kind) {
        case KernelDriverKind::Paradise: return "paradise";
        case KernelDriverKind::RtHookNoBuffer: return "rt_hook_no_buffer";
        default: return "none";
    }
}

bool TryParseDriverKindString(const std::string& value, KernelDriverConfig& cfg) {
    if (value == "paradise") {
        cfg.kind = KernelDriverKind::Paradise;
        return true;
    }
    if (value == "rt_hook_no_buffer") {
        cfg.kind = KernelDriverKind::RtHookNoBuffer;
        return true;
    }
    // The Hook/TWT vendor examples are no longer shipped. Keep their config
    // values parseable so an old launcher preference degrades to Paradise
    // instead of failing to start.
    if (value == "hook" || value == "twt") {
        cfg.kind = KernelDriverKind::Paradise;
        return true;
    }
    return false;
}

bool KernelDriverRequiresDedicatedTouch(KernelDriverKind kind) {
    return kind == KernelDriverKind::Paradise;
}

bool KernelDriverUsesSystemTouchByDefault(KernelDriverKind) {
    return false;
}

bool KernelDriverUsesSystemGyroByDefault(KernelDriverKind) {
    return false;
}

bool KernelDriverHasKernelGyro(KernelDriverKind kind) {
    return kind == KernelDriverKind::Paradise ||
           kind == KernelDriverKind::RtHookNoBuffer;
}

bool KernelDriverMustUseSystemGyro(KernelDriverKind) {
    return false;
}

KernelDriverConfig NormalizeKernelDriverConfig(KernelDriverConfig config) {
    if (config.kind != KernelDriverKind::Paradise &&
        config.kind != KernelDriverKind::RtHookNoBuffer) {
        // Hook/TWT backends are not shipped; keep the legacy config values
        // parseable but never select a backend that does not exist.
        config.kind = KernelDriverKind::Paradise;
    }
    config.touch_method = 0;
    config.gyro_method = 0;
    config.touch_slot = std::clamp(config.touch_slot, 0, BackendTouchSlots(config.kind) - 1);
    if (!KernelDriverRequiresDedicatedTouch(config.kind)) config.enable_touch = false;
    config.use_system_touch = false;
    config.use_system_gyro = false;
    return config;
}

void ConfigureKernelDriver(const KernelDriverConfig& config) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    g_config = NormalizeKernelDriverConfig(config);
    g_config_kind.store(g_config.kind, std::memory_order_release);
    diagnostics::SetDriver(DriverKindName(g_config.kind));
    diagnostics::Log("driver.configure",
        "backend=%s touch=%d gyro=%d touch_method=%d gyro_method=%d slot=%d",
        DriverKindName(g_config.kind), g_config.enable_touch, g_config.enable_gyro,
        g_config.touch_method, g_config.gyro_method, g_config.touch_slot);
    SetDriverStatusMessage("configured %s touch=%d gyro=%d",
                           DriverKindName(g_config.kind),
                           g_config.enable_touch ? 1 : 0,
                           g_config.enable_gyro ? 1 : 0);
}

KernelDriverConfig GetKernelDriverConfig() {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    return g_config;
}

KernelDriverKind GetKernelDriverKind() {
    return g_config_kind.load(std::memory_order_acquire);
}

bool KernelDriverTouchInputReadOnly(const KernelDriverConfig& config) {
    (void)config;
    // Synthetic output never creates a second local writer path; the input
    // reader stays read-only.
    return true;
}

KernelDriverBackendStatus GetKernelDriverBackendStatus() {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    KernelDriverBackendStatus out{};
    const bool memory_ready = MemoryBackendReady();
    out.selected = g_config.kind;
    out.active_touch = g_touch_ready && !g_touch_cleanup_pending
        ? g_config.kind : KernelDriverKind::None;
    out.active_gyro = g_gyro_ready ? g_config.kind : KernelDriverKind::None;
    out.active_memory = memory_ready ? g_config.kind : KernelDriverKind::None;
    out.touch_ready = g_touch_ready && !g_touch_cleanup_pending;
    out.gyro_ready = g_gyro_ready;
    out.memory_ready = memory_ready;
    out.gate_passed = g_driver_gate_passed.load();
    out.paradise_target_ready = g_paradise_target_ready;
    out.rt_no_buffer_target_ready = g_rt_no_buffer_target_ready;
    out.touch_enabled = g_config.enable_touch;
    out.gyro_enabled = g_config.enable_gyro;
    out.target_pid = g_target_pid;
    out.paradise_target_pid = g_paradise_target_pid;
    out.rt_no_buffer_target_pid = g_rt_no_buffer_target_pid;
    out.touch_method = g_config.touch_method;
    out.touch_slot = g_config.touch_slot;
    out.gyro_method = g_config.gyro_method;
    // Paradise has no exported fd; readiness is represented separately.
    out.touch_fd = -1;
    out.gyro_fd = g_config.kind == KernelDriverKind::RtHookNoBuffer && g_rt_no_buffer_connected ? 0 : -1;
    out.memory_fd = g_config.kind == KernelDriverKind::RtHookNoBuffer && g_rt_no_buffer_connected ? 0 : -1;
    out.tracked_touch_down = CountTouchDownSlots();
    out.touch_down_attempts = g_touch_down_attempts;
    out.touch_down_successes = g_touch_down_successes;
    out.touch_up_successes = g_touch_up_successes;
    out.last_touch_errno = g_last_touch_errno;
    out.gyro_output_attempts = g_gyro_output_attempts;
    out.gyro_output_successes = g_gyro_output_successes;
    out.gyro_output_failures = g_gyro_output_failures;
    out.last_gyro_x = g_last_gyro_output_x;
    out.last_gyro_y = g_last_gyro_output_y;
    CopyStatusText(out.touch_backend, sizeof(out.touch_backend),
                   g_touch_ready ? DriverKindName(g_config.kind) : "none");
    CopyStatusText(out.gyro_backend, sizeof(out.gyro_backend),
                   g_gyro_ready ? DriverKindName(g_config.kind) : "none");
    CopyStatusText(out.memory_backend, sizeof(out.memory_backend),
                   memory_ready ? DriverKindName(g_config.kind) : "none");
    CopyStatusText(out.last_error, sizeof(out.last_error), g_last_driver_error);
    return out;
}

const char* KernelDriverBackendStatusSummary() {
    const KernelDriverBackendStatus s = GetKernelDriverBackendStatus();
    thread_local char summary[512]{};
    std::snprintf(summary, sizeof(summary),
                  "selected=%s target=%d paradise_target=%d paradise_ready=%d "
                  "rt_no_buffer_target=%d rt_no_buffer_ready=%d "
                  "touch(fd=%d ready=%d enabled=%d down=%d) "
                  "gyro(fd=%d ready=%d enabled=%d attempts=%llu ok=%llu fail=%llu) "
                  "memory(fd=%d ready=%d) gate=%d last=\"%s\"",
                  DriverKindName(s.selected),
                  s.target_pid,
                  s.paradise_target_pid,
                  s.paradise_target_ready ? 1 : 0,
                  s.rt_no_buffer_target_pid,
                  s.rt_no_buffer_target_ready ? 1 : 0,
                  s.touch_fd,
                  s.touch_ready ? 1 : 0,
                  s.touch_enabled ? 1 : 0,
                  s.tracked_touch_down,
                  s.gyro_fd,
                  s.gyro_ready ? 1 : 0,
                  s.gyro_enabled ? 1 : 0,
                  static_cast<unsigned long long>(s.gyro_output_attempts),
                  static_cast<unsigned long long>(s.gyro_output_successes),
                  static_cast<unsigned long long>(s.gyro_output_failures),
                  s.memory_fd,
                  s.memory_ready ? 1 : 0,
                  s.gate_passed ? 1 : 0,
                  s.last_error);
    return summary;
}

bool KernelDriverStartupReady() {
    return KernelDriverRuntimeBootstrapReady();
}

bool KernelDriverRuntimeBootstrapReady() {
    const KernelDriverBackendStatus s = GetKernelDriverBackendStatus();
    // Drawing only needs the memory backend. Optional output initialization
    // stays separately gated by g_touch_ready/g_gyro_ready at dispatch and
    // retried by PumpKernelDriverMainThread; it must not hide the whole menu.
    return s.memory_ready;
}

bool IsKernelDriverGatePassed() {
    return g_driver_gate_passed.load();
}

void SetKernelDriverGatePassed(bool passed) {
    const bool previous = g_driver_gate_passed.exchange(passed);
    if (previous != passed) diagnostics::Log("driver.gate", "passed=%d", passed);
}

void SetKernelDriverTargetPid(int pid) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    const int previous_pid = g_target_pid;
    g_target_pid = pid > 0 ? pid : 0;
    if (previous_pid != g_target_pid) {
        diagnostics::Log("driver.target.change", "backend=%s previous=%d target=%d",
                         DriverKindName(g_config.kind), previous_pid, g_target_pid);
        __android_log_print(ANDROID_LOG_INFO, "TitanDriver",
                            "%s target pid: %d -> %d",
                            DriverKindName(g_config.kind), previous_pid, g_target_pid);
    }
    if (g_target_pid <= 0) {
        ResetSelectedTargetSession();
        SetDriverStatusMessage("%s waiting target pid", DriverKindName(g_config.kind));
        return;
    }
    if (previous_pid > 0 && previous_pid != g_target_pid) {
        ResetSelectedTargetSession();
    }
    const bool bound = BindSelectedTarget();
    if (!bound) return;
    if (g_config.enable_touch && !g_touch_ready &&
        g_screen_size.x > 0.0f && g_screen_size.y > 0.0f) {
        InitKernelDriverTouch(g_screen_size);
    }
    if (g_config.enable_gyro && !g_gyro_ready) {
        EnableSelectedGyro();
    }
}

void RequestKernelDriverTouchEnabled(bool enabled) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    enabled = enabled && KernelDriverRequiresDedicatedTouch(g_config.kind);
    if (g_config.enable_touch == enabled) return;
    g_config.enable_touch = enabled;
    g_last_recovery_ns = 0;
    __android_log_print(ANDROID_LOG_INFO, "TitanTouch", "%s touch requested=%d",
                        DriverKindName(g_config.kind), enabled ? 1 : 0);
}

void NotifyParadiseMemorySessionClosed() {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    if (g_config.kind != KernelDriverKind::Paradise) return;
    InvalidateParadiseTouch("memory fd closed");
    // Do not initialize from the reader/destructor. Main-thread recovery is
    // bounded by the existing retry clock, including repeated session churn.
    __android_log_print(ANDROID_LOG_INFO, "TitanTouch",
                        "paradise memory fd closed: global touch state invalidated");
}

void PumpKernelDriverMainThread() {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    // Keep failed releases tracked, and retry them even without a target PID.
    // A disabled route can never dispatch a new press.
    if ((!g_config.enable_touch || g_target_pid <= 0 || g_touch_cleanup_pending) &&
        (g_touch_ready || AnyTouchDown())) {
        const long long now_ns = NowNs();
        if (now_ns - g_last_recovery_ns >= kRetryIntervalNs) {
            g_last_recovery_ns = now_ns;
            ShutdownKernelDriverTouch();
        }
    }
    if (g_touch_cleanup_pending) return;
    if (g_target_pid <= 0) return;
    const bool target_bound = SelectedTargetBound();
    const bool needs_recovery =
        !target_bound ||
        (g_config.enable_touch && !g_touch_ready) ||
        (g_config.enable_gyro && !g_gyro_ready);
    if (!needs_recovery) return;
    const long long now_ns = NowNs();
    if (now_ns - g_last_recovery_ns < kRetryIntervalNs) return;
    g_last_recovery_ns = now_ns;
    const bool bound = BindSelectedTarget();
    if (!bound) return;
    if (g_config.enable_touch && !g_touch_ready &&
        g_screen_size.x > 0.0f && g_screen_size.y > 0.0f) {
        InitKernelDriverTouch(g_screen_size);
    }
    if (g_config.enable_gyro && !g_gyro_ready) {
        EnableSelectedGyro();
    }
}

bool InitKernelDriverTouch(const My_Vector2& screen_size) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    // Already-ready frames never construct a diagnostic attempt or write a log.
    if (g_config.enable_touch && KernelDriverRequiresDedicatedTouch(g_config.kind) &&
        std::isfinite(screen_size.x) && std::isfinite(screen_size.y) &&
        screen_size.x > 0.0f && screen_size.y > 0.0f &&
        g_touch_ready && screen_size.x == g_screen_size.x &&
        screen_size.y == g_screen_size.y && !g_touch_cleanup_pending) return true;
    static diagnostics::AttemptState state;
    diagnostics::Attempt attempt(state, "driver.touch.init", DriverKindName(g_config.kind), g_target_pid);
    if (!std::isfinite(screen_size.x) || !std::isfinite(screen_size.y) ||
        screen_size.x <= 0.0f || screen_size.y <= 0.0f) {
        SetDriverStatusMessage("touch invalid screen size");
        attempt.Finish(false, EINVAL, "invalid_screen_size");
        return false;
    }
    if (!g_config.enable_touch || !KernelDriverRequiresDedicatedTouch(g_config.kind)) {
        attempt.Finish(false, 0, "skipped_disabled_or_unsupported");
        return false;
    }
    // Never erase an outstanding contact just to re-initialize the backend.
    if (g_touch_ready || AnyTouchDown()) {
        ShutdownKernelDriverTouch();
        if (g_touch_cleanup_pending) {
            attempt.Finish(false, 0, "waiting_contact_cleanup");
            return false;
        }
    }
    g_screen_size = screen_size;
    g_touch_ready = false;
    ResetTouchMoveThrottle();
    const bool bound = SelectedTargetBound();
    if (!bound) {
        SetDriverStatusMessage("%s touch waiting target pid", DriverKindName(g_config.kind));
        attempt.Finish(false, 0, "waiting_target");
        return false;
    }
    const auto screen = TouchTransform::MakeScreenSize(screen_size);
    errno = 0;
    if (g_config.kind == KernelDriverKind::Paradise) {
        g_touch_ready = g_paradise->touch_init(
            static_cast<int>(screen.short_edge), static_cast<int>(screen.long_edge));
    }
    const int init_errno = errno;
    char detail[128];
    std::snprintf(detail, sizeof(detail), "screen=%.0fx%.0f method=%d orientation=%d",
                  screen.short_edge, screen.long_edge, g_config.touch_method, g_touch_orientation);
    attempt.Finish(g_touch_ready, init_errno, detail);
    g_last_touch_errno = g_touch_ready ? 0 : init_errno;
    SetDriverStatusMessage("%s touch %s pid=%d errno=%d",
                           DriverKindName(g_config.kind),
                           g_touch_ready ? "ready" : "init failed",
                           g_target_pid, init_errno);
    __android_log_print(g_touch_ready ? ANDROID_LOG_INFO : ANDROID_LOG_WARN,
                        "TitanTouch", "%s screen=%dx%d requested_method=%d",
                        g_last_driver_error, static_cast<int>(screen.short_edge),
                        static_cast<int>(screen.long_edge), g_config.touch_method);
    return g_touch_ready;
}

void InitKernelDriverServices(const My_Vector2& screen_size) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    static diagnostics::AttemptState state;
    diagnostics::Attempt attempt(state, "driver.services.init", DriverKindName(g_config.kind), g_target_pid);
    g_screen_size = screen_size;
    const bool connected = EnsureSelectedConnected();
    if (!connected) {
        attempt.Finish(false, errno, "connection_failed");
        // Keep the backend's actual connection/probe error.
        return;
    }
    if (g_target_pid > 0) {
        BindSelectedTarget();
    } else {
        SetDriverStatusMessage("%s connected; waiting target pid", DriverKindName(g_config.kind));
    }
    if (g_config.enable_touch) InitKernelDriverTouch(screen_size);
    if (g_config.enable_gyro) {
        EnableSelectedGyro();
    }
    const bool ready = (!g_config.enable_touch || g_touch_ready) &&
                       (!g_config.enable_gyro || g_gyro_ready);
    char detail[192];
    std::snprintf(detail, sizeof(detail),
        "memory=%d bound=%d touch_requested=%d touch_ready=%d gyro_requested=%d gyro_ready=%d %s",
        connected, SelectedTargetBound(), g_config.enable_touch, g_touch_ready,
        g_config.enable_gyro, g_gyro_ready,
        g_target_pid <= 0 ? "connected_waiting_target" : "service_results");
    attempt.Finish(ready, 0, detail);
}

void ShutdownKernelDriverTouch() {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    g_touch_cleanup_pending = true;
    for (int slot = 0; slot < kTrackedTouchSlots; ++slot) {
        if (g_touch_down_slots[slot]) KernelDriverTouchUpSlot(slot);
    }
    if (AnyTouchDown()) return;
    g_touch_ready = false;
    g_touch_cleanup_pending = false;
    ResetTouchMoveThrottle();
}

void ShutdownKernelDriverServices() {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    diagnostics::Log("driver.services.shutdown.begin", "backend=%s", DriverKindName(g_config.kind));
    ShutdownKernelDriverTouch();
    DisableSelectedGyro();
    g_paradise.reset();
    g_rt_no_buffer_connected = false;
    g_rt_no_buffer_target_ready = false;
    g_rt_no_buffer_target_pid = 0;
    rt_no_buffer::client.disconnect();
    g_paradise_target_ready = false;
    g_paradise_target_pid = 0;
    SetDriverStatusMessage("%s services shutdown", DriverKindName(g_config.kind));
    diagnostics::Log("driver.services.shutdown.end");
}

void SetKernelDriverTouchOrientation(int orientation) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    const int next = std::clamp(orientation, 0, 3);
    if (next != g_touch_orientation) {
        g_touch_orientation = next;
        ResetTouchMoveThrottle();
    }
}

bool KernelDriverTouchDownSlot(int slot, float x, float y) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    return TouchDispatch(TouchAction::Down, TouchSpace::Raw, slot,
                         ClampCoord(x, g_screen_size.x),
                         ClampCoord(y, g_screen_size.y));
}

bool KernelDriverTouchMoveSlot(int slot, float x, float y) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    return TouchDispatch(TouchAction::Move, TouchSpace::Raw, slot,
                         ClampCoord(x, g_screen_size.x),
                         ClampCoord(y, g_screen_size.y));
}

bool KernelDriverTouchDownDisplaySlot(int slot, float x, float y) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    const TouchTransform::ScreenSize screen =
        TouchTransform::MakeScreenSize(g_screen_size);
    return TouchDispatch(TouchAction::Down, TouchSpace::Display, slot,
                         ClampCoord(x, screen.long_edge),
                         ClampCoord(y, screen.short_edge));
}

bool KernelDriverTouchMoveDisplaySlot(int slot, float x, float y) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    const TouchTransform::ScreenSize screen =
        TouchTransform::MakeScreenSize(g_screen_size);
    return TouchDispatch(TouchAction::Move, TouchSpace::Display, slot,
                         ClampCoord(x, screen.long_edge),
                         ClampCoord(y, screen.short_edge));
}

bool KernelDriverTouchDownPortraitSlot(int slot, float x, float y) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    return TouchDispatch(TouchAction::Down, TouchSpace::Raw, slot,
                         ClampPortraitX(x), ClampPortraitY(y));
}

bool KernelDriverTouchMovePortraitSlot(int slot, float x, float y) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    return TouchDispatch(TouchAction::Move, TouchSpace::Raw, slot,
                         ClampPortraitX(x), ClampPortraitY(y));
}

bool KernelDriverTouchUpSlot(int slot) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    if (!IsBackendTouchSlot(slot)) return false;
    if (!MemoryBackendReady() || !g_touch_ready) {
        return false;
    }
    bool ok = false;
    errno = 0;
    if (g_config.kind == KernelDriverKind::Paradise && g_paradise) {
        ok = g_paradise->touch_up(slot);
    }
    if (ok) {
        MarkTouchDown(slot, false);
        ++g_touch_up_successes;
        g_last_touch_errno = 0;
    } else {
        const int event_errno = errno;
        SetDriverStatusMessage("%s touch up failed slot=%d errno=%d",
                               DriverKindName(g_config.kind), slot, event_errno);
        RecordTouchFailure("up", event_errno);
    }
    return ok;
}

bool KernelDriverTouchUp() {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    bool ok = false;
    if (AnyTouchDown()) {
        for (int slot = 0; slot < kTrackedTouchSlots; ++slot) {
            if (g_touch_down_slots[slot]) {
                ok = KernelDriverTouchUpSlot(slot) || ok;
            }
        }
        return ok;
    }
    return KernelDriverTouchUpSlot(g_config.touch_slot);
}

bool KernelDriverGyro(float x, float y) {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    if (!g_config.enable_gyro) return false;
    const long long now_ns = NowNs();
    bool target_bound = SelectedTargetBound();
    if (!target_bound || !g_gyro_ready) {
        if (now_ns - g_last_recovery_ns >= kRetryIntervalNs) {
            g_last_recovery_ns = now_ns;
            EnableSelectedGyro();
        }
        target_bound = SelectedTargetBound();
        if (!target_bound || !g_gyro_ready) {
            RecordGyroOutput(false, x, y);
            return false;
        }
    }
    bool ok = false;
    if (g_config.kind == KernelDriverKind::RtHookNoBuffer) {
        ok = rt_no_buffer::client.gyro(x, y, 0.0f, true);
    } else if (g_config.kind == KernelDriverKind::Paradise && g_paradise) {
        ok = g_paradise->gyro_update(x, y);
    }
    if (!ok) {
        g_gyro_ready = false;
        g_last_recovery_ns = now_ns;
        if (now_ns - g_last_failure_log_ns >= kRetryIntervalNs) {
            g_last_failure_log_ns = now_ns;
            __android_log_print(ANDROID_LOG_WARN, "TitanDriver",
                                "%s gyro update failed pid=%d",
                                DriverKindName(g_config.kind), g_target_pid);
            SetDriverStatusMessage("%s gyro update failed pid=%d",
                                   DriverKindName(g_config.kind), g_target_pid);
        }
    } else {
        g_gyro_ready = true;
    }
    RecordGyroOutput(ok, x, y);
    return ok;
}

bool KernelDriverGyroStop() {
    std::lock_guard<std::recursive_mutex> lock(g_driver_state_mutex);
    const bool target_bound = SelectedTargetBound();
    if (!g_config.enable_gyro || !target_bound) {
        return true;
    }
    bool ok = false;
    if (g_config.kind == KernelDriverKind::RtHookNoBuffer) {
        ok = rt_no_buffer::client.gyro(0.0f, 0.0f, 0.0f, false);
    } else if (g_config.kind == KernelDriverKind::Paradise && g_paradise) {
        ok = g_paradise->gyro_update(
            0.0f, 0.0f, PARADISE_GYRO_MASK_ALL, false);
    }
    RecordGyroOutput(ok, 0.0f, 0.0f);
    return ok;
}

} // namespace titan::driver
