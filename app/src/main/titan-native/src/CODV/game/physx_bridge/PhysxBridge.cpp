#include "PhysxBridge.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "include/VectorStruct.h"
#include "Game/PhysX.h"
#include "memory/base_rw.h"
#include "game/ue4/UE4Offsets.h"
#include "game/visibility/layer_ray_cache.h"

FGameData GameData{};
std::atomic<BaseRW*> g_physx_driver{nullptr};

namespace {

constexpr uintptr_t kPhysxBatchPageSize = BaseRW::kPageSize;

struct PhysxBatchSegment {
    size_t op_index = 0;
    uintptr_t remote_va = 0;
    uintptr_t local_va = 0;
    size_t size = 0;
};

struct PhysxBatchPageGroup {
    uintptr_t page_base = 0;
    uintptr_t min_addr = 0;
    uintptr_t max_addr = 0;
    std::vector<PhysxBatchSegment> segments;
};

bool IsValidBatchOp(const PhysxDriverBatchReadOp& op) {
    return op.remote_va != 0 && op.local_va != 0 && op.size != 0;
}

} // namespace

extern "C" int physx_driver_read_memory(int pid, uintptr_t remote_va, void* buffer, size_t size) {
    if (pid <= 0 || buffer == nullptr || remote_va == 0 || size == 0) {
        return 0;
    }
    BaseRW* drv = g_physx_driver.load(std::memory_order_acquire);
    const bool success=drv != nullptr && drv->readv_physx(pid, remote_va, buffer, size);
    PhysxRecordBackendAttempt(size,success);
    if (success) {
        PhysxRecordDriverRead(size);
        return 1;
    }
    return 0;
}

extern "C" int physx_driver_batch_read(int pid, PhysxDriverBatchReadOp* ops, size_t count) {
    if (pid <= 0 || ops == nullptr || count == 0) {
        return 0;
    }
    BaseRW* drv = g_physx_driver.load(std::memory_order_acquire);
    if (drv == nullptr || pid != drv->GetPid()) {
        return 0;
    }

    // 这四个容器原来每次调用现建现毁。一次批量读能覆盖上千个页组, 而 groups 里
    // 每个元素自己还带一个 std::vector<PhysxBatchSegment> —— 也就是"每页一次
    // malloc", 再加上 groups 本身扩容时把这些内层 vector 搬一遍。三条 PhysX
    // 更新线程各自按自己的节拍反复进来, 这些分配全砸在同一个 allocator 上,
    // 而渲染线程和 reader 线程也在同一个 allocator 上要内存。
    // 改成线程本地复用: 稳态下容量已经够, 一次堆操作都不做。
    // (每线程一份, 函数内不递归也不重入, 所以复用是安全的。)
    static thread_local std::vector<size_t> pending_segments;
    static thread_local std::vector<uint8_t> failed;
    static thread_local std::vector<PhysxBatchPageGroup> groups;
    static thread_local std::unordered_map<uintptr_t, size_t> group_index;
    // assign / clear 都保留容量。
    pending_segments.assign(count, 0);
    failed.assign(count, 0);
    group_index.clear();
    if (group_index.bucket_count() < 256) {
        group_index.reserve(std::min<size_t>(count, 256));
    }
    // groups 按下标复用已有槽位, group_count 之后的都是上次留下的空壳。
    size_t group_count = 0;

    for (size_t i = 0; i < count; ++i) {
        auto& op = ops[i];
        op.result = -1;
        if (!IsValidBatchOp(op)) {
            continue;
        }

        uintptr_t remote = op.remote_va;
        uintptr_t local = op.local_va;
        size_t remaining = op.size;
        while (remaining > 0) {
            const uintptr_t page_base = remote & ~(kPhysxBatchPageSize - 1);
            const uintptr_t page_end = page_base + kPhysxBatchPageSize;
            size_t chunk = static_cast<size_t>(page_end - remote);
            if (chunk > remaining) {
                chunk = remaining;
            }

            auto [it, inserted] = group_index.emplace(page_base, group_count);
            if (inserted) {
                if (group_count == groups.size()) {
                    groups.emplace_back();
                }
                // 复用上一轮留下的槽位: segments 只 clear 不释放, 容量留着。
                auto& fresh = groups[group_count];
                fresh.page_base = page_base;
                fresh.min_addr = remote;
                fresh.max_addr = remote + chunk;
                fresh.segments.clear();
                ++group_count;
            }
            auto& group = groups[it->second];
            group.min_addr = std::min(group.min_addr, remote);
            group.max_addr = std::max(group.max_addr, remote + chunk);
            group.segments.push_back(PhysxBatchSegment{i, remote, local, chunk});
            ++pending_segments[i];

            remote += chunk;
            local += chunk;
            remaining -= chunk;
        }
    }

    // 每个 page group 原来现 new 一个 vector 再析构。一次批量读能有上千个 group,
    // 而 read_size 上限就是一页 —— 换成线程本地缓冲,malloc/free 从每 group 一次
    // 降到每线程一次。(三条 PhysX 更新线程各自一份,互不干扰。)
    static thread_local std::vector<uint8_t> page;
    // 只走本次真正填充过的前 group_count 个槽位, 后面的是上一轮留下的空壳。
    for (size_t gi = 0; gi < group_count; ++gi) {
        auto& group = groups[gi];
        if (group.segments.empty() || group.max_addr <= group.min_addr) {
            continue;
        }

        const size_t read_size = static_cast<size_t>(group.max_addr - group.min_addr);
        if (page.size() < read_size) {
            page.resize(read_size);
        }
        const bool page_ok=drv->readv(group.min_addr, page.data(), read_size);
        PhysxRecordBackendAttempt(read_size,page_ok);
        if (page_ok) {
            PhysxRecordDriverRead(read_size);
            for (const auto& segment : group.segments) {
                const size_t src_off = static_cast<size_t>(segment.remote_va - group.min_addr);
                std::memcpy(reinterpret_cast<void*>(segment.local_va),
                            page.data() + src_off,
                            segment.size);
                if (pending_segments[segment.op_index] > 0) {
                    --pending_segments[segment.op_index];
                }
            }
            continue;
        }

        for (const auto& segment : group.segments) {
            const bool segment_ok=drv->readv(segment.remote_va,
                           reinterpret_cast<void*>(segment.local_va),
                           segment.size);
            PhysxRecordBackendAttempt(segment.size,segment_ok);
            if (segment_ok) {
                PhysxRecordDriverRead(segment.size);
                if (pending_segments[segment.op_index] > 0) {
                    --pending_segments[segment.op_index];
                }
            } else {
                failed[segment.op_index] = 1;
            }
        }
    }

    for (size_t i = 0; i < count; ++i) {
        if (IsValidBatchOp(ops[i]) && pending_segments[i] == 0 && failed[i] == 0) {
            ops[i].result = 0;
        }
    }
    return 1;
}

