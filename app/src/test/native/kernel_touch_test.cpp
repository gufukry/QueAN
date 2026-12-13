#include "paradise_api.h"
#include "kernel_driver.h"
#include "rt_hook_no_buffer.h"
#include "CODV/config/touch_output_policy.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <unistd.h>

using namespace titan::driver;
using namespace titan::codv;

void Start(KernelDriverKind kind, bool enabled = true) {
    fake::init_ok = fake::event_ok = fake::up_ok = fake::destroy_ok = true;
    SetKernelDriverTargetPid(0);
    ShutdownKernelDriverServices();
    fake::Reset();
    KernelDriverConfig config{};
    config.kind = kind; config.enable_touch = enabled; config.enable_gyro = false;
    config.touch_method = 1;
    ConfigureKernelDriver(config);
    InitKernelDriverServices({2560, 1600});
}

void TestBackend(KernelDriverKind kind) {
    Start(kind);
    assert(KernelDriverRequiresDedicatedTouch(kind));
    assert(fake::init_calls == 0); // wait for a bound target
    assert(!KernelDriverTouchDownPortraitSlot(8, 1004, 384));
    SetKernelDriverTargetPid(123);
    assert(fake::init_calls == 1);
    assert(GetKernelDriverBackendStatus().touch_ready);
    if (kind == KernelDriverKind::Paradise) assert(fake::init_x == 1600 && fake::init_y == 2560);
    assert(KernelDriverTouchDownPortraitSlot(8, 1004, 384));
    assert(fake::events.back().slot == 8 && fake::events.back().x == 1004);
    const auto count = fake::events.size();
    assert(InitKernelDriverTouch({2560, 1600})); // idempotent, no dropped press
    assert(fake::events.size() == count && fake::init_calls == 1);
    fake::event_ok = false;
    assert(!KernelDriverTouchMovePortraitSlot(8, 1050, 500));
    fake::event_ok = true;
    assert(KernelDriverTouchMovePortraitSlot(8, 1050, 500)); // failed move is not throttled
    assert(fake::events.back().action == 2);
    const auto moves = fake::events.size();
    assert(KernelDriverTouchMovePortraitSlot(8, 1050, 500)); // identical successful move is throttled
    assert(fake::events.size() == moves);
    fake::up_ok = false;
    assert(!KernelDriverTouchUpSlot(8));
    assert(GetKernelDriverBackendStatus().tracked_touch_down == 1);
    fake::up_ok = true;
    assert(KernelDriverTouchUpSlot(8));
    assert(GetKernelDriverBackendStatus().tracked_touch_down == 0);
    const auto before_invalid = fake::events.size();
    const int invalid = 10;
    assert(!KernelDriverTouchDownPortraitSlot(invalid, 1, 1));
    assert(!KernelDriverTouchUpSlot(invalid));
    assert(!KernelDriverTouchUpSlot(-1));
    assert(fake::events.size() == before_invalid);
    SetKernelDriverTouchOrientation(1);
    assert(KernelDriverTouchDownDisplaySlot(8, 500, 200));
    assert(fake::events.back().x == 1400 && fake::events.back().y == 500);
    RequestKernelDriverTouchEnabled(false);
    assert(!KernelDriverTouchDownPortraitSlot(7, 10, 10));
    PumpKernelDriverMainThread();
    assert(GetKernelDriverBackendStatus().tracked_touch_down == 0);
    assert(!GetKernelDriverBackendStatus().touch_ready);
    RequestKernelDriverTouchEnabled(true);
    PumpKernelDriverMainThread();
    assert(GetKernelDriverBackendStatus().touch_ready);
    assert(KernelDriverTouchDownPortraitSlot(8, 100, 200));
    SetKernelDriverTargetPid(456); // release old session before accepting new presses
    assert(GetKernelDriverBackendStatus().tracked_touch_down == 0);
    assert(fake::events.back().action == 3);
    assert(GetKernelDriverBackendStatus().touch_ready);
    std::printf("PASS %s: init, move, coordinates, bounds, up retry, toggle, rebind\n", DriverKindName(kind));
}

