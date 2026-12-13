#pragma once

#include "VectorStruct.h"

#include <cstdint>
#include <string>

namespace titan::driver {

enum class KernelDriverKind {
    None,
    Paradise,
    RtHookNoBuffer,
};

struct KernelDriverConfig {
    KernelDriverKind kind = KernelDriverKind::Paradise;
    int touch_method = 0;
    int touch_slot = 7;
    int gyro_method = 0;
    bool enable_touch = true;
    bool enable_gyro = true;
    bool use_system_touch = false;
    bool use_system_gyro = false;
};

struct KernelDriverBackendStatus {
    KernelDriverKind selected = KernelDriverKind::Paradise;
    KernelDriverKind active_touch = KernelDriverKind::None;
    KernelDriverKind active_gyro = KernelDriverKind::None;
    KernelDriverKind active_memory = KernelDriverKind::None;
    bool touch_ready = false;
    bool gyro_ready = false;
    bool memory_ready = false;
    bool gate_passed = false;
    bool system_touch_active = false;
    bool system_gyro_active = false;
    bool paradise_target_ready = false;
    bool rt_no_buffer_target_ready = false;
    bool touch_enabled = false;
    bool gyro_enabled = false;
    int target_pid = 0;
    int paradise_target_pid = 0;
    int rt_no_buffer_target_pid = 0;
    int touch_method = 0;
    int touch_slot = 0;
    int gyro_method = 0;
    int touch_fd = -1;
    int gyro_fd = -1;
    int memory_fd = -1;
    int tracked_touch_down = 0;
    uint64_t touch_down_attempts = 0;
    uint64_t touch_down_successes = 0;
    uint64_t touch_up_successes = 0;
    int last_touch_errno = 0;
    uint64_t gyro_output_attempts = 0;
    uint64_t gyro_output_successes = 0;
    uint64_t gyro_output_failures = 0;
    float last_gyro_x = 0.0f;
    float last_gyro_y = 0.0f;
    char touch_backend[32] = {};
    char gyro_backend[32] = {};
    char memory_backend[32] = {};
    char last_error[160] = {};
};

const char* DriverKindName(KernelDriverKind kind);
bool TryParseDriverKindString(const std::string& value, KernelDriverConfig& cfg);
bool KernelDriverRequiresDedicatedTouch(KernelDriverKind kind);
bool KernelDriverUsesSystemTouchByDefault(KernelDriverKind kind);
bool KernelDriverUsesSystemGyroByDefault(KernelDriverKind kind);
bool KernelDriverHasKernelGyro(KernelDriverKind kind);
bool KernelDriverMustUseSystemGyro(KernelDriverKind kind);
KernelDriverConfig NormalizeKernelDriverConfig(KernelDriverConfig config);
void ConfigureKernelDriver(const KernelDriverConfig& config);
KernelDriverConfig GetKernelDriverConfig();
// 无锁读取当前驱动种类。与 GetKernelDriverConfig().kind 同值:镜像在 ConfigureKernelDriver
// 的同一临界区内写入。BaseRW 每一次 readv/writev 都要取 kind,不能为此抢
// g_driver_state_mutex(recursive,与触摸/陀螺 ioctl 路径共用)再整份拷贝配置。
KernelDriverKind GetKernelDriverKind();
bool KernelDriverTouchInputReadOnly(const KernelDriverConfig& config);
KernelDriverBackendStatus GetKernelDriverBackendStatus();
const char* KernelDriverBackendStatusSummary();
bool KernelDriverStartupReady();
bool KernelDriverRuntimeBootstrapReady();
bool IsKernelDriverGatePassed();
void SetKernelDriverGatePassed(bool passed);
void SetKernelDriverTargetPid(int pid);
// Updates intent only. Initialization/release is serviced by the main-thread pump.
void RequestKernelDriverTouchEnabled(bool enabled);
// Paradise 641's release callback destroys GLOBAL touch state even when the
// released fd belongs to a separate read-only memory session.
void NotifyParadiseMemorySessionClosed();
void PumpKernelDriverMainThread();
void InitKernelDriverServices(const My_Vector2& screen_size);
void ShutdownKernelDriverServices();
bool InitKernelDriverTouch(const My_Vector2& screen_size);
void ShutdownKernelDriverTouch();
void SetKernelDriverTouchOrientation(int orientation);
bool KernelDriverTouchDownSlot(int slot, float x, float y);
bool KernelDriverTouchMoveSlot(int slot, float x, float y);
bool KernelDriverTouchDownDisplaySlot(int slot, float x, float y);
bool KernelDriverTouchMoveDisplaySlot(int slot, float x, float y);
bool KernelDriverTouchDownPortraitSlot(int slot, float x, float y);
bool KernelDriverTouchMovePortraitSlot(int slot, float x, float y);
bool KernelDriverTouchUpSlot(int slot);
bool KernelDriverTouchUp();
bool KernelDriverGyro(float x, float y);
bool KernelDriverGyroStop();

} // namespace titan::driver
