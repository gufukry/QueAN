#pragma once

#include "../state/cheat_state.h"

#include <cstdint>

namespace titan::codv {

CheatConfig GetOverlayConfigSnapshot();
// 零拷贝只读版：返回 thread_local 缓存的引用，下一次同线程调用（且版本变了）才失效。
// 只用于"取了立刻读完"的场景；要保存副本或修改请用按值版。
const CheatConfig& GetOverlayConfigSnapshotRef();
uint64_t GetOverlayConfigVersion();
uint64_t GetOverlayConfigSavedVersion();
bool HasUnsavedOverlayConfigChange();
void EnsureOverlayConfigSeededFromDisk();
bool SetOverlayConfigSnapshot(const CheatConfig& config);
bool SetOverlayConfigSnapshotFromDisk(const CheatConfig& config);
// 把当前快照排进后台 writer 线程落盘（不阻塞调用方，返回值只表示"已排程"）。
// 真实成败看 GetOverlayConfigSavedVersion() 是否追平 GetOverlayConfigVersion()，
// 以及 ControlRuntimeStatus.last_save_ok。
bool SaveOverlayConfigSnapshot();
// 阻塞直到 writer 把已排程的落盘做完。只用于退出 / 用户点"保存"这类必须同步的路径。
void WaitForOverlayConfigSaveFlush();
// 等 writer 写完并退出线程。进程收尾时调用一次。
void ShutdownOverlayConfigWriter();

// 我们自己刚刚写完磁盘后记下的 mtime（毫秒）。codv_runtime.cpp 的 ReloadConfigIfNeeded
// 用它做"自己保存自己读"的去重——避免每次自动保存触发渲染线程上的 JSON 全量解析。
// 没有自我保存过时返回 0。
uint64_t GetOverlayConfigSelfSavedMtimeMs();

// 悬浮窗改配置的统一入口：SetOverlayConfigSnapshot + ApplyVisualConfigToEsp + 自动保存节流。
bool CommitOverlayConfigSnapshot(const CheatConfig& config, bool auto_save);
void ClearOverlayConfigAutoSave();
bool FlushOverlayConfigAutoSave(bool force, bool input_active);

} // namespace titan::codv