namespace {
std::atomic<bool> g_ready{false};
std::atomic<bool> g_threads_started{false};
std::atomic<uintptr_t> g_active_module_base{0};
std::mutex g_init_mutex;
std::shared_mutex g_scene_lifetime_mutex;
codv::visibility::LayerRayCache g_layer_cache;
std::atomic<unsigned long long> g_query_count{0},g_query_us{0},g_cache_hits{0},g_cache_probes{0};
std::array<std::atomic<unsigned long long>,5> g_layer_hits{};
std::atomic<uint64_t> g_next_query_diagnostics{0};
std::thread g_heightfield_thread;
std::thread g_dynamic_rigid_thread;
std::thread g_scene_range_thread;
constexpr int kSceneIdDynamicLoad = 1;
constexpr int kSceneIdStaticCache = 4;

void JoinThread(std::thread& thread) {
    if (thread.joinable()) {
        thread.join();
    }
}

void DestroyScenesLocked() {
    std::unique_lock<std::shared_mutex> scene_lock(g_scene_lifetime_mutex);
    g_layer_cache.Clear();

    delete DynamicLoadScene;
    DynamicLoadScene = nullptr;

    delete StaticCacheScene;
    StaticCacheScene = nullptr;

    delete HeightFieldScene;
    HeightFieldScene = nullptr;

    delete DynamicRigidScene;
    DynamicRigidScene = nullptr;
}

void StopSceneThreadsLocked() {
    if (g_threads_started.exchange(false)) {
        PhysxRequestStopThreads(true);
        // 不再硬睡 300ms。join() 本来就是等线程真退出，睡多久都要等到同一时刻;
        // 而这段是在 SceneManager::mutex_ + g_init_mutex 两把锁里跑的，
        // 300ms 是纯加在 reader 线程停摆时间上的。后台线程的
        // InterruptibleSleep 已经按 50ms 分片检查停止标志，唤醒延迟本就 <=50ms。
        JoinThread(g_heightfield_thread);
        JoinThread(g_dynamic_rigid_thread);
        JoinThread(g_scene_range_thread);
    }

    PhysxJoinStaticCacheBuildThread();
}

struct SceneThreadReaper {
    ~SceneThreadReaper() {
        PhysxRequestStopThreads(true);
        if (g_heightfield_thread.joinable()) g_heightfield_thread.detach();
        if (g_dynamic_rigid_thread.joinable()) g_dynamic_rigid_thread.detach();
        if (g_scene_range_thread.joinable()) g_scene_range_thread.detach();
        PhysxDetachStaticCacheBuildThreadForExit();
    }
};
SceneThreadReaper g_scene_thread_reaper;

bool ScenesReadyUnlocked() {
    return DynamicLoadScene != nullptr
        && HeightFieldScene != nullptr
        && DynamicRigidScene != nullptr;
}

bool ScenesReady() {
    std::shared_lock<std::shared_mutex> scene_lock(g_scene_lifetime_mutex);
    return ScenesReadyUnlocked();
}

bool TryResolvePhysxPtrForBase(uintptr_t module_base, uintptr_t& resolved_ptr) {
    const uintptr_t probe_addr = module_base + static_cast<uintptr_t>(UE4::Offsets::Global::PhysxInstance);
    const uintptr_t physx_ptr = read<uintptr_t>(probe_addr);
    if (physx_ptr == 0) {
        return false;
    }

    const TArray<uint64_t> scenes = read<TArray<uint64_t>>(physx_ptr + 0x8);
    if (scenes.base == 0 || scenes.count < 1 || scenes.count > 100) {
        LOGW("[PhysX][Recognize] REJECT base=0x%lx off=0x%lx physx=0x%lx scenes.base=0x%lx count=%d "
             "(偏移可能随游戏版本失效,请对照 libUE4 校正 PhysxInstance/RigidActors)",
             static_cast<unsigned long>(module_base),
             static_cast<unsigned long>(UE4::Offsets::Global::PhysxInstance),
             static_cast<unsigned long>(physx_ptr),
             static_cast<unsigned long>(scenes.base),
             scenes.count);
        return false;
    }

    const uint64_t scene0 = read<uint64_t>(scenes.base);
    if (scene0 != 0) {
        const TArray<uint64_t> actors = read<TArray<uint64_t>>(scene0 + RigidActors);
        if (actors.count < 0 || actors.count > 50000) {
            LOGW("[PhysX][Recognize] REJECT physx=0x%lx scene0=0x%lx RigidActors(off=0x%x) count=%d "
                 "(actor 数异常,RigidActors 偏移可能过期)",
                 static_cast<unsigned long>(physx_ptr),
                 static_cast<unsigned long>(scene0),
                 static_cast<unsigned>(RigidActors),
                 actors.count);
            return false;
        }
    }

    resolved_ptr = physx_ptr;
    return true;
}

// 1 blocked / 0 clear / -1 unavailable, with optional diagnostic layer.
int TraceBlockingScene(const FVector& from,
                       const FVector& to,
                       bool include_dynamic_rigid,
                       bool nonblocking = false,int* out_layer = nullptr) {
    if (out_layer) *out_layer=0;
    // 计时与 g_query_*/g_cache_*/g_layer_hits 计数器只被下面 PhysxDiagnosticsEnabled()
    // 的日志块消费。诊断关着时(生产态)每条射线原来仍付 2 次 steady_clock::now 与多次
    // 跨三条线程共享 cache line 的 fetch_add;现在整段按 diag 跳过,诊断开时数值逐位相同。
    // Lookup/Raycast/Store 与返回值一行不动。
    const bool diag=PhysxDiagnosticsEnabled();
    const auto begin=diag ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
    std::shared_lock<std::shared_mutex> scene_lock(g_scene_lifetime_mutex, std::defer_lock);
    if (nonblocking) {
        if (!scene_lock.try_lock()) return -1;
    } else {
        scene_lock.lock();
    }
    // 这里只关心 using_cache。原来拉整个 PhysxCacheStatus = 5 次 acquire load +
    // 一次结构体返回, 而这条路径是每次 raycast 都走的热点。
    const bool use_static_cache = PhysxIsUsingCache() && StaticCacheScene != nullptr;

    if (!g_ready.load(std::memory_order_acquire) || !ScenesReadyUnlocked()) {
        return nonblocking ? -1 : 0;
    }

    auto* scene_range = use_static_cache ? StaticCacheScene : DynamicLoadScene;
    if (scene_range == nullptr || HeightFieldScene == nullptr ||
        (include_dynamic_rigid && DynamicRigidScene == nullptr)) {
        return nonblocking ? -1 : 0;
    }

    physx::PxVec3 origin{from.X, from.Y, from.Z};
    physx::PxVec3 target{to.X, to.Y, to.Z};
    if (!origin.isFinite() || !target.isFinite()) return -1;
    const auto key=codv::visibility::LayerRayCache::Key::From(
        {from.X,from.Y,from.Z,to.X,to.Y,to.Z});
    const auto now=Physics::DynamicNowMs();
    const auto epoch=g_layer_cache.Epoch();

    const auto hits = [&](auto* scene,size_t index,int layer,uint64_t generation,
                          uint64_t ttl) -> int {
        bool available = true;
        bool blocked=false;
        if (diag) g_cache_probes.fetch_add(1,std::memory_order_relaxed);
        if (g_layer_cache.Lookup(key,index,generation,now,ttl,epoch,blocked)) {
            if (diag) g_cache_hits.fetch_add(1,std::memory_order_relaxed);
            if (blocked && out_layer) *out_layer=layer;
            return blocked ? 1 : 0;
        }
        const auto hit = scene->Raycast(origin, target, 0.0f,
                                       nonblocking ? &available : nullptr);
        if (!available) return -1;
        // Bracket the ray by its layer generation. Publication during the ray
        // is safe, but its result must not be tagged with the newer snapshot.
        const uint64_t after=index==0 ? DynamicRigidScene->Generation() : index==1 ?
            PhysxGetHeightFieldGeneration() : ((PhysxGetStaticGeneration()<<1)|use_static_cache);
        blocked=hit.hit.geomID != RTC_INVALID_GEOMETRY_ID;
        if (after==generation) g_layer_cache.Store(key,index,generation,now,epoch,blocked);
        if (blocked && out_layer) *out_layer=layer;
        return blocked ? 1 : 0;
    };

    // 动态优先：移动门/箱/罩先给出结论，随后才查询地形与静态地图。
    // 解析技能体位于 SceneManager::QueryBlocked 的最前面，不进入 Embree。
    int layer=0;
    int result=include_dynamic_rigid ? hits(DynamicRigidScene,0,2,DynamicRigidScene->Generation(),25) : 0;
    if (result==1) layer=2;
    if (result==0) { result=hits(HeightFieldScene,1,3,PhysxGetHeightFieldGeneration(),1000);if (result==1) layer=3; }
    if (result==0) { result=hits(scene_range,2,4,(PhysxGetStaticGeneration()<<1)|use_static_cache,1000);if (result==1) layer=4; }
    if (diag) {
        if (result>=0) g_layer_hits[layer].fetch_add(1,std::memory_order_relaxed);
        g_query_count.fetch_add(1,std::memory_order_relaxed);
        g_query_us.fetch_add(std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now()-begin).count(),std::memory_order_relaxed);
        auto next=g_next_query_diagnostics.load(std::memory_order_relaxed);
        if (now>=next && g_next_query_diagnostics.compare_exchange_strong(next,now+1000)) {
            PhysxImportantLog("[PhysX][LOS] cumulative queries=%llu query_us=%llu cache_hits=%llu probes=%llu "
                "clear=%llu skill=%llu dynamic=%llu heightfield=%llu static=%llu",
                g_query_count.load(),g_query_us.load(),g_cache_hits.load(),g_cache_probes.load(),
                g_layer_hits[0].load(),g_layer_hits[1].load(),g_layer_hits[2].load(),g_layer_hits[3].load(),g_layer_hits[4].load());
        }
    }
    return result;
}