void TestInitFailure(KernelDriverKind kind) {
    Start(kind, false);
    SetKernelDriverTargetPid(123);
    assert(fake::init_calls == 0);
    fake::init_ok = false;
    RequestKernelDriverTouchEnabled(true);
    PumpKernelDriverMainThread();
    assert(fake::init_calls == 1);
    assert(!GetKernelDriverBackendStatus().touch_ready);
    assert(KernelDriverRuntimeBootstrapReady()); // ESP never waits for optional touch
    assert(!KernelDriverTouchDownPortraitSlot(8, 100, 200));
    PumpKernelDriverMainThread();
    assert(fake::init_calls == 1); // bounded retry
    fake::init_ok = true;
    usleep(1050000);
    PumpKernelDriverMainThread();
    assert(GetKernelDriverBackendStatus().touch_ready && fake::init_calls == 2);
    assert(!InitKernelDriverTouch({0, 1600}));
    assert(!InitKernelDriverTouch({std::numeric_limits<float>::quiet_NaN(), 1600}));
    std::printf("PASS %s: disabled start, failure gate, bounded recovery, screen validation\n", DriverKindName(kind));
}

void TestReleaseRetry(KernelDriverKind kind) {
    Start(kind);
    SetKernelDriverTargetPid(123);
    assert(KernelDriverTouchDownPortraitSlot(8, 100, 200));
    fake::up_ok = fake::destroy_ok = false;
    SetKernelDriverTargetPid(0);
    assert(GetKernelDriverBackendStatus().tracked_touch_down == 1);
    assert(!GetKernelDriverBackendStatus().touch_ready);
    assert(!KernelDriverTouchDownPortraitSlot(8, 200, 300));
    SetKernelDriverTargetPid(456);
    assert(!GetKernelDriverBackendStatus().touch_ready);
    fake::up_ok = fake::destroy_ok = true;
    usleep(1050000);
    PumpKernelDriverMainThread();
    assert(GetKernelDriverBackendStatus().tracked_touch_down == 0);
    usleep(1050000);
    PumpKernelDriverMainThread();
    assert(GetKernelDriverBackendStatus().touch_ready);
    std::printf("PASS %s: failed release survives rebind and recovers\n", DriverKindName(kind));
}

void TestParadiseSessionLoss() {
    Start(KernelDriverKind::Paradise);
    SetKernelDriverTargetPid(123);
    const auto before = GetKernelDriverBackendStatus();
    fake::event_ok = false;
    fake::event_errno = ENODEV;
    assert(!KernelDriverTouchDownPortraitSlot(8, 100, 200));
    auto failed = GetKernelDriverBackendStatus();
    assert(!failed.touch_ready && failed.last_touch_errno == ENODEV);
    assert(failed.touch_down_attempts == before.touch_down_attempts + 1);
    assert(failed.touch_down_successes == before.touch_down_successes);
    const auto event_count = fake::events.size();
    assert(!KernelDriverTouchDownPortraitSlot(8, 100, 200));
    assert(fake::events.size() == event_count);
    fake::event_ok = true;
    usleep(1050000);
    PumpKernelDriverMainThread();
    assert(GetKernelDriverBackendStatus().touch_ready);
    assert(KernelDriverTouchDownPortraitSlot(8, 100, 200));
    NotifyParadiseMemorySessionClosed();
    assert(!GetKernelDriverBackendStatus().touch_ready);
    assert(GetKernelDriverBackendStatus().tracked_touch_down == 0);
    const auto init_count = fake::init_calls;
    PumpKernelDriverMainThread();
    assert(fake::init_calls == init_count); // notification never bypasses throttle
    usleep(1050000);
    PumpKernelDriverMainThread();
    assert(GetKernelDriverBackendStatus().touch_ready);
    assert(KernelDriverTouchDownPortraitSlot(8, 100, 200));
    assert(KernelDriverTouchUpSlot(8));
    const auto recovered = GetKernelDriverBackendStatus();
    assert(recovered.touch_down_successes == before.touch_down_successes + 2);
    assert(recovered.touch_up_successes == before.touch_up_successes + 1);
    assert(recovered.last_touch_errno == 0);

    // The same global cleanup can race with UP or shutdown.
    assert(KernelDriverTouchDownPortraitSlot(8, 100, 200));
    fake::up_ok = false;
    ShutdownKernelDriverTouch();
    assert(!GetKernelDriverBackendStatus().touch_ready);
    assert(GetKernelDriverBackendStatus().tracked_touch_down == 0);
    fake::up_ok = true;
    usleep(1050000);
    PumpKernelDriverMainThread();
    assert(GetKernelDriverBackendStatus().touch_ready);
    std::puts("PASS paradise: ENODEV, fd-close invalidation, bounded recovery, counters, shutdown");
}

