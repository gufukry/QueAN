#include "codv_runtime.h"
#include "driver_diagnostics.h"
#include "../../runtime/native_diagnostics.h"

#include "../config/runtime_config.h"
#include "../game/game_state.h"
#include "../game/reader.h"
#include "../game/ue4/FNamePool.h"
#include "../game/visibility/visible_scene.h"
#include "../memory/base_rw.h"
#include "../game/physx_bridge/PhysxBridge.h"
#include "../radar/minimap_render.h"
#include "../radar/radar_module.h"
#include "../radar/radar_settings.h"
#include "../render/esp_assets.h"
#include "../render/esp_projection.h"
#include "../utils/color_util.h"
#include "control_runtime.h"
#include "Android_driver/kernel_driver.h"

#include "Android_draw/esp.h"

#include <android/log.h>
#include <pthread.h>
#include <sys/stat.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

namespace titan::codv {
namespace {

struct RuntimeSnapshot {
    FReaderSnapshot reader;
    // 单调递增的发布序号。缓冲区取自 3 格池、地址会被复用，指针相等不代表内容
    // 相同 —— 派生数据(玩家名单)按这个序号判断"还是不是同一份快照"。
    uint64_t publish_id = 0;
};

std::atomic<uint64_t> g_snapshot_publish_id{0};

struct RuntimeContext {
    // 一个进程一个 BaseRW，reader/PhysX/池扫描/维护/陀螺五条线程共用。
    // BaseRW 构造后 backend 只读、目标状态是进程级 atomic（s_target_state），
    // 底下六个后端本来就是共享单例（Paradise 走 ParadiseSession 换 fd），
    // 所以共用不需要加锁 —— ioctl 本身是串行点，与 ZEN
    // driver::read @0x4d8f54「每后端一个全局对象、所有线程共享不加锁」同形。
    std::unique_ptr<BaseRW> driver;
    FDataReader worker_reader;
    CheatConfig cheat_config;
    TitanRuntimeConfig config;
    std::shared_ptr<const RuntimeSnapshot> snapshot;
    std::array<std::shared_ptr<RuntimeSnapshot>, 3> snapshot_pool;
    size_t snapshot_pool_cursor = 0;
    float last_screen_w = 0.0f;
    float last_screen_h = 0.0f;
    bool loaded = false;
    bool config_retry_pending = false;
    uint64_t next_config_retry_ms = 0;
    uint64_t next_config_check_ms = 0;
    uint64_t last_config_mtime_ms = 0;
    uint64_t last_overlay_config_version = 0;
};

RuntimeContext g_ctx;
std::mutex g_ctx_mutex;
std::mutex g_runtime_lifecycle_mutex;

std::atomic<bool> g_maint_running{false};
std::thread g_maint_thread;

std::atomic<bool> g_reader_running{false};
std::thread g_reader_thread;

std::atomic<bool> g_gyro_running{false};
std::thread g_gyro_thread;
// 循环节拍(active 500us / idle 50ms)已下沉进 control_runtime 的
// WaitForGyroHiFreqWork —— 睡眠必须和 active 判据在同一把锁下才能被提前唤醒。

std::mutex g_reader_wake_mtx;
std::condition_variable g_reader_wake_cv;
bool g_reader_wake_pending = false;
std::mutex g_maint_wake_mtx;
std::condition_variable g_maint_wake_cv;
bool g_maint_check_pending = false;

void WakeReader() {
    {
        std::lock_guard<std::mutex> lock(g_reader_wake_mtx);
        g_reader_wake_pending = true;
    }
    g_reader_wake_cv.notify_one();
}

void WaitForReaderWake() {
    std::unique_lock<std::mutex> lock(g_reader_wake_mtx);
    g_reader_wake_cv.wait_for(
        lock, std::chrono::milliseconds(1000),
        [] {
            return g_reader_wake_pending ||
                   !g_reader_running.load(std::memory_order_acquire);
        });
    g_reader_wake_pending = false;
}

void StartMaintenanceThread(BaseRW* drv) {
    {
        std::lock_guard<std::mutex> lock(g_maint_wake_mtx);
        if (g_maint_running.exchange(true)) return;
        g_maint_check_pending = false;
    }
    diagnostics::Log("worker.maintenance.create.begin");
    g_maint_thread = std::thread([drv] {
        pthread_setname_np(pthread_self(), "TitanMaint");
        diagnostics::Log("worker.maintenance.enter");
        bool previous_ready = false;
        while (g_maint_running.load()) {
            if (drv) {
                GameState::Update(drv);
            }
            const bool ready = GameState::IsReady();
            if (ready && !previous_ready) {
                WakeReader();
            }
            previous_ready = ready;
            const auto delay = ready ? std::chrono::milliseconds(5000)
                                     : std::chrono::milliseconds(500);
            std::unique_lock<std::mutex> wl(g_maint_wake_mtx);
            g_maint_wake_cv.wait_for(
                wl,
                delay,
                [] {
                    return g_maint_check_pending ||
                           !g_maint_running.load(std::memory_order_acquire);
                });
            g_maint_check_pending = false;
        }
        diagnostics::Log("worker.maintenance.exit");
    });
    diagnostics::Log("worker.maintenance.create.end");
}

void RequestMaintenanceCheck() {
    {
        std::lock_guard<std::mutex> lock(g_maint_wake_mtx);
        if (g_maint_check_pending) return;
        g_maint_check_pending = true;
    }
    g_maint_wake_cv.notify_one();
}

void StopMaintenanceThread() {
    {
        std::lock_guard<std::mutex> lock(g_maint_wake_mtx);
        if (!g_maint_running.exchange(false)) return;
    }
    g_maint_wake_cv.notify_all();
    if (g_maint_thread.joinable()) g_maint_thread.join();
}

void StopPhysxRuntime() {
    auto& visibility = ::codv::visibility::SceneManager::Instance();
    // Join even when a previously queued asynchronous shutdown is in flight.
    visibility.Shutdown();
}

std::shared_ptr<RuntimeSnapshot> AcquireSnapshotBufferLocked() {
    for (size_t attempt = 0; attempt < g_ctx.snapshot_pool.size(); ++attempt) {
        const size_t idx = (g_ctx.snapshot_pool_cursor + attempt) % g_ctx.snapshot_pool.size();
        auto& slot = g_ctx.snapshot_pool[idx];
        if (!slot) {
            slot = std::make_shared<RuntimeSnapshot>();
            g_ctx.snapshot_pool_cursor = (idx + 1) % g_ctx.snapshot_pool.size();
            return slot;
        }
        if (slot.use_count() == 1) {
            g_ctx.snapshot_pool_cursor = (idx + 1) % g_ctx.snapshot_pool.size();
            return slot;
        }
    }
    return std::make_shared<RuntimeSnapshot>();
}

void StopPhysxIfConfigDisabled(const CheatConfig& cfg) {
    if (cfg.physx.enabled && cfg.physx.use_line_of_sight &&
        NeedsPhysxLineOfSight(cfg)) {
        return;
    }
    ::codv::visibility::SceneManager::Instance().RequestShutdown();
}

void PublishEmptyReaderSnapshot() {
    ResetControlRuntimeStatus(GameState::NowMs());
    std::lock_guard<std::mutex> lock(g_ctx_mutex);
    auto next = AcquireSnapshotBufferLocked();
    next->reader.Characters.clear();
    next->reader.Items.clear();
    next->reader.SelfData = {};
    next->reader.SpikeState = {};
    next->reader.TimestampMs = 0;
    next->publish_id = g_snapshot_publish_id.fetch_add(1, std::memory_order_relaxed) + 1;
    g_ctx.snapshot = std::move(next);
}

void ReaderWorkerLoop(BaseRW* drv) {
    bool invalid_state_published = false;
    bool have_config = false;
    uint64_t cached_config_version = 0;
    CheatConfig cfg{};
    while (g_reader_running.load()) {
        auto frame_start = std::chrono::steady_clock::now();
        float screen_w = 1.0f;
        float screen_h = 1.0f;
        {
            std::lock_guard<std::mutex> lock(g_ctx_mutex);
            if (!have_config ||
                cached_config_version != g_ctx.last_overlay_config_version) {
                cfg = g_ctx.cheat_config;
                cached_config_version = g_ctx.last_overlay_config_version;
                have_config = true;
            }
            screen_w = std::max(g_ctx.last_screen_w, 1.0f);
            screen_h = std::max(g_ctx.last_screen_h, 1.0f);
        }

        if (!drv || !GameState::IsReady()) {
            if (!invalid_state_published) {
                g_ctx.worker_reader.ClearCaches();
                ResetAimControls();
                PublishEmptyReaderSnapshot();
                invalid_state_published = true;
            }
            WaitForReaderWake();
            continue;
        }

        const uintptr_t world = GameState::GetWorld();
        if (!GameState::IsValidPtr(world)) {
            if (!invalid_state_published) {
                g_ctx.worker_reader.ClearCaches();
                ResetAimControls();
                PublishEmptyReaderSnapshot();
                invalid_state_published = true;
            }
            WaitForReaderWake();
            continue;
        }
        invalid_state_published = false;

        StopPhysxIfConfigDisabled(cfg);
        g_ctx.worker_reader.UpdateFrame(drv, world, cfg);
        titan::radar::RadarTick(g_ctx.worker_reader);

        const bool camera_ok = g_ctx.worker_reader.GetSelfData().bCameraValid;
        if (!camera_ok) {
            if (GameState::IncrementFail()) {
                RequestMaintenanceCheck();
            }
            ResetAimControls();
            ResetControlRuntimeStatus(GameState::NowMs());
        }

        std::shared_ptr<RuntimeSnapshot> next_snapshot;
        {
            std::lock_guard<std::mutex> lock(g_ctx_mutex);
            next_snapshot = AcquireSnapshotBufferLocked();
        }
        g_ctx.worker_reader.CaptureSnapshotInto(cfg, next_snapshot->reader);
        static DriverDiagnosticLimiter reader_diagnostic;
        if (reader_diagnostic.Due()) {
            const auto& snap = next_snapshot->reader;
            const uintptr_t net = drv->read<uintptr_t>(world + UE4::Offsets::UWorld::NetDriver);
            const int actor_count = net ? drv->read<int>(net + UE4::Offsets::UNetDriver::ActorsCount) : 0;
            std::fprintf(stderr,
                "[WBC-DIAG] reader pid=%d actors=%d known=%zu snapshot=%zu items=%zu camera=%d pawn=%d mode=%d\n",
                GameState::GetPid(), actor_count, g_ctx.worker_reader.GetCharacters().size(),
                snap.Characters.size(), snap.Items.size(), camera_ok,
                snap.SelfData.PawnAddress != 0, cfg.misc.coordinate_decrypt_mode);
        }
        next_snapshot->publish_id =
            g_snapshot_publish_id.fetch_add(1, std::memory_order_relaxed) + 1;
        {
            std::lock_guard<std::mutex> lock(g_ctx_mutex);
            g_ctx.snapshot = std::move(next_snapshot);
        }

        if (camera_ok) {
            RunAimControls(drv, g_ctx.worker_reader, cfg, screen_w, screen_h);
        }

        // A transient self-chain read failure is already debounced inside
        // FDataReader::UpdateFrame.  Do not route it through WaitForReaderWake:
        // that wait is intentionally one second for the out-of-game state, but
        // using it here freezes the last published actor snapshot for exactly
        // that second while the game is still running.
        const int target_hz =
            std::clamp(cfg.misc.fps, kReaderSamplingMinHz, kReaderSamplingMaxHz);
        const auto tick = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
            std::chrono::duration<double>(1.0 / static_cast<double>(target_hz)));
        auto elapsed = std::chrono::steady_clock::now() - frame_start;
        if (elapsed < tick) {
            std::this_thread::sleep_for(tick - elapsed);
        } else {
            // 超预算(读一拍比目标间隔还慢)时以前是 yield()。SCHED_OTHER 下
            // 没有同优先级就绪线程时 yield 立即返回 —— 等于不让步,reader 以
            // 100% 占空比连轴跑,把驱动 ioctl 通道占死,渲染线程那次
            // RefreshRenderCamera 只能排队 = 用户看到的一顿一顿。
            // 恰恰是"已经慢了"的时候最该松手,给渲染/输出线程一个真实窗口。
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
    ResetAimControls();
}

void StartReaderThread(BaseRW* drv) {
    if (g_reader_running.exchange(true)) return;
    diagnostics::Log("worker.reader.create.begin");
    g_reader_thread = std::thread([drv] {
        pthread_setname_np(pthread_self(), "TitanReader");
        diagnostics::Log("worker.reader.enter");
        ReaderWorkerLoop(drv);
        diagnostics::Log("worker.reader.exit");
    });
    diagnostics::Log("worker.reader.create.end");
}

void StopReaderThread() {
    {
        std::lock_guard<std::mutex> lock(g_reader_wake_mtx);
        if (!g_reader_running.exchange(false)) return;
        g_reader_wake_pending = true;
    }
    g_reader_wake_cv.notify_all();
    if (g_reader_thread.joinable()) g_reader_thread.join();
}

void GyroHiFreqLoop(BaseRW* drv) {
    pthread_setname_np(pthread_self(), "TitanGyroHF");
    diagnostics::Log("worker.gyro.enter");
    // ZEN _Z6AimBotPv 是常转循环:睡眠在**循环开头**且从不无限期 park(0x4f5208
    // CSEL 只在 500us / 50ms 之间选)。空闲那一拍照样跑帧复位, 所以"没目标"会被
    // 自动归零。节拍已下沉进 WaitForGyroHiFreqWork —— 它按上一拍是否 active 选档,
    // 同时仍能被 PublishGyroHiFreqState / SetGyroHiFreqActive 提前唤醒。
    bool active = false;
    while (g_gyro_running.load()) {
        if (!titan::codv::WaitForGyroHiFreqWork(active)) break;
        active = titan::codv::RunGyroHiFreqTick(drv);
    }
    diagnostics::Log("worker.gyro.exit");
}

void StartGyroThread(BaseRW* drv) {
    if (g_gyro_running.exchange(true)) return;
    titan::codv::SetGyroHiFreqActive(true);
    diagnostics::Log("worker.gyro.create.begin");
    g_gyro_thread = std::thread(GyroHiFreqLoop, drv);
    diagnostics::Log("worker.gyro.create.end");
}

void StopGyroThread() {
    if (!g_gyro_running.exchange(false)) return;
    titan::codv::SetGyroHiFreqActive(false);
    if (g_gyro_thread.joinable()) g_gyro_thread.join();
}

} // namespace

void ApplyVisualConfigToEsp(const CheatConfig& config) {
    // 四个调用点全都已经在"配置真变了"的门里(CommitOverlayConfigSnapshot 的 changed、
    // DrawFrame 的 sync_visual_config、加载/回滚两个一次性动作)。这里再挂一层
    // CheatConfigEquals 去重永远命中不了,代价是一份 2.3KB 静态副本 + 每次全量比较。
    const PlayerCheats& player = config.player;
    ESP::g_settings.enabled = config.misc.enable_esp;
    ESP::g_settings.box = player.draw_box;
    ESP::g_settings.skeleton = player.draw_bone;
    ESP::g_settings.health_bar = player.draw_blood;
    ESP::g_settings.armor_bar = player.draw_armor;
    ESP::g_settings.ammo = player.draw_ammo;
    ESP::g_settings.head_icon = player.draw_head_icon;
    ESP::g_settings.head_icon_size = player.head_icon_size;
    ESP::g_settings.head_icon_fixed = player.head_icon_fixed_size;
    ESP::g_settings.head_icon_px = player.head_icon_px;
    ESP::g_settings.weapon_icon = player.draw_weapon_icon;
    ESP::g_settings.weapon_text = player.draw_weapon_text;
    ESP::g_settings.distance = player.draw_distance;
    ESP::g_settings.snap_line = player.draw_snap_line;
    ESP::g_settings.player_name = player.draw_player_name;
    ESP::g_settings.ai_label = player.draw_ai_label;
    ESP::g_settings.spike_marker = player.draw_spike_marker;
    ESP::g_settings.spike_carrier_red_name = player.spike_carrier_red_name;
    ESP::g_settings.crouch_marker = player.draw_crouch_marker;
    ESP::g_settings.offscreen_arrow = config.misc.early_warning;
    ESP::g_settings.cover_color = player.cover_color_enabled;
    ESP::g_settings.bone_head_solid = player.bone_head_solid;
    ESP::g_settings.bone_miss_hand_mode = player.bone_miss_hand_mode;
    ESP::g_settings.bone_point_show = player.bone_point_show;
    ESP::g_settings.box_style = static_cast<int>(player.box_style);
    ESP::g_settings.player_name_pos = player.player_name_pos;
    ESP::g_settings.player_name_size = player.player_name_size;
    ESP::g_settings.weapon_icon_pos = player.weapon_icon_pos;
    ESP::g_settings.weapon_icon_scale = player.weapon_icon_size;
    ESP::g_settings.weapon_icon_fixed = player.weapon_icon_fixed_size;
    ESP::g_settings.weapon_icon_px = player.weapon_icon_px;
    ESP::g_settings.weapon_text_pos = player.weapon_text_pos;
    ESP::g_settings.weapon_text_size = player.weapon_text_size;
    ESP::g_settings.bar_position = player.bar_position;
    ESP::g_settings.health_bar_position = player.health_bar_position;
    ESP::g_settings.armor_bar_position = player.armor_bar_position;
    ESP::g_settings.health_bar_thickness = player.health_bar_thickness;
    ESP::g_settings.armor_bar_thickness = player.armor_bar_thickness;
    ESP::g_settings.health_armor_gap = player.health_armor_gap;
    ESP::g_settings.skeleton_thickness = player.bone_thickness;
    ESP::g_settings.joint_radius = player.bone_joint_radius;
    ESP::g_settings.box_thickness = player.box_thickness;
    ESP::g_settings.color_box = RgbToU32(player.box_color);
    ESP::g_settings.color_skeleton = RgbToU32(player.bone_color);
    ESP::g_settings.color_snap_line = RgbToU32(player.snap_line_color);
    ESP::g_settings.color_health = RgbToU32(player.health_color);
    ESP::g_settings.color_armor = RgbToU32(player.armor_color);
    ESP::g_settings.color_name = RgbToU32(player.name_color, 240);
    ESP::g_settings.color_ai = RgbToU32(player.ai_color);
    ESP::g_settings.color_weapon = RgbToU32(player.weapon_color, 240);
    ESP::g_settings.color_distance = RgbToU32(player.distance_color, 240);
    ESP::g_settings.color_cover_box = RgbToU32(player.cover_box_color);
    ESP::g_settings.color_cover_skeleton = RgbToU32(player.cover_bone_color);
    ESP::g_settings.color_cover_snap_line = RgbToU32(player.cover_snap_line_color);
    ESP::g_settings.color_cover_health = RgbToU32(player.cover_health_color);
    ESP::g_settings.color_cover_armor = RgbToU32(player.cover_armor_color);
    ESP::g_settings.color_cover_info = RgbToU32(player.cover_info_color, 240);
}

// 玩家名单是 reader 快照的纯派生数据(拷贝全部角色 + 算距离 + 排序)，且只有
// 「视觉→玩家名单」那一页打开时才有人看。过去每帧重算一遍：同一份 reader 快照
// 会被反复投影成同一张表(渲染 120 帧/s，reader 发布远低于此)。
// 现在按发布序号缓存 —— 快照没换就直接复用，换了才重算一次。
//
// 没有把它挪进 reader 线程：那样一来即使没人打开这一页也要每拍付一次全量拷贝
// + 排序，比现在更亏。缓存放在调用线程的 thread_local 里，天然无竞争。
SelfWeaponStatusSnapshot GetSelfWeaponStatusSnapshot() {
    std::shared_ptr<const RuntimeSnapshot> snapshot;
    {
        std::lock_guard<std::mutex> lock(g_ctx_mutex);
        snapshot = g_ctx.snapshot;
    }
    if (!snapshot) {
        return {};
    }
    const FSelfData& self = snapshot->reader.GetSelfData();
    SelfWeaponStatusSnapshot out{};
    out.valid = self.bValid && self.WeaponId > 0;
    out.firing = self.bFiring;
    out.weapon_id = self.WeaponId;
    out.ammo_cur = self.AmmoCur;
    out.ammo_max = self.AmmoMax;
    out.ammo_reserve = self.AmmoReserve;
    out.timestamp_ms = snapshot->reader.TimestampMs;
    return out;
}

SpikeCountdownSnapshot GetSpikeCountdownSnapshot() {
    std::shared_ptr<const RuntimeSnapshot> snapshot;
    {
        std::lock_guard<std::mutex> lock(g_ctx_mutex);
        snapshot = g_ctx.snapshot;
    }
    if (!snapshot) {
        return {};
    }

    const FSpikeState& spike = snapshot->reader.GetSpikeState();
    SpikeCountdownSnapshot out{};
    out.timer_valid = spike.bTimerValid && std::isfinite(spike.RemainingTime) &&
                      std::isfinite(spike.TotalTime) && spike.TotalTime > 0.f;
    out.active = spike.bActive && out.timer_valid && spike.RemainingTime > 0.f;
    out.timestamp_ms = snapshot->reader.TimestampMs;
    if (!out.active) {
        return out;
    }

    // All consumers use the one reader clock, including lifetime extension.
    // Never restart an independent 45-second clock when a read is invalid.
    out.total_seconds = spike.TotalTime;
    out.remaining_seconds = std::clamp(spike.RemainingTime, 0.0f, spike.TotalTime);
    return out;
}

const PlayerRosterSnapshot& GetPlayerRosterSnapshot() {
    thread_local PlayerRosterSnapshot cached;
    thread_local uint64_t cached_publish_id = 0;

    std::shared_ptr<const RuntimeSnapshot> snapshot;
    {
        std::lock_guard<std::mutex> lock(g_ctx_mutex);
        snapshot = g_ctx.snapshot;
    }

    if (!snapshot) {
        cached.players.clear();
        cached_publish_id = 0;
        return cached;
    }
    if (snapshot->publish_id != 0 && snapshot->publish_id == cached_publish_id) {
        return cached;
    }
    cached_publish_id = snapshot->publish_id;

    PlayerRosterSnapshot& roster = cached;
    roster.players.clear();

    const FReaderSnapshot& reader = snapshot->reader;
    const FSelfData& self = reader.GetSelfData();
    roster.players.reserve(reader.GetCharacters().size());

    // The reader intentionally excludes the local Pawn from the render-character
    // array. Add a lightweight local entry here so the 5v5 roster always shows
    // the user's own slot alongside the four teammates.
    if (self.bValid && self.PawnAddress != 0) {
        PlayerRosterEntry local{};
        local.address = self.PawnAddress;
        local.player_name = "本机玩家";
        local.hero_id = self.AvatarId > 0 ? self.AvatarId : self.HeroId;
        local.uid = self.Uid;
        local.current_hp = self.CurrentHp;
        local.max_hp = self.MaxHp > 0.5f ? self.MaxHp : self.CurrentHp;
        local.armor = self.Armor;
        local.weapon_id = self.WeaponId;
        local.has_spike = self.bHasSpike;
        local.is_alive = self.CurrentHp > 0.5f;
        local.is_self = true;
        local.is_teammate = true;
        roster.players.push_back(std::move(local));
    }

    const bool self_pos_valid = self.bValid && self.Position.IsFinite();
    for (const FRenderCharacterData& character : reader.GetCharacters()) {
        if (self.bValid && character.Address == self.PawnAddress) {
            continue;
        }
        PlayerRosterEntry entry{};
        entry.address = character.Address;
        if (!character.PlayerName.empty()) {
            entry.player_name = character.PlayerName;
        }
        entry.hero_id = character.AvatarId > 0 ? character.AvatarId : character.HeroId;
        entry.uid = character.Uid;
        entry.current_hp = character.CurrentHp;
        entry.max_hp = character.MaxHp;
        entry.armor = character.Armor;
        entry.weapon_id = character.WeaponId;
        entry.is_bot = character.bIsBot;
        entry.has_spike = character.bHasSpike;
        entry.is_alive = character.CurrentHp > 0.5f;
        entry.is_self = self.bValid && character.Address == self.PawnAddress;
        entry.is_teammate = entry.is_self ||
            (self.TeamId > 0 && character.TeamId > 0 && character.TeamId == self.TeamId);
        if (self_pos_valid && character.HasValidPosition() && character.Position.IsFinite()) {
            const float dx = character.Position.x - self.Position.x;
            const float dy = character.Position.y - self.Position.y;
            const float dz = character.Position.z - self.Position.z;
            entry.distance_m = std::sqrt(dx * dx + dy * dy + dz * dz) * 0.01f;
            entry.has_distance = entry.distance_m >= 0.f && std::isfinite(entry.distance_m);
        }
        roster.players.push_back(std::move(entry));
    }

    std::sort(roster.players.begin(), roster.players.end(),
              [](const PlayerRosterEntry& lhs, const PlayerRosterEntry& rhs) {
                  const int lhs_group = lhs.is_self ? 0 : (lhs.is_teammate ? 1 : 2);
                  const int rhs_group = rhs.is_self ? 0 : (rhs.is_teammate ? 1 : 2);
                  if (lhs_group != rhs_group) {
                      return lhs_group < rhs_group;
                  }
                  return lhs.address < rhs.address;
              });

    return roster;
}

namespace {

constexpr uint64_t kConfigRetryDelayMs = 1000;
constexpr uint64_t kConfigCheckIntervalMs = 1000;

bool ReloadConfigIfNeeded() {
    const uint64_t now = GameState::NowMs();
    if (g_ctx.config_retry_pending &&
        g_ctx.next_config_retry_ms != 0 &&
        now < g_ctx.next_config_retry_ms) {
        return false;
    }
    if (!g_ctx.config_retry_pending &&
        g_ctx.loaded &&
        g_ctx.next_config_check_ms != 0 &&
        now < g_ctx.next_config_check_ms) {
        return false;
    }
    g_ctx.next_config_check_ms = now + kConfigCheckIntervalMs;

    const char* cfg_path = DefaultRuntimeConfigPath();
    struct stat st {};
    if (::stat(cfg_path, &st) != 0) {
        g_ctx.config_retry_pending = true;
        g_ctx.next_config_retry_ms = now + kConfigRetryDelayMs;
        if (g_ctx.loaded) {
            return false;
        }
        TitanRuntimeConfig loaded = LoadRuntimeConfig();
        g_ctx.config = loaded.raw_json.empty()
            ? TitanRuntimeConfig{}
            : std::move(loaded);
        g_ctx.last_config_mtime_ms = 0;
        g_ctx.loaded = true;
        return true;
    }

    const uint64_t mtime_ms =
        static_cast<uint64_t>(st.st_mtime) * 1000ull +
        static_cast<uint64_t>(st.st_mtim.tv_nsec) / 1000000ull;
    if (!g_ctx.config_retry_pending &&
        g_ctx.loaded &&
        mtime_ms == g_ctx.last_config_mtime_ms) {
        return false;
    }

    const uint64_t self_save_mtime = GetOverlayConfigSelfSavedMtimeMs();
    if (g_ctx.loaded && mtime_ms != 0 && mtime_ms == self_save_mtime) {
        g_ctx.last_config_mtime_ms = mtime_ms;
        g_ctx.config_retry_pending = false;
        g_ctx.next_config_retry_ms = 0;
        return false;
    }

    TitanRuntimeConfig loaded = LoadRuntimeConfig();
    if (loaded.raw_json.empty()) {
        g_ctx.config_retry_pending = true;
        g_ctx.next_config_retry_ms = now + kConfigRetryDelayMs;
        if (g_ctx.loaded) {
            return false;
        }
        g_ctx.config = {};
        g_ctx.last_config_mtime_ms = mtime_ms;
        g_ctx.loaded = true;
        return true;
    }

    g_ctx.config = std::move(loaded);
    g_ctx.last_config_mtime_ms = mtime_ms;
    g_ctx.config_retry_pending = false;
    g_ctx.next_config_retry_ms = 0;
    g_ctx.loaded = true;
    return true;
}

} // namespace

bool DrawFrame(float screen_w, float screen_h) {
    std::lock_guard<std::mutex> lifecycle_lock(g_runtime_lifecycle_mutex);
    if (screen_w <= 0.0f || screen_h <= 0.0f) return false;
    bool start_runtime = false;
    if (!g_ctx.driver) {
        if (!titan::driver::IsKernelDriverGatePassed()) {
            static DriverDiagnosticLimiter gate_diagnostic;
            if (gate_diagnostic.Due()) {
                std::fprintf(stderr, "[WBC-DIAG] startup %s\n",
                    titan::driver::KernelDriverBackendStatusSummary());
            }
            return false;
        }
        diagnostics::Log("runtime.memory.create.begin");
        g_ctx.driver = std::make_unique<BaseRW>();
        diagnostics::Log("runtime.memory.create.end");
        start_runtime = true;
    }
    // 配置热重载不进 g_ctx_mutex：config/loaded/next_config_*/last_config_mtime_ms
    // 只有渲染线程的 DrawFrame 与持同一把 lifecycle 锁的 Shutdown 会碰。
    // 放锁里的话，每秒一次的 stat() 乃至 mtime 变化时的 JSON 全量读+解析
    // 会整段挡住 reader 线程发布快照 = 方框/骨骼定格。
    const bool config_reloaded = ReloadConfigIfNeeded();

    // ApplyRuntimeConfig 单次 = 219 次从 JSON 根开始的全文线性扫描 + 上千次
    // 堆分配(每个点分键一个 vector<string>)。以前它跑在 g_ctx_mutex 里，
    // 热重载的那一帧整段挡住 reader 线程发布快照 —— 一次肉眼可见的卡顿。
    // 现在在锁外算完，锁里只剩一次赋值。
    // CheatConfig 是 2.3KB。这块草稿以前是函数作用域的 `CheatConfig reloaded_config{}`,
    // 每帧无条件 value-init(整片清零 + 逐子结构默认构造)再析构,而它只在
    // config_reloaded 这条 1 秒最多一次的分支里被读。改成渲染线程的 thread_local,
    // 进程内只构造一次,非重载帧零成本。
    static thread_local CheatConfig reloaded_config;
    bool have_reloaded_config = false;
    if (config_reloaded) {
        EnsureOverlayConfigSeededFromDisk();
        if (!HasUnsavedOverlayConfigChange()) {
            {
                std::lock_guard<std::mutex> lock(g_ctx_mutex);
                reloaded_config = g_ctx.cheat_config;
            }
            ApplyRuntimeConfig(g_ctx.config, reloaded_config);
            SetOverlayConfigSnapshotFromDisk(reloaded_config);
            have_reloaded_config = true;
        }
    }

    // 绘制用配置同样 2.3KB。以前每帧在 g_ctx_mutex 里整份拷贝一次 —— 而这把锁正是
    // reader 线程发布快照要拿的锁(见 :269/:276)。配置只在版本号变化时才真的换,
    // 所以按版本号缓存到渲染线程本地:稳态下锁里只剩一次整型比较。
    // (reader 线程 :219-223 早就是这个写法,这里只是把同样的手法补到渲染侧。)
    static thread_local CheatConfig draw_config_cache;
    static thread_local uint64_t draw_config_cached_version = UINT64_MAX;
    std::shared_ptr<const RuntimeSnapshot> draw_snapshot;
    bool sync_visual_config = false;
    {
        std::lock_guard<std::mutex> lock(g_ctx_mutex);
        g_ctx.last_screen_w = screen_w;
        g_ctx.last_screen_h = screen_h;
        if (config_reloaded) {
            g_ctx.cheat_config = have_reloaded_config
                ? reloaded_config
                : GetOverlayConfigSnapshot();
            g_ctx.last_overlay_config_version = GetOverlayConfigVersion();
            sync_visual_config = true;
        } else {
            const uint64_t overlay_config_version = GetOverlayConfigVersion();
            if (overlay_config_version != g_ctx.last_overlay_config_version) {
                g_ctx.cheat_config = GetOverlayConfigSnapshot();
                g_ctx.last_overlay_config_version = overlay_config_version;
                sync_visual_config = true;
            }
        }
        if (sync_visual_config ||
            draw_config_cached_version != g_ctx.last_overlay_config_version) {
            draw_config_cache = g_ctx.cheat_config;
            draw_config_cached_version = g_ctx.last_overlay_config_version;
        }
        draw_snapshot = g_ctx.snapshot;
    }
    const CheatConfig& draw_config = draw_config_cache;
    if (sync_visual_config) {
        ApplyVisualConfigToEsp(draw_config);
    }
    if (start_runtime) {
        BaseRW* driver = g_ctx.driver.get();
        StartReaderThread(driver);
        StartMaintenanceThread(driver);
        StartGyroThread(driver);
    }
    static DriverDiagnosticLimiter render_diagnostic;
    if (render_diagnostic.Due()) {
        std::fprintf(stderr,
            "[WBC-DIAG] render driver=%s pid=%d world=%d ready=%d snapshot=%d stamp=%llu characters=%zu esp=%d\n",
            titan::driver::DriverKindName(titan::driver::GetKernelDriverConfig().kind),
            GameState::GetPid(), GameState::GetWorld() != 0, GameState::IsReady(),
            bool(draw_snapshot),
            static_cast<unsigned long long>(draw_snapshot ? draw_snapshot->reader.TimestampMs : 0),
            draw_snapshot ? draw_snapshot->reader.Characters.size() : 0,
            draw_config.misc.enable_esp);
    }
    if (!GameState::IsReady()) {
        return false;
    }

    if (!draw_snapshot) {
        return false;
    }
    const uint64_t now_ms = GameState::NowMs();
    const uint64_t snapshot_ms = draw_snapshot->reader.TimestampMs;
    const bool snapshot_stale =
        snapshot_ms == 0 ||
        (now_ms != 0 && snapshot_ms > now_ms);
    if (snapshot_stale) {
        return false;
    }

    const bool draw_esp = draw_config.misc.enable_esp;
    const bool draw_minimap = draw_config.misc.show_overlay_minimap;
    if (!draw_esp && !draw_minimap) {
        return false;
    }

    // 所有驱动都在 render 线程重读 camera POV,快照相机会产生"一帧一帧"顿卡感。
    // FSelfData 带 6 个 std::string(武器 actor/class 名),按帧新建 = 每帧 malloc/free;
    // 用渲染线程的 thread_local 复用容量,每帧仍整份赋值,内容逐位相同。
    static thread_local FSelfData live_self;
    const FSelfData* self_override = nullptr;
    live_self = draw_snapshot->reader.GetSelfData();
    if (FDataReader::RefreshRenderCamera(g_ctx.driver.get(), live_self)) {
        self_override = &live_self;
    }
    titan::radar::DrawOverlayMinimap(draw_snapshot->reader, draw_config, self_override);
    DrawEspFromReader(draw_snapshot->reader, draw_config, screen_w, screen_h, self_override);
    return true;
}

void Shutdown() {
    std::lock_guard<std::mutex> lifecycle_lock(g_runtime_lifecycle_mutex);
    diagnostics::Log("runtime.shutdown.begin");
    StopGyroThread();
    diagnostics::Log("runtime.shutdown.gyro_stopped");
    StopReaderThread();
    diagnostics::Log("runtime.shutdown.reader_stopped");
    StopMaintenanceThread();
    diagnostics::Log("runtime.shutdown.maintenance_stopped");
    StopPhysxRuntime();
    diagnostics::Log("runtime.shutdown.physx_stopped");
    titan::radar::RadarShutdown();
    diagnostics::Log("runtime.shutdown.radar_stopped");
    ResetAimControls();
    ResetControlRuntimeStatus(GameState::NowMs());
    g_ctx.worker_reader.ClearCaches();
    GameState::Reset();
    g_ctx.driver.reset();
    {
        std::lock_guard<std::mutex> lock(g_ctx_mutex);
        g_ctx.cheat_config = {};
        g_ctx.config = {};
        g_ctx.snapshot.reset();
        for (auto& slot : g_ctx.snapshot_pool) {
            slot.reset();
        }
        g_ctx.snapshot_pool_cursor = 0;
        g_ctx.last_screen_w = 0.0f;
        g_ctx.last_screen_h = 0.0f;
        g_ctx.loaded = false;
        g_ctx.config_retry_pending = false;
        g_ctx.next_config_retry_ms = 0;
        g_ctx.next_config_check_ms = 0;
        g_ctx.last_config_mtime_ms = 0;
        g_ctx.last_overlay_config_version = 0;
    }
    diagnostics::Log("runtime.shutdown.end");
}

} // namespace titan::codv