void StartLoadMapModelOnce() {
    std::unique_lock<std::shared_mutex> scene_lock(g_scene_lifetime_mutex);

    if (DynamicLoadScene == nullptr) {
        DynamicLoadScene = new Physics::VisibleScene<PrunerPayload, PrunerPayloadHash>(
            Physics::prunerPayloadExtractor,
            RTC_SCENE_FLAG_DYNAMIC,
            RTC_BUILD_QUALITY_LOW,
            PhysxSceneLayer::Static);
    }
    if (StaticCacheScene == nullptr) {
        StaticCacheScene = new Physics::VisibleScene<PrunerPayload, PrunerPayloadHash>(
            Physics::prunerPayloadExtractor,
            RTC_SCENE_FLAG_NONE,
            RTC_BUILD_QUALITY_MEDIUM,
            PhysxSceneLayer::Static);
    }
    if (HeightFieldScene == nullptr) {
        HeightFieldScene = new Physics::VisibleScene<uint64_t, Int64Hash>(
            Physics::int64Extractor,
            RTC_SCENE_FLAG_DYNAMIC,
            RTC_BUILD_QUALITY_LOW,
            PhysxSceneLayer::HeightField);
    }
    if (DynamicRigidScene == nullptr) {
        DynamicRigidScene = new Physics::DynamicInstanceScene();
    }

    if (!g_threads_started.exchange(true)) {
        PhysxRequestStopThreads(false);
        g_scene_range_thread = std::thread(VisibleCheck::UpdateSceneByRange);
        g_heightfield_thread = std::thread(VisibleCheck::UpdateDynamicHeightField);
        g_dynamic_rigid_thread = std::thread(VisibleCheck::UpdateDynamicRigid);
    }
}

}  // namespace

