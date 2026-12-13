#include "game_state.h"

#include "ue4/FNamePool.h"
#include "physx_bridge/PhysxBridge.h"
#include "../radar/radar_protocol.h"

#include <atomic>
#include <mutex>
#include <string>

#ifdef __ANDROID__
#include <android/log.h>
#include <time.h>
#endif

namespace GameState {

uint64_t NowMs() {
#ifdef __ANDROID__
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<uint64_t>(ts.tv_sec) * 1000 + ts.tv_nsec / 1000000;
#else
    return 0;
#endif
}

namespace {
std::atomic<int> GGamePid{0};
std::atomic<uintptr_t> GLibUE4{0};
std::atomic<uintptr_t> GGNamePtr{0};
std::atomic<uintptr_t> GWorldPtr{0};
std::atomic<uint32_t> GLevelMapCodeNameHash{0};
std::atomic<uint32_t> GRawLevelMapCodeNameHash{0};
std::atomic<bool> GInitComplete{false};
std::atomic<uint8_t> GReadFailCount{0};
std::atomic<uint64_t> GLastCheckMs{0};
std::atomic<uint64_t> GLastGNameRefreshMs{0};
std::atomic<uint64_t> GLastDeepValidateMs{0};

// 唯一调用者是 TitanMaint 线程 (codv_runtime.cpp)，它自己就跑在
// `ready ? 5000ms : 500ms` 的 sleep 循环上。原先这里还有三个 5000ms 常量
// (CheckIntervalMs / WorldRefreshMs / MapRefreshMs)，与外层就绪时的一拍逐拍
// 重合、永远命中 —— 三个常量连同两个时间戳 atomic 一起删掉，节流交给外层。
// 剩下两个是真降频：GName 3 拍一次、深校验 2 拍一次。
constexpr uint64_t CheckIntervalFastMs = 2000;
constexpr uint64_t GNameRefreshMs = 15000;
constexpr uint64_t DeepValidateMs = 10000;

// A world change may publish an empty name and its replacement in one Update.
// Version publication alone cannot protect a reader copying a reused slot.
std::mutex g_map_name_mutex;
std::string g_map_name_slots[2];
std::atomic<uint32_t> GMapNameVersion{0};
// FNamePool 查表跳过门：NamePrivate 索引没变就不必再解一次名字。换局时
// ClearCachedMapName 把它归零，下一拍必定重解 —— 这就是"强制刷新"的表达，
// 不需要额外的标志位。
std::atomic<uint32_t> GMapNameIdx{0};
std::atomic<uint64_t> g_current_process_start_time{0};

struct ResolvedProcess {
    int pid = 0;
    uint64_t start_time = 0;
    bool session_changed = false;
};
} // namespace

static void SetGNamePtr(uintptr_t gname) {
    const uintptr_t prev = GGNamePtr.load(std::memory_order_relaxed);
    if (prev == gname) return;
    GGNamePtr.store(gname, std::memory_order_relaxed);
    FNamePool::initialize(gname);
}

static void PublishMapName(std::string name) {
    std::lock_guard<std::mutex> lock(g_map_name_mutex);
    const uint32_t ver = GMapNameVersion.load(std::memory_order_relaxed);
    g_map_name_slots[(ver + 1) & 1] = std::move(name);
    GMapNameVersion.store(ver + 1, std::memory_order_release);
}

static void ClearCachedMapName() {
    PublishMapName(std::string());
    GMapNameIdx.store(0, std::memory_order_relaxed);
    GLevelMapCodeNameHash.store(0, std::memory_order_relaxed);
    GRawLevelMapCodeNameHash.store(0, std::memory_order_relaxed);
    physx_set_current_map_key(0);
}

static void SetWorldPtr(uintptr_t world) {
    const uintptr_t previous = GWorldPtr.exchange(world, std::memory_order_relaxed);
    if (previous != world) {
        // 归零 GMapNameIdx，下一拍 RefreshMapName 必定重解名字。
        ClearCachedMapName();
    }
}

static void InvalidateWorldPtr() {
    SetWorldPtr(0);
    GLastDeepValidateMs.store(0, std::memory_order_relaxed);
}

static void ResetTrackedState() {
    GLibUE4.store(0, std::memory_order_relaxed);
    SetGNamePtr(0);
    InvalidateWorldPtr();
    GInitComplete.store(false, std::memory_order_relaxed);
    GReadFailCount.store(0, std::memory_order_relaxed);
    GLastGNameRefreshMs.store(0, std::memory_order_relaxed);
    g_current_process_start_time.store(0, std::memory_order_relaxed);
}

static ResolvedProcess ResolveProcess(BaseRW* drv, int current_pid) {
    if (current_pid > 0 &&
        BaseRW::IsProcessCmdline(current_pid, UE4::Offsets::CODV::PackageName)) {
        const uint64_t start_time = BaseRW::GetProcessStartTime(current_pid);
        const uint64_t known_start_time = g_current_process_start_time.load(std::memory_order_relaxed);
        return {current_pid, start_time,
                start_time != 0 && known_start_time != 0 && start_time != known_start_time};
    }

    const int found = drv->find_process(UE4::Offsets::CODV::PackageName);
    // 诊断: 找到/找不到游戏进程都记一次(节流), 定位 "识别不到驱动" 到底是 driver 侧
    // 还是游戏进程侧的问题。
    static int last_logged = -999;
    if (found != last_logged) {
        last_logged = found;
        __android_log_print(ANDROID_LOG_INFO, "TitanGame",
                            "ResolveProcess(%s): found_pid=%d (0=未找到)",
                            UE4::Offsets::CODV::PackageName, found);
    }
    return {found, found > 0 ? BaseRW::GetProcessStartTime(found) : 0, found > 0};
}

static bool ResolveGName(BaseRW* drv) {
    const uintptr_t lib = GLibUE4.load(std::memory_order_relaxed);
    if (!IsValidPtr(lib)) {
        SetGNamePtr(0);
        return false;
    }

    const uintptr_t gp1 = drv->read<uintptr_t>(lib + UE4::Offsets::Global::GNames);
    if (!IsValidPtr(gp1)) {
        SetGNamePtr(0);
        return false;
    }
    const uintptr_t gp2 = drv->read<uintptr_t>(gp1 + UE4::Offsets::PointerChain::GNames0);
    if (!IsValidPtr(gp2)) {
        SetGNamePtr(0);
        return false;
    }
    const uintptr_t gname = drv->read<uintptr_t>(gp2 + UE4::Offsets::PointerChain::GNames1);
    if (!IsValidPtr(gname)) {
        SetGNamePtr(0);
        return false;
    }

    SetGNamePtr(gname);
    GLastGNameRefreshMs.store(NowMs(), std::memory_order_relaxed);
    return true;
}

// GWorld 三级指针链只有一条：resolve_lib=true 时先解析 libUE4 基址(冷启动)，
// false 时读已缓存的基址(周期刷新)。此前这两条路径各自复制了一份逐字相同的
// 指针链 —— 单一实现，勿再拆回两个函数。
static bool ResolveWorld(BaseRW* drv, bool resolve_lib) {
    uintptr_t lib;
    if (resolve_lib) {
        lib = drv->get_module_base(UE4::Offsets::CODV::LibUE4Name);
        if (!IsValidPtr(lib)) {
            ResetTrackedState();
            return false;
        }
        GLibUE4.store(lib, std::memory_order_relaxed);
    } else {
        lib = GLibUE4.load(std::memory_order_relaxed);
        if (!IsValidPtr(lib)) {
            InvalidateWorldPtr();
            return false;
        }
    }

    const uintptr_t p1 = drv->read<uintptr_t>(lib + UE4::Offsets::Global::GWorld);
    if (!IsValidPtr(p1)) {
        InvalidateWorldPtr();
        return false;
    }
    const uintptr_t p2 = drv->read<uintptr_t>(p1 + UE4::Offsets::PointerChain::GWorld0);
    if (!IsValidPtr(p2)) {
        InvalidateWorldPtr();
        return false;
    }
    const uintptr_t world = drv->read<uintptr_t>(p2 + UE4::Offsets::PointerChain::GWorld1);
    if (!UE4::Offsets::Address::IsWorld(world)) {
        InvalidateWorldPtr();
        return false;
    }
    SetWorldPtr(world);
    return true;
}

static bool InitializeOffsets(BaseRW* drv) {
    if (!ResolveWorld(drv, /*resolve_lib=*/true)) {
        return false;
    }
    const bool gname_ok = ResolveGName(drv);
    GInitComplete.store(gname_ok, std::memory_order_relaxed);
    return gname_ok;
}

static bool IsWorldValidDeep(BaseRW* drv, uintptr_t world) {
    if (!IsValidPtr(world)) return false;

    const uintptr_t net_drv = drv->read<uintptr_t>(world + UE4::Offsets::UWorld::NetDriver);
    if (!IsValidPtr(net_drv)) return false;
    struct ActorArrayHeader {
        uintptr_t array = 0;
        int32_t count = 0;
    } actors;
    if (!drv->readv(net_drv + UE4::Offsets::UNetDriver::ActorsArray,
                    &actors, sizeof(actors))) {
        return false;
    }
    return IsValidPtr(actors.array) && actors.count >= 2 &&
        actors.count <= UE4::Offsets::Limits::MaxActors;
}

static void RefreshMapName(BaseRW* drv);

void Update(BaseRW* drv) {
    if (!drv) return;

    const uint64_t now = NowMs();
    const int cur_pid = GGamePid.load(std::memory_order_relaxed);
    const bool init_ok = GInitComplete.load(std::memory_order_relaxed);
    const uint64_t last = GLastCheckMs.load(std::memory_order_relaxed);
    const uint8_t pending_failures = GReadFailCount.load(std::memory_order_relaxed);
    // 就绪时外层 sleep(5000ms) 已经是节流本身，这里不再叠一层同值的门；未就绪
    // 时外层是 500ms，还需要 2000ms 的退避以免空转扫 /proc。
    const bool need_check = init_ok || last == 0 || now - last >= CheckIntervalFastMs ||
                            cur_pid == 0 || pending_failures >= 3;

    if (need_check) {
        GLastCheckMs.store(now, std::memory_order_relaxed);

        const ResolvedProcess process = ResolveProcess(drv, cur_pid);

        if (process.pid > 0) {
            if (cur_pid != process.pid || process.session_changed) {
                ResetTrackedState();
                GGamePid.store(process.pid, std::memory_order_relaxed);
                g_current_process_start_time.store(process.start_time, std::memory_order_relaxed);
                drv->set_pid(process.pid);
            } else if (process.start_time != 0 &&
                       g_current_process_start_time.load(std::memory_order_relaxed) == 0) {
                g_current_process_start_time.store(process.start_time, std::memory_order_relaxed);
            }

            const uintptr_t lib = GLibUE4.load(std::memory_order_relaxed);
            const uintptr_t world = GWorldPtr.load(std::memory_order_relaxed);
            const uint8_t fails = pending_failures;

            // 指针已经全，就每拍重解一次 world(外层 5000ms 一拍)；缺任何一环就
            // 走冷启动全解析。原先在这两条之上还有一层 5000ms 的 WorldRefreshMs
            // 时间戳门，与外层同值，永远命中。
            if (IsValidPtr(world) && IsValidPtr(lib)) {
                GReadFailCount.store(0, std::memory_order_relaxed);
                ResolveWorld(drv, /*resolve_lib=*/false);
            } else {
                InitializeOffsets(drv);
            }

            const uintptr_t cur_lib = GLibUE4.load(std::memory_order_relaxed);
            const uintptr_t cur_world = GWorldPtr.load(std::memory_order_relaxed);
            if (IsValidPtr(cur_lib) && IsValidPtr(cur_world)) {
                bool gname_ok = IsValidPtr(GGNamePtr.load(std::memory_order_relaxed));
                const uint64_t last_gname = GLastGNameRefreshMs.load(std::memory_order_relaxed);
                if (!gname_ok || last_gname == 0 || now - last_gname >= GNameRefreshMs || fails >= 3) {
                    gname_ok = ResolveGName(drv);
                }

                const uint64_t last_deep = GLastDeepValidateMs.load(std::memory_order_relaxed);
                if (last_deep == 0 || now - last_deep >= DeepValidateMs || fails >= 3) {
                    GLastDeepValidateMs.store(now, std::memory_order_relaxed);
                    if (!IsWorldValidDeep(drv, cur_world)) {
                        InvalidateWorldPtr();
                        GInitComplete.store(false, std::memory_order_relaxed);
                    } else {
                        GInitComplete.store(gname_ok, std::memory_order_relaxed);
                    }
                } else {
                    GInitComplete.store(gname_ok, std::memory_order_relaxed);
                }

                // 外层一拍即 5000ms，原先叠的 MapRefreshMs=5000 时间戳门永远
                // 命中。RefreshMapName 自己带 GMapNameIdx 跳过门，重复调用只是
                // 两次读，不会重复查 FNamePool。
                // Fuzz reads GLevel independently from the FName pool:
                // UWorld+0x30 -> PersistentLevel, then +0x498 (8 bytes, low
                // DWORD is the map key). Do not gate map refresh on GNames.
                RefreshMapName(drv);
            }
        } else if (cur_pid != 0) {
            Reset();
        }
    }

}

bool IsReady() {
    return GetPid() > 0 && IsValidPtr(GetLibUE4()) && IsValidPtr(GetWorld());
}

void Reset() {
    GGamePid.store(0, std::memory_order_relaxed);
    BaseRW::set_global_pid(0);
    ResetTrackedState();
    GLastCheckMs.store(0, std::memory_order_relaxed);
}

int GetPid() {
    return GGamePid.load(std::memory_order_relaxed);
}

uintptr_t GetLibUE4() {
    return GLibUE4.load(std::memory_order_relaxed);
}

uintptr_t GetWorld() {
    return GWorldPtr.load(std::memory_order_relaxed);
}

// reader 线程调用，TitanMaint 线程读 —— atomic 必须保留(不是单写者)。
// 原先的 CAS 循环只是为了"封顶到 3 且不回绕"，fetch_add 也能表达：唯一的写者是
// reader 线程一条，所以 prev 就是本次自增前的真值；到 3 即上报一次并停止累加。
bool IncrementFail() {
    const uint8_t prev = GReadFailCount.load(std::memory_order_relaxed);
    if (prev >= 3) return false;
    GReadFailCount.store(static_cast<uint8_t>(prev + 1), std::memory_order_relaxed);
    return prev + 1 == 3;
}

std::string GetCurrentMapName() {
    std::lock_guard<std::mutex> lock(g_map_name_mutex);
    const uint32_t ver = GMapNameVersion.load(std::memory_order_acquire);
    return g_map_name_slots[ver & 1];
}

uint32_t GetCurrentMapKey() {
    return GLevelMapCodeNameHash.load(std::memory_order_relaxed);
}

uint32_t GetRawMapKey() {
    return GRawLevelMapCodeNameHash.load(std::memory_order_relaxed);
}

uint32_t GetCurrentMapNameVersion() {
    return GMapNameVersion.load(std::memory_order_acquire);
}

static void RefreshMapName(BaseRW* drv) {
    if (!drv) return;
    const uintptr_t world = GetWorld();
    if (!IsValidPtr(world)) return;
    const uintptr_t level = drv->read<uintptr_t>(
        world + UE4::Offsets::UWorld::PersistentLevel);
    const uint64_t fuzz_level_value = IsValidPtr(level)
        ? drv->read<uint64_t>(level + UE4::Offsets::ULevel::LevelMapCodeNameHash)
        : 0;
    const uint32_t raw_key = static_cast<uint32_t>(fuzz_level_value);
    GRawLevelMapCodeNameHash.store(raw_key, std::memory_order_relaxed);

    const int idx = drv->read<int>(world + UE4::Offsets::UObject::NamePrivate);
    std::string map_name = GetCurrentMapName();
    if (idx <= 0) {
        const uint32_t fallback_key = titan::radar::MapBuildKey(
            titan::radar::DetectMapFromWorldName(map_name));
        const uint32_t map_key = raw_key != 0 ? raw_key : fallback_key;
        GLevelMapCodeNameHash.store(map_key, std::memory_order_relaxed);
        physx_set_current_map_key(map_key);
        return;
    }
    const uint32_t name_idx = static_cast<uint32_t>(idx);
    const uint32_t cached_name_key = titan::radar::MapBuildKey(
        titan::radar::DetectMapFromWorldName(map_name));
    if (cached_name_key != 0) {
        GLevelMapCodeNameHash.store(cached_name_key, std::memory_order_relaxed);
        physx_set_current_map_key(cached_name_key);
    }
    if (GMapNameIdx.load(std::memory_order_relaxed) == name_idx) {
        if (raw_key != 0) {
            GLevelMapCodeNameHash.store(raw_key, std::memory_order_relaxed);
            physx_set_current_map_key(raw_key);
        }
        return; // idx 没变就跳过 FNamePool 查表
    }
    std::string name = FNamePool::get_name(drv, name_idx);
    if (name.empty() || name == "None") return;
    map_name = name;
    PublishMapName(std::move(name));
    GMapNameIdx.store(name_idx, std::memory_order_relaxed);
    const uint32_t fallback_key = titan::radar::MapBuildKey(
        titan::radar::DetectMapFromWorldName(map_name));
    const uint32_t map_key = raw_key != 0 ? raw_key : fallback_key;
    GLevelMapCodeNameHash.store(map_key, std::memory_order_relaxed);
    physx_set_current_map_key(map_key);
#ifdef __ANDROID__
    __android_log_print(ANDROID_LOG_INFO, "PhysX", "[Map] resolved key=%u raw=%u name=%s",
                        map_key, raw_key, map_name.c_str());
#endif
}

} // namespace GameState
