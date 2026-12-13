#include "overlay_config_state.h"

#include "../config/runtime_config.h"
#include "../config/runtime_config_store.h"
#include "../game/game_state.h"
#include "../radar/radar_settings.h"
#include "codv_runtime.h"
#include "control_runtime_status.h"

#include <sys/stat.h>

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace titan::codv {
namespace {

std::mutex g_config_mutex;
std::mutex g_config_save_mutex;
CheatConfig g_overlay_config{};
// 进程刚起时内存配置是默认值；首次读取或保存前必须先从磁盘 seed，
// 避免默认值把 APK 合并后的启动字段、用户上次保存的悬浮窗配置覆盖掉。
std::atomic<bool> g_overlay_config_seeded{false};
// Set 时递增，Get 端用 thread_local 缓存做 fast path，减少菜单每帧多次读配置的锁竞争。
std::atomic<uint64_t> g_overlay_config_version{1};
std::atomic<uint64_t> g_overlay_config_saved_version{1};
// SaveOverlayConfigSnapshot 写成功后捕获新 mtime 存这里。
// codv_runtime.cpp 的 ReloadConfigIfNeeded 用它判定"这是自己刚写的，不要再重读 JSON"。
// 写盘后的下一次 stat() 看到的 mtime 等于这个值 → 跳过磁盘 reload，避免渲染线程被 JSON 解析阻塞。
std::atomic<uint64_t> g_overlay_config_self_saved_mtime_ms{0};

uint64_t StatFileMtimeMs(const char* path) {
    struct stat st {};
    if (!path || path[0] == '\0' || ::stat(path, &st) != 0) {
        return 0;
    }
    return static_cast<uint64_t>(st.st_mtime) * 1000ull +
           static_cast<uint64_t>(st.st_mtim.tv_nsec) / 1000000ull;
}

bool SetOverlayConfigSnapshotImpl(const CheatConfig& config, bool mark_saved) {
    std::lock_guard<std::mutex> lock(g_config_mutex);
    const bool changed = !CheatConfigEquals(g_overlay_config, config);
    uint64_t version = g_overlay_config_version.load(std::memory_order_relaxed);
    if (changed) {
        g_overlay_config = config;
        version = g_overlay_config_version.fetch_add(1, std::memory_order_release) + 1;
    }
    if (mark_saved) {
        g_overlay_config_saved_version.store(version, std::memory_order_release);
    }
    g_overlay_config_seeded.store(true, std::memory_order_release);
    return changed;
}

} // namespace

const CheatConfig& GetOverlayConfigSnapshotRef() {
    EnsureOverlayConfigSeededFromDisk();
    thread_local uint64_t cached_version = 0;
    thread_local CheatConfig cached;
    const uint64_t cur_ver = g_overlay_config_version.load(std::memory_order_acquire);
    if (cur_ver != cached_version) {
        std::lock_guard<std::mutex> lock(g_config_mutex);
        cached = g_overlay_config;
        cached_version = cur_ver;
    }
    return cached;
}

CheatConfig GetOverlayConfigSnapshot() {
    // 按值版留给"要改副本再提交"的路径。只读的热点走 Ref 版:
    // 版本号缓存以前只省掉了锁,没省掉 sizeof(CheatConfig)=2372 字节的拷贝,
    // 而 IsDynamicIslandEnabled 这种只为读一个 bool 也拷满 2372 字节,
    // 每帧 5~7 次 ≈ 14KB memcpy + L1 冲刷。
    return GetOverlayConfigSnapshotRef();
}

uint64_t GetOverlayConfigVersion() {
    return g_overlay_config_version.load(std::memory_order_acquire);
}

uint64_t GetOverlayConfigSavedVersion() {
    return g_overlay_config_saved_version.load(std::memory_order_acquire);
}

bool HasUnsavedOverlayConfigChange() {
    return GetOverlayConfigVersion() != GetOverlayConfigSavedVersion();
}

bool SetOverlayConfigSnapshot(const CheatConfig& config) {
    return SetOverlayConfigSnapshotImpl(config, false);
}

bool SetOverlayConfigSnapshotFromDisk(const CheatConfig& config) {
    const bool changed = SetOverlayConfigSnapshotImpl(config, true);
    titan::radar::RuntimeSettingsStore::Instance().ApplyConfig(config.radar);
    return changed;
}

void EnsureOverlayConfigSeededFromDisk() {
    if (g_overlay_config_seeded.load(std::memory_order_acquire)) {
        return;
    }
    {
        std::lock_guard<std::mutex> lock(g_config_mutex);
        if (g_overlay_config_seeded.load(std::memory_order_relaxed)) {
            return;
        }
    }

    TitanRuntimeConfig disk = LoadRuntimeConfig();
    uint64_t seeded_version = 0;
    CheatConfig seeded{};
    {
        std::lock_guard<std::mutex> lock(g_config_mutex);
        if (g_overlay_config_seeded.load(std::memory_order_relaxed)) {
            return;
        }
        if (!disk.raw_json.empty()) {
            CheatConfig merged = g_overlay_config;
            ApplyRuntimeConfig(disk, merged);
            g_overlay_config = merged;
            seeded_version = g_overlay_config_version.fetch_add(1, std::memory_order_release) + 1;
        } else {
            seeded_version = g_overlay_config_version.load(std::memory_order_relaxed);
        }
        g_overlay_config_saved_version.store(seeded_version, std::memory_order_release);
        g_overlay_config_seeded.store(true, std::memory_order_release);
        seeded = g_overlay_config;
    }
    titan::radar::RuntimeSettingsStore::Instance().ApplyConfig(seeded.radar);
}

namespace {

// 落盘 writer 线程。WriteRuntimeConfigSnapshot 一次要做:跨进程 mkdir 抢锁
// (最坏 60 x 50ms = 3 秒 usleep) + 2 次 fsync + 回读整份 JSON 21 次全文扫描
// + 275 次 fprintf + 硬链轮换 + rename。以前这一整套是在渲染线程上同步跑的,
// 自动保存 debounce 到期的那一帧就直接冻住 —— 这正是用户报的"偶尔卡 1-2 秒"。
// 现在渲染线程只做"放快照 + notify",真正的 IO 全在这条线程上。
// 单槽 latest-wins:连续保存只落最后一份,和原来的 debounce 语义一致。
std::mutex g_writer_mutex;
std::condition_variable g_writer_cv;
std::thread g_writer_thread;
CheatConfig g_writer_pending_config{};
uint64_t g_writer_pending_version = 0;
uint64_t g_writer_active_version = 0;
bool g_writer_has_pending = false;
bool g_writer_running = false;
bool g_writer_quit = false;
// writer 正在写或还有待写内容时为 true,退出路径靠它决定要不要等。
bool g_writer_busy = false;
std::condition_variable g_writer_idle_cv;

// 真正执行一次落盘。只在 writer 线程或显式同步路径(退出)上调用。
bool WriteSnapshotBlocking(const CheatConfig& snapshot, uint64_t snapshot_version) {
    std::lock_guard<std::mutex> save_lock(g_config_save_mutex);
    const bool ok = WriteRuntimeConfigSnapshot(snapshot);
    if (ok) {
        g_overlay_config_saved_version.store(snapshot_version, std::memory_order_release);
        const uint64_t new_mtime = StatFileMtimeMs(DefaultRuntimeConfigPath());
        if (new_mtime != 0) {
            g_overlay_config_self_saved_mtime_ms.store(new_mtime, std::memory_order_release);
        }
    }
    UpdateControlRuntimeSaveStatus(ok, GameState::NowMs());
    return ok;
}

void ConfigWriterMain() {
    for (;;) {
        CheatConfig snapshot{};
        uint64_t version = 0;
        {
            std::unique_lock<std::mutex> lock(g_writer_mutex);
            g_writer_cv.wait(lock, [] { return g_writer_has_pending || g_writer_quit; });
            if (!g_writer_has_pending) {
                g_writer_busy = false;
                g_writer_idle_cv.notify_all();
                return;
            }
            snapshot = g_writer_pending_config;
            version = g_writer_pending_version;
            g_writer_active_version = version;
            g_writer_has_pending = false;
        }
        WriteSnapshotBlocking(snapshot, version);
        {
            std::lock_guard<std::mutex> lock(g_writer_mutex);
            g_writer_active_version = 0;
            if (!g_writer_has_pending) {
                g_writer_busy = false;
                g_writer_idle_cv.notify_all();
            }
        }
    }
}

void EnsureConfigWriterStarted() {
    if (g_writer_running) {
        return;
    }
    g_writer_running = true;
    g_writer_thread = std::thread(ConfigWriterMain);
}

enum class SaveProgress { Saved, InFlight, Failed };

SaveProgress GetSaveProgress(uint64_t version) {
    std::lock_guard<std::mutex> lock(g_writer_mutex);
    // Read completion under the same lock as pending/active: no false idle gap.
    if (GetOverlayConfigSavedVersion() >= version) return SaveProgress::Saved;
    if ((g_writer_has_pending && g_writer_pending_version >= version) ||
        g_writer_active_version >= version) return SaveProgress::InFlight;
    return SaveProgress::Failed;
}

uint64_t QueueOverlayConfigSnapshot() {
    EnsureOverlayConfigSeededFromDisk();
    CheatConfig snapshot{};
    uint64_t snapshot_version = 0;
    {
        std::lock_guard<std::mutex> lock(g_config_mutex);
        snapshot = g_overlay_config;
        snapshot_version = g_overlay_config_version.load(std::memory_order_relaxed);
    }
    std::lock_guard<std::mutex> lock(g_writer_mutex);
    EnsureConfigWriterStarted();
    g_writer_pending_config = snapshot;
    g_writer_pending_version = snapshot_version;
    g_writer_has_pending = true;
    g_writer_busy = true;
    g_writer_cv.notify_one();
    // Return the captured version, not a later concurrently edited version.
    return snapshot_version;
}

} // namespace

bool SaveOverlayConfigSnapshot() {
    QueueOverlayConfigSnapshot();
    // Explicit saves remain unconditional; true only means queued.
    return true;
}

void WaitForOverlayConfigSaveFlush() {
    std::unique_lock<std::mutex> lock(g_writer_mutex);
    if (!g_writer_running) {
        return;
    }
    g_writer_idle_cv.wait(lock, [] { return !g_writer_busy; });
}

void ShutdownOverlayConfigWriter() {
    // The last auto-save may still be in its quiet window, not yet in the queue.
    FlushOverlayConfigAutoSave(true, false);
    std::thread writer;
    {
        std::unique_lock<std::mutex> lock(g_writer_mutex);
        if (!g_writer_running) {
            return;
        }
        g_writer_idle_cv.wait(lock, [] { return !g_writer_busy; });
        g_writer_quit = true;
        g_writer_cv.notify_one();
        writer = std::move(g_writer_thread);
        g_writer_running = false;
    }
    if (writer.joinable()) {
        writer.join();
    }
}

uint64_t GetOverlayConfigSelfSavedMtimeMs() {
    return g_overlay_config_self_saved_mtime_ms.load(std::memory_order_acquire);
}

namespace {

// 自动保存节流：改配置后先记 first/last_change 时间戳，
// FlushOverlayConfigAutoSave 每帧检查是否满足 quiet/max delay 再落盘。
bool g_save_pending = false;
uint64_t g_save_first_ms = 0;
uint64_t g_save_last_change_ms = 0;
constexpr uint64_t kSaveQuietMs = 650;
constexpr uint64_t kSaveMaxDelayMs = 4000;
// 保存失败退避：磁盘满 / 权限丢 / 跨进程写锁被 APK 侧持住时，落盘会失败。
// 现在落盘在 writer 线程上，渲染线程不会被阻塞，但仍然需要退避——否则每帧
// 都往 writer 塞一份新快照，把一个失败的写重复几百次。
// 失败后按指数退避（1s→2s→…→30s 上限），成功 / 新一轮排程即清零。
constexpr uint64_t kSaveRetryBackoffMinMs = 1000;
constexpr uint64_t kSaveRetryBackoffMaxMs = 30000;
uint64_t g_save_next_retry_ms = 0;
uint64_t g_save_backoff_ms = 0;
// 已交给 writer 的版本号。writer 写成功后 saved_version 会追平它；
// 未追平时先区分 queued/in-flight，只有已结束的失败才走退避重排。
uint64_t g_save_scheduled_version = 0;

void ScheduleAutoSave() {
    const uint64_t now = GameState::NowMs();
    if (!g_save_pending) {
        g_save_pending = true;
        g_save_first_ms = now;
        g_save_next_retry_ms = 0;
        g_save_backoff_ms = 0;
        g_save_scheduled_version = 0;
    }
    g_save_last_change_ms = now;
}

} // namespace

void ClearOverlayConfigAutoSave() {
    g_save_pending = false;
    g_save_first_ms = 0;
    g_save_last_change_ms = 0;
    g_save_next_retry_ms = 0;
    g_save_backoff_ms = 0;
    g_save_scheduled_version = 0;
}

bool FlushOverlayConfigAutoSave(bool force, bool input_active) {
    if (!g_save_pending) {
        return true;
    }
    if (force && !HasUnsavedOverlayConfigChange()) {
        // A completed auto-save needs flushing/clearing, not another disk write.
        WaitForOverlayConfigSaveFlush();
        if (!HasUnsavedOverlayConfigChange()) {
            ClearOverlayConfigAutoSave();
            return true;
        }
    }
    const uint64_t now = GameState::NowMs();

    // 上一轮已经交给 writer：先看它写成没写成。
    if (!force && g_save_scheduled_version != 0) {
        SaveProgress progress = SaveProgress::Saved;
        if (GetOverlayConfigSavedVersion() < g_save_scheduled_version) {
            // Keep the normal per-frame path lock-free during the retry window.
            if (now < g_save_next_retry_ms) return false;
            progress = GetSaveProgress(g_save_scheduled_version);
        }
        if (progress == SaveProgress::Saved) {
            // 落盘成功的是"排程那一刻"的快照。writer 做 IO 期间(跨进程锁最坏 3 秒
            // + 2 次 fsync)用户继续改配置的话，version 已经涨过 scheduled_version，
            // 那些改动并不在刚写下去的那份里。此时清 pending = 静默丢掉它们
            // (下一次 kill -9 或磁盘热重载就再也找不回来)——必须重排一轮。
            if (!HasUnsavedOverlayConfigChange()) {
                ClearOverlayConfigAutoSave();
                return true;
            }
            g_save_scheduled_version = 0;
            g_save_next_retry_ms = 0;
            g_save_backoff_ms = 0;
            g_save_first_ms = now;
            g_save_last_change_ms = now;
            return false;
        }
        // Slow IO is not failure: do not queue the same snapshot behind itself.
        if (progress == SaveProgress::InFlight) {
            return false;
        }
        // 退避到期仍未成功，按失败处理：拉长退避后重排一次。
        const uint64_t next_backoff =
            g_save_backoff_ms == 0 ? kSaveRetryBackoffMinMs : g_save_backoff_ms * 2;
        g_save_backoff_ms =
            next_backoff > kSaveRetryBackoffMaxMs ? kSaveRetryBackoffMaxMs : next_backoff;
    } else if (!force) {
        const uint64_t since_first = now - g_save_first_ms;
        if (input_active && since_first < kSaveMaxDelayMs) {
            return false;
        }
        const uint64_t since_change = now - g_save_last_change_ms;
        if (since_change < kSaveQuietMs && since_first < kSaveMaxDelayMs) {
            return false;
        }
    }

    // 只是把快照放进 writer 的单槽并 notify，不做任何 IO。
    // force bypasses automatic debounce/backoff and captures the latest snapshot.
    g_save_scheduled_version = QueueOverlayConfigSnapshot();
    if (g_save_backoff_ms == 0) {
        g_save_backoff_ms = kSaveRetryBackoffMinMs;
    }
    g_save_next_retry_ms = now + g_save_backoff_ms;

    if (force) {
        // 退出 / 显式保存路径：这里必须等落盘真做完，否则进程可能先死。
        WaitForOverlayConfigSaveFlush();
        if (GetOverlayConfigSavedVersion() >= g_save_scheduled_version &&
            !HasUnsavedOverlayConfigChange()) {
            ClearOverlayConfigAutoSave();
            return true;
        }
        return false;
    }
    return false;
}

bool CommitOverlayConfigSnapshot(const CheatConfig& config, bool auto_save) {
    const bool changed = SetOverlayConfigSnapshot(config);
    if (changed) {
        ApplyVisualConfigToEsp(config);
        titan::radar::RuntimeSettingsStore::Instance().ApplyConfig(config.radar);
    }
    if (auto_save && (changed || HasUnsavedOverlayConfigChange())) {
        // 允许用户先关闭自动保存修改，再重新开启自动保存：即使本帧配置内容
        // 没再变化，也要把此前的 dirty snapshot 排入一次保存。
        // pending 已存在时只有真实变化才刷新 quiet window，避免每帧把保存无限推迟。
        if (changed || !g_save_pending) {
            ScheduleAutoSave();
        }
    }
    return changed;
}

} // namespace titan::codv