extern "C" int physx_init_with_driver(void* driver, int pid, unsigned long long module_base) {
    std::lock_guard<std::mutex> lock(g_init_mutex);
    if (driver == nullptr || pid <= 0 || module_base == 0) {
        return 0;
    }
    BaseRW* const typed_driver = reinterpret_cast<BaseRW*>(driver);
    const uintptr_t requested_base = static_cast<uintptr_t>(module_base);
    if (g_ready.load(std::memory_order_acquire) &&
        g_physx_driver.load(std::memory_order_acquire) == typed_driver &&
        GetTargetPid() == pid &&
        g_active_module_base.load(std::memory_order_acquire) == requested_base &&
        GetPhysxInstancePtr() != 0 &&
        ScenesReady()) {
        return 1;
    }
    g_ready.store(false);
    StopSceneThreadsLocked();
    DestroyScenesLocked();
    SetTargetPid(pid);
    g_physx_driver.store(typed_driver, std::memory_order_release);
    g_active_module_base.store(requested_base, std::memory_order_release);
    GameData.UE4 = requested_base;

    uintptr_t resolved_physx_ptr = 0;
    if (!TryResolvePhysxPtrForBase(GameData.UE4, resolved_physx_ptr)) {
        return 0;
    }
    SetPhysxInstancePtr(resolved_physx_ptr);
    GameData.PhysxInstancePtr = GetPhysxInstancePtr();
    if (GetPhysxInstancePtr() == 0) {
        return 0;
    }

    StartLoadMapModelOnce();
    const bool ok = ScenesReady();
    g_ready.store(ok);
    return ok ? 1 : 0;
}