void TestRtNoBufferIsolation() {
    Start(KernelDriverKind::RtHookNoBuffer);
    const auto cfg = GetKernelDriverConfig();
    assert(cfg.kind == KernelDriverKind::RtHookNoBuffer && !cfg.enable_touch);
    assert(!KernelDriverRequiresDedicatedTouch(cfg.kind));
    assert(KernelDriverHasKernelGyro(cfg.kind));
    assert(!KernelDriverUsesSystemTouchByDefault(cfg.kind));
    KernelDriverConfig parsed{};
    assert(TryParseDriverKindString("rt_hook_no_buffer", parsed));
    assert(parsed.kind == cfg.kind);
    assert(std::string(DriverKindName(cfg.kind)) == "rt_hook_no_buffer");
    SetKernelDriverTargetPid(123);
    auto status = GetKernelDriverBackendStatus();
    assert(status.memory_ready && status.rt_no_buffer_target_ready);
    assert(!status.paradise_target_ready);
    assert(status.memory_fd == 0 && status.touch_fd == -1 && !status.touch_ready);
    assert(fake::init_calls == 0);
    RequestKernelDriverTouchEnabled(true);
    assert(!GetKernelDriverConfig().enable_touch);
    assert(!InitKernelDriverTouch({2560, 1600}));
    assert(!KernelDriverTouchDownSlot(1, 100, 200));
    assert(fake::events.empty());
    auto gyro_cfg = cfg; gyro_cfg.enable_gyro = true;
    ConfigureKernelDriver(gyro_cfg);
    InitKernelDriverServices({2560, 1600});
    assert(GetKernelDriverBackendStatus().gyro_ready);
    assert(KernelDriverGyro(1.0f, 2.0f));
    assert(KernelDriverGyroStop());
    SetKernelDriverTargetPid(456);
    assert(GetKernelDriverBackendStatus().rt_no_buffer_target_pid == 456);
    assert(fake::rt_guard_calls > 0);  // signal guard is installed once the backend answered
    // The module keeps injecting the last x/y, so a failed update (gyro_ready
    // cleared) must not stop the session reset from sending the disable.
    fake::rt_gyro_ok = false;
    assert(!KernelDriverGyro(3.0f, 4.0f));
    assert(!GetKernelDriverBackendStatus().gyro_ready);
    fake::rt_gyro_ok = true;
    const int gyro_before_reset = fake::rt_gyro_calls;
    SetKernelDriverTargetPid(0);
    assert(fake::rt_gyro_calls == gyro_before_reset + 1 && !fake::rt_last_gyro_enable);
    SetKernelDriverTargetPid(456);
    ShutdownKernelDriverServices();
    assert(!GetKernelDriverBackendStatus().memory_ready);
    const int guards_before_failed_probe = fake::rt_guard_calls;
    fake::rt_connect_ok = false;
    InitKernelDriverServices({2560, 1600});
    assert(fake::rt_guard_calls == guards_before_failed_probe);  // no guard without a working backend
    assert(!KernelDriverStartupReady());
    assert(!GetKernelDriverBackendStatus().gyro_ready);
    fake::rt_connect_ok = true;
    SetKernelDriverTargetPid(0);
    ShutdownKernelDriverServices();
    std::puts("PASS RT no-buffer: separate selection/state, no touch, gyro, rebind, shutdown, failed probe gate");
}

void StartGyro(KernelDriverKind kind, bool available = true) {
    fake::gyro_ok = fake::rt_gyro_ok = fake::rt_connect_ok = true;
    Start(kind, false);
    auto config = GetKernelDriverConfig();
    config.enable_gyro = true;
    ConfigureKernelDriver(config);
    InitKernelDriverServices({2560, 1600});
    fake::gyro_ok = available;
    SetKernelDriverTargetPid(123);
}

size_t GyroCalls() {
    return fake::gyro_events.size() + fake::gyro_init_calls;
}