extern "C" void physx_set_cache_mode(int mode) {
    PhysxSetCacheMode(mode);
}

extern "C" void physx_set_current_map_key(unsigned int map_key) {
    PhysxSetCurrentStaticMapKey(static_cast<uint32_t>(map_key));
}

extern "C" void physx_set_refresh_interval_ms(int interval_ms) {
    PhysxSetRefreshIntervalMs(interval_ms);
}

extern "C" void physx_set_diagnostics_enabled(int enabled) {
    PhysxSetDiagnosticsEnabled(enabled != 0);
}
extern "C" void physx_set_dynamic_interest(float x,float y,float z,float radius_cm) {
    PhysxSetDynamicInterest(x,y,z,radius_cm);
}
extern "C" void physx_wake_dynamic() { PhysxWakeDynamic(); }
extern "C" void physx_record_skill_hit() { g_layer_hits[1].fetch_add(1,std::memory_order_relaxed); }

extern "C" int physx_ready() {
    return (g_ready.load() && ScenesReady()) ? 1 : 0;
}

extern "C" unsigned long long physx_scene_generation() {
    return PhysxGetSceneGeneration();
}

extern "C" unsigned long long physx_static_generation() {
    return PhysxGetStaticGeneration();
}

extern "C" unsigned long long physx_heightfield_generation() {
    return PhysxGetHeightFieldGeneration();
}

extern "C" unsigned long long physx_dynamic_generation() {
    std::shared_lock<std::shared_mutex> lock(g_scene_lifetime_mutex,std::try_to_lock);
    return lock.owns_lock() && DynamicRigidScene ? DynamicRigidScene->Generation() : 0;
}

extern "C" int physx_trace_scene(float from_x,
                                 float from_y,
                                 float from_z,
                                 float to_x,
                                 float to_y,
                                 float to_z) {
    FVector from{from_x, from_y, from_z};
    FVector to{to_x, to_y, to_z};
    return TraceBlockingScene(from, to, true);
}

extern "C" int physx_try_trace_scene(float from_x, float from_y, float from_z,
                                     float to_x, float to_y, float to_z) {
    return TraceBlockingScene(FVector{from_x, from_y, from_z},
                              FVector{to_x, to_y, to_z}, true, true);
}
extern "C" int physx_trace_scene_ex(float from_x,float from_y,float from_z,
    float to_x,float to_y,float to_z,int nonblocking,int* layer) {
    return TraceBlockingScene(FVector{from_x,from_y,from_z},FVector{to_x,to_y,to_z},
                              true,nonblocking!=0,layer);
}

extern "C" int physx_collect_debug_lines(float center_x,
                                         float center_y,
                                         float center_z,
                                         float radius_cm,
                                         float* out_lines,
                                         int max_lines) {
    std::shared_lock<std::shared_mutex> scene_lock(g_scene_lifetime_mutex, std::try_to_lock);
    if (!scene_lock.owns_lock()) return 0;
    if (!g_ready.load(std::memory_order_acquire) || out_lines == nullptr || max_lines <= 0) {
        return 0;
    }
    auto* static_scene = GetActiveStaticScene();
    if (static_scene == nullptr) {
        return 0;
    }

    const float safe_radius = std::max(200.0f, radius_cm);
    const double radius_sq = static_cast<double>(safe_radius) * static_cast<double>(safe_radius);
    const FVector center{center_x, center_y, center_z};
    const int safe_max_lines = std::min(std::max(max_lines, 1), 60000);
    int written = 0;

    const auto append_line = [&](const physx::PxVec3& a, const physx::PxVec3& b, uint8_t scene_id) -> bool {
        if (written >= safe_max_lines) {
            return false;
        }
        const int base = written * 7;
        out_lines[base + 0] = a.x;
        out_lines[base + 1] = a.y;
        out_lines[base + 2] = a.z;
        out_lines[base + 3] = b.x;
        out_lines[base + 4] = b.y;
        out_lines[base + 5] = b.z;
        out_lines[base + 6] = static_cast<float>(scene_id);
        written += 1;
        return true;
    };

    const auto append_scene = [&](auto* scene, uint8_t scene_id) {
        if (scene == nullptr || written >= safe_max_lines) {
            return;
        }
        const auto meshes = scene->GetNearMesh(center, radius_sq);
        for (const auto& mesh : meshes) {
            if (mesh == nullptr || mesh->Vertices.empty() || mesh->Indices.size() < 3) {
                continue;
            }
            for (size_t i = 0; i + 2 < mesh->Indices.size(); i += 3) {
                const uint32_t i0 = mesh->Indices[i];
                const uint32_t i1 = mesh->Indices[i + 1];
                const uint32_t i2 = mesh->Indices[i + 2];
                if (i0 >= mesh->Vertices.size() || i1 >= mesh->Vertices.size() || i2 >= mesh->Vertices.size()) {
                    continue;
                }

                const physx::PxVec3& v0 = mesh->Vertices[i0];
                const physx::PxVec3& v1 = mesh->Vertices[i1];
                const physx::PxVec3& v2 = mesh->Vertices[i2];

                if (!append_line(v0, v1, scene_id)) return;
                if (!append_line(v1, v2, scene_id)) return;
                if (!append_line(v2, v0, scene_id)) return;
            }
        }
    };

    const uint8_t static_scene_id = PhysxIsUsingCache()
        ? static_cast<uint8_t>(kSceneIdStaticCache)
        : static_cast<uint8_t>(kSceneIdDynamicLoad);
    append_scene(static_scene, static_scene_id);
    append_scene(HeightFieldScene, 2);
    append_scene(DynamicRigidScene, 3);

    return written;
}

extern "C" void physx_shutdown() {
    std::lock_guard<std::mutex> lock(g_init_mutex);
    g_ready.store(false);
    StopSceneThreadsLocked();
    DestroyScenesLocked();
    SetPhysxInstancePtr(0);
    SetTargetPid(0);
    g_active_module_base.store(0, std::memory_order_release);
    g_physx_driver.store(nullptr, std::memory_order_release);
    GameData = {};
}