void TestGyroRecovery(KernelDriverKind kind) {
    StartGyro(kind);
    assert(GetKernelDriverBackendStatus().gyro_ready);
    assert(!GetKernelDriverBackendStatus().touch_ready);
    assert(KernelDriverGyro(1.25f, -2.5f));
    assert(fake::gyro_events.back().enabled);
    assert(fake::gyro_events.back().x == 1.25f && fake::gyro_events.back().y == -2.5f);
    assert(KernelDriverGyroStop());
    assert(!fake::gyro_events.back().enabled);
    assert(KernelDriverGyro(3.0f, 4.0f)); // updates explicitly re-enable after stop
    assert(fake::gyro_events.back().enabled);
    const auto before = GetKernelDriverBackendStatus();
    fake::gyro_ok = false;
    assert(!KernelDriverGyro(5.0f, 6.0f));
    assert(!GetKernelDriverBackendStatus().gyro_ready);
    const auto failed_calls = GyroCalls();
    for (int i = 0; i < 8; ++i) {
        assert(!KernelDriverGyro(5.0f, 6.0f));
        PumpKernelDriverMainThread();
    }
    assert(GyroCalls() == failed_calls); // hot loops do not bypass retry throttle
    usleep(1050000);
    PumpKernelDriverMainThread(); // a failed enable must also be throttled
    assert(!GetKernelDriverBackendStatus().gyro_ready);
    const auto failed_enable_calls = GyroCalls();
    assert(failed_enable_calls > failed_calls);
    PumpKernelDriverMainThread();
    assert(!KernelDriverGyro(5.0f, 6.0f));
    assert(GyroCalls() == failed_enable_calls);
    fake::gyro_ok = true;
    usleep(1050000);
    assert(KernelDriverGyro(7.0f, 8.0f)); // output route can recover without pump
    const auto recovered = GetKernelDriverBackendStatus();
    assert(recovered.gyro_ready);
    assert(recovered.gyro_output_successes == before.gyro_output_successes + 1);
    assert(recovered.gyro_output_failures > before.gyro_output_failures);
    assert(fake::gyro_events.back().x == 7.0f && fake::gyro_events.back().y == 8.0f);
    fake::gyro_ok = false;
    assert(!KernelDriverGyroStop());
    fake::gyro_ok = true;
    assert(KernelDriverGyroStop()); // failed stop is retried, not cached as success
    assert(!fake::gyro_events.back().enabled);
    SetKernelDriverTargetPid(0);
    assert(!GetKernelDriverBackendStatus().gyro_ready);
    const auto unbound_calls = GyroCalls();
    assert(!KernelDriverGyro(1.0f, 2.0f));
    assert(GyroCalls() == unbound_calls);
    SetKernelDriverTargetPid(456);
    assert(GetKernelDriverBackendStatus().gyro_ready);
    assert(KernelDriverGyro(9.0f, 10.0f));
    ShutdownKernelDriverServices();
    assert(!GetKernelDriverBackendStatus().gyro_ready);
    assert(!fake::gyro_events.back().enabled);
    std::printf("PASS %s gyro: stop/resume, failure gate, throttled retries, output recovery, rebind, shutdown\n", DriverKindName(kind));
}

void TestGyroInitRecovery(KernelDriverKind kind) {
    StartGyro(kind, false);
    assert(!GetKernelDriverBackendStatus().gyro_ready);
    assert(KernelDriverRuntimeBootstrapReady()); // optional gyro never hides ESP/menu
    usleep(1050000);
    PumpKernelDriverMainThread();
    assert(!GetKernelDriverBackendStatus().gyro_ready);
    const auto calls = GyroCalls();
    PumpKernelDriverMainThread();
    assert(!KernelDriverGyro(1.0f, 2.0f));
    assert(GyroCalls() == calls);
    fake::gyro_ok = true;
    usleep(1050000);
    PumpKernelDriverMainThread();
    assert(GetKernelDriverBackendStatus().gyro_ready);
    assert(KernelDriverGyro(1.0f, 2.0f));
    SetKernelDriverTargetPid(0);
    ShutdownKernelDriverServices();
    std::printf("PASS %s gyro: init failure, bounded main-thread recovery, first output\n", DriverKindName(kind));
}

int main() {
    TestRtNoBufferIsolation();
    CheatConfig cfg{};
    cfg.input.aim = cfg.input.recoil = EInputChannelMode::Gyro;
    SelectTriggerTouchOutput(cfg, false);
    assert(!InputChannelsNeedTouch(cfg.input) && cfg.trigger.click_mode == 2);
    SelectTriggerTouchOutput(cfg, true);
    assert(InputChannelsNeedTouch(cfg.input) && cfg.trigger.click_mode == 0);
    assert(cfg.input.aim == EInputChannelMode::Gyro && cfg.input.recoil == EInputChannelMode::Gyro);
    SelectTriggerTouchOutput(cfg, false);
    cfg.input.recoil = EInputChannelMode::DriverTouch;
    assert(InputChannelsNeedTouch(cfg.input)); // trigger off must not disable recoil touch
    TestBackend(KernelDriverKind::Paradise);
    TestInitFailure(KernelDriverKind::Paradise);
    TestReleaseRetry(KernelDriverKind::Paradise);
    TestParadiseSessionLoss();
    for (const auto kind : {KernelDriverKind::Paradise, KernelDriverKind::RtHookNoBuffer}) {
        TestGyroRecovery(kind);
        TestGyroInitRecovery(kind);
    }
    SetKernelDriverTargetPid(0);
    ShutdownKernelDriverServices();
    std::puts("ALL PASS (mock backends; no real driver/input calls)");
}
