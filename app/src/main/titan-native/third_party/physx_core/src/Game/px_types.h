#ifndef PX_TYPES_H
#define PX_TYPES_H
// === Auto-split from PhysX.h (2026-07-18). Behavior-identical slice.
// === Include ONLY via PhysX.h (ordered umbrella); depends on prior modules.
// === Includes, driver bridge, read primitives, TArray, POD types, cache POD, StaticCacheManager. Includes px_filter.h.


#include <cstdlib>
#include <cstring>
#include <cstddef>
#include <cmath>
#include <unistd.h>
#include <fcntl.h>
#include <initializer_list>
#include <dirent.h>
#include <atomic>
#include <mutex>
#include <shared_mutex>
#include <chrono>
#include <thread>
#include <functional>
#include <algorithm>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <cstdio>
#include <cerrno>
#include <cstdint>
#include <cstdarg>
#include <condition_variable>
#include <sys/stat.h>
#include <sys/resource.h>
#include <time.h>
#include "../Log.h"
#include "../util/struct.h"

using namespace std;
inline std::atomic<int> target_pid{0};
inline std::atomic<uint64_t> PhysxInstancePtr{0};
inline std::atomic<bool> PhysxStopThreads{false};
inline std::condition_variable PhysxDynamicWakeCondition;
inline std::atomic<uint32_t> PhysxCurrentStaticMapKey{0};
typedef unsigned long u64;
typedef unsigned int u32;
inline constexpr float PhysxLocalStaticRayTnearCm = 0.0f;

inline void PhysxImportantLog(const char* fmt, ...)
    __attribute__((format(printf, 1, 2)));

inline void PhysxImportantLog(const char* fmt, ...) {
#if defined(__ANDROID__)
    va_list ap;
    va_start(ap, fmt);
    __android_log_vprint(ANDROID_LOG_INFO, "PhysX", fmt, ap);
    va_end(ap);
#else
    (void)fmt;
#endif
}

// 自机位置/自机排除整条链已删。ZEN (sub_461654/4620FC) 没有自机过滤，
// 消费者 IsSelfDynamicActor / IsNearSelf2D 在之前那轮审计里已经删干净
// (它们会把玩家自保烟里的敌人一起剔出 BVH)，只剩生产端每 reader 帧
// 取一次 SceneManager::mutex_ + 4 次原子写喂给没人读的全局量。

extern "C" {
int physx_driver_read_memory(int pid, uintptr_t remote_va, void* buffer, size_t size);
}

struct PhysxDriverBatchReadOp {
    uintptr_t remote_va;
    uintptr_t local_va;
    size_t size;
    int result;
};

extern "C" int physx_driver_batch_read(int pid, PhysxDriverBatchReadOp* ops, size_t count);

inline int GetTargetPid() {
    return target_pid.load(std::memory_order_acquire);
}

inline void SetTargetPid(int pid) {
    target_pid.store(pid, std::memory_order_release);
}

inline uint64_t GetPhysxInstancePtr() {
    return PhysxInstancePtr.load(std::memory_order_acquire);
}

inline void SetPhysxInstancePtr(uint64_t ptr) {
    PhysxInstancePtr.store(ptr, std::memory_order_release);
}

inline bool PhysxShouldStopThreads() {
    return PhysxStopThreads.load(std::memory_order_acquire);
}

inline void PhysxRequestStopThreads(bool stop) {
    PhysxStopThreads.store(stop, std::memory_order_release);
    if (stop) PhysxDynamicWakeCondition.notify_all();
}

inline void PhysxSetCurrentStaticMapKey(uint32_t map_key) {
    PhysxCurrentStaticMapKey.store(map_key, std::memory_order_release);
}

inline uint32_t PhysxGetCurrentStaticMapKey() {
    return PhysxCurrentStaticMapKey.load(std::memory_order_acquire);
}

// IDA zenith_core DynamicRigidUpdater (sub_4620FC):
//   interval = LDAR dword_DA37FC (PhysXRefreshIntervalMs), default bytes = 0xFA = 250.
//   sleep_ns = interval_ms * 1_000_000; if interval < 1 skip sleep (0x4626D4).
// SceneRangeUpdater: fixed 500ms after work (0x461B28 MOV #0x1DCD6500).
// HeightFieldUpdater: fixed 1000ms after work (0x463040 MOV #0x3B9ACA00).
inline std::atomic<int>& PhysxRefreshIntervalMsRef() {
    static std::atomic<int> value{250};
    return value;
}

inline void PhysxSetRefreshIntervalMs(int interval_ms) {
    // Match ZEN: allow 1..1000; values <1 mean "no sleep" on DR path.
    PhysxRefreshIntervalMsRef().store(std::max(1, std::min(interval_ms, 1000)), std::memory_order_release);
}

inline int PhysxGetRefreshIntervalMs() {
    return PhysxRefreshIntervalMsRef().load(std::memory_order_acquire);
}

inline std::atomic<bool>& PhysxDiagnosticsEnabledRef() {
    static std::atomic<bool> value{false};
    return value;
}
inline void PhysxSetDiagnosticsEnabled(bool enabled) {
    PhysxDiagnosticsEnabledRef().store(enabled, std::memory_order_release);
}
inline bool PhysxDiagnosticsEnabled() {
    return PhysxDiagnosticsEnabledRef().load(std::memory_order_acquire);
}
inline std::atomic<unsigned long long>& PhysxDriverReadCountRef() {
    static std::atomic<unsigned long long> value{0};
    return value;
}
inline std::atomic<unsigned long long>& PhysxDriverReadBytesRef() {
    static std::atomic<unsigned long long> value{0};
    return value;
}
inline void PhysxRecordDriverRead(size_t bytes) {
    if (!PhysxDiagnosticsEnabled()) return;
    PhysxDriverReadCountRef().fetch_add(1, std::memory_order_relaxed);
    PhysxDriverReadBytesRef().fetch_add(static_cast<unsigned long long>(bytes), std::memory_order_relaxed);
}

// Count backend API attempts (including page-group fallbacks), not kernel
// ioctls: readv_physx may itself split/retry. TLS isolates each updater's cost.
struct PhysxReadMetrics {
    unsigned long long calls=0, requested_bytes=0, failures=0;
};
inline thread_local PhysxReadMetrics PhysxThreadReadMetrics;
inline std::atomic<unsigned long long> PhysxBackendReadCalls{0};
inline std::atomic<unsigned long long> PhysxBackendRequestedBytes{0};
inline std::atomic<unsigned long long> PhysxBackendReadFailures{0};
inline void PhysxRecordBackendAttempt(size_t bytes,bool success) {
    if (!PhysxDiagnosticsEnabled()) return;
    ++PhysxThreadReadMetrics.calls;
    PhysxThreadReadMetrics.requested_bytes+=bytes;
    PhysxThreadReadMetrics.failures+=!success;
    PhysxBackendReadCalls.fetch_add(1,std::memory_order_relaxed);
    PhysxBackendRequestedBytes.fetch_add(bytes,std::memory_order_relaxed);
    if (!success) PhysxBackendReadFailures.fetch_add(1,std::memory_order_relaxed);
}
inline uint64_t PhysxThreadCpuUs() {
    timespec t{};
    return clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0 ?
        uint64_t(t.tv_sec)*1000000+uint64_t(t.tv_nsec)/1000 : 0;
}

// 场景代际 —— fuzz_imgui_physx_real.elf 的 qword_180EB4D88（LDAR，四个场景构建
// 函数共用一个计数器）。上层的可见性缓存拿它做失效判据：BVH 一重建，缓存里所有
// "这条线没被挡" 立刻作废。只在真正 rtcCommitScene 时 ++（几何没变就不 commit，
// 也就不该废缓存）。0 保留给"从未提交过"，回绕跳过 —— 对方 CSINC 同款。
inline std::atomic<unsigned long long>& PhysxSceneGenerationRef() {
    static std::atomic<unsigned long long> value{0};
    return value;
}

inline void PhysxBumpSceneGeneration() {
    auto& ref = PhysxSceneGenerationRef();
    unsigned long long cur = ref.load(std::memory_order_relaxed);
    unsigned long long next;
    do {
        next = cur + 1;
        if (next <= 1) {
            next = 1;
        }
    } while (!ref.compare_exchange_weak(cur, next,
                                        std::memory_order_release,
                                        std::memory_order_relaxed));
}

inline unsigned long long PhysxGetSceneGeneration() {
    return PhysxSceneGenerationRef().load(std::memory_order_acquire);
}

// 分层代际：动态刚体移动时只作废动态结果，不让静态地图/高度场缓存跟着雪崩。
// 旧的 PhysxSceneGeneration 继续保留，作为兼容层的“任一场景变更”计数器。
inline std::atomic<unsigned long long>& PhysxStaticGenerationRef() {
    static std::atomic<unsigned long long> value{0};
    return value;
}
inline std::atomic<unsigned long long>& PhysxHeightFieldGenerationRef() {
    static std::atomic<unsigned long long> value{0};
    return value;
}
inline std::atomic<unsigned long long>& PhysxDynamicGenerationRef() {
    static std::atomic<unsigned long long> value{0};
    return value;
}
inline void PhysxBumpGeneration(std::atomic<unsigned long long>& ref) {
    auto cur = ref.load(std::memory_order_relaxed);
    unsigned long long next;
    do {
        next = cur + 1;
        if (next == 0) next = 1;
    } while (!ref.compare_exchange_weak(cur, next,
                                        std::memory_order_release,
                                        std::memory_order_relaxed));
    PhysxBumpSceneGeneration();
}
inline unsigned long long PhysxGetStaticGeneration() {
    return PhysxStaticGenerationRef().load(std::memory_order_acquire);
}
inline unsigned long long PhysxGetHeightFieldGeneration() {
    return PhysxHeightFieldGenerationRef().load(std::memory_order_acquire);
}
inline unsigned long long PhysxGetDynamicGeneration() {
    return PhysxDynamicGenerationRef().load(std::memory_order_acquire);
}

enum class PhysxSceneLayer : uint8_t {
    Static = 0,
    HeightField = 1,
    DynamicRigid = 2,
};

inline void PhysxBumpLayerGeneration(PhysxSceneLayer layer) {
    switch (layer) {
        case PhysxSceneLayer::Static:
            PhysxBumpGeneration(PhysxStaticGenerationRef());
            break;
        case PhysxSceneLayer::HeightField:
            PhysxBumpGeneration(PhysxHeightFieldGenerationRef());
            break;
        case PhysxSceneLayer::DynamicRigid:
            PhysxBumpGeneration(PhysxDynamicGenerationRef());
            break;
    }
}

struct DynamicRigidUpdateStats {
    uint32_t candidates = 0;
    uint32_t retained = 0;
    uint32_t rejected_geometry = 0;
    uint32_t rejected_filter = 0;
    uint32_t added = 0;
    uint32_t removed = 0;
    uint32_t mesh_rebuilds = 0;
    uint32_t transform_updates = 0;
    uint32_t rejected_bounds = 0;
    uint32_t rejected_distance = 0;
    uint32_t read_failures = 0;
    uint32_t cache_hits = 0;
    bool full_scan = true;

    bool HasChanges() const {
        return added != 0 || removed != 0 || mesh_rebuilds != 0 || transform_updates != 0;
    }
};

struct PhysxDynamicInterest {
    float x = 0, y = 0, z = 0;
    float radius = 500000.f; // Unknown consumer range must not drop blockers.
};
inline std::mutex PhysxDynamicInterestMutex;
inline PhysxDynamicInterest PhysxDynamicInterestValue;
inline std::mutex PhysxDynamicWakeMutex;
inline std::atomic<uint64_t> PhysxDynamicWakeGeneration{0};
inline void PhysxWakeDynamic() {
    PhysxDynamicWakeGeneration.fetch_add(1, std::memory_order_release);
    PhysxDynamicWakeCondition.notify_all();
}
inline PhysxDynamicInterest PhysxGetDynamicInterest() {
    std::lock_guard<std::mutex> lock(PhysxDynamicInterestMutex);
    return PhysxDynamicInterestValue;
}
inline void PhysxSetDynamicInterest(float x, float y, float z, float radius) {
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) ||
        !std::isfinite(radius) || radius <= 0) return;
    std::lock_guard<std::mutex> lock(PhysxDynamicInterestMutex);
    const auto old = PhysxDynamicInterestValue;
    PhysxDynamicInterestValue = {x, y, z, std::min(radius, 500000.f)};
    const float dx = old.x-x, dy = old.y-y, dz = old.z-z;
    if (dx*dx + dy*dy + dz*dz > 1000000.f || radius > old.radius + 1000.f)
        PhysxWakeDynamic();
}

// Fixed scene-thread periods from IDA (not user-configurable in ZEN).
// 两档,不是一档 —— capstone 逐指令确认(runtime_core_primary.raw, off = VA-0x410000000):
//   SceneByRange  0x41046185c `cbz x28` → 0x410461b48 mov #0x6500/movk #0x1DCD  = 500ms
//                 场景指针非空(有几何可抽)时落到 0x4104617dc #0xE400/#0x540B/#2 = 10s
//   HeightField   0x410462da8 `cbz x21` → 0x410463060 #0xCA00/#0x3B9A          = 1s
//                 非空路径 0x410462d20 #0xD600/#0x7E11/#3                       = 15s
// 也就是说"这一拍真抽到东西了"才是慢档:静态几何一张图基本不变,10s/15s 复查足够;
// 500ms/1s 只是没场景时的空转重试。Titan 之前把空转档当成唯一档 = 稳态下 20 倍频地
// 重扫全图静态 shape + 批量跨进程读,全压在 reader 用的同一条驱动通道上。
inline constexpr int kZenSceneRangeIdleMs = 500;
inline constexpr int kZenSceneRangeSteadyMs = 10000;
inline constexpr int kZenHeightFieldIdleMs = 1000;
inline constexpr int kZenHeightFieldSteadyMs = 15000;

// 实时 PhysX 抽取线程降到后台优先级(nice 19)：必须让位给渲染线程与用户态系统陀螺线程。
// 系统陀螺驱动(Dev/Hook/KMA)下悬浮窗进程 CPU 紧张，不降级会让抽取的跨进程读抢占
// 渲染线程 → 拖视野逐帧卡；内核陀螺(TWT/天堂)把陀螺放内核、进程有富余 CPU 所以原本不卡。
// 用 nice 19 而非 SCHED_IDLE：极端满载下抽取仍能间歇推进，几何不会完全停更。
inline void PhysxSetBackgroundThreadPriority() {
    setpriority(PRIO_PROCESS, static_cast<int>(gettid()), 19);
}

inline std::mutex& PhysxStaticCacheBuildThreadMutex() {
    static auto* mutex = new std::mutex();
    return *mutex;
}

inline std::thread& PhysxStaticCacheBuildThread() {
    static auto* thread = new std::thread();
    return *thread;
}

inline bool PhysxStartStaticCacheBuildThread(std::thread worker) {
    std::lock_guard<std::mutex> guard(PhysxStaticCacheBuildThreadMutex());
    std::thread& current = PhysxStaticCacheBuildThread();
    if (current.joinable()) {
        return false;
    }
    current = std::move(worker);
    return true;
}

inline void PhysxJoinStaticCacheBuildThread() {
    std::thread worker;
    {
        std::lock_guard<std::mutex> guard(PhysxStaticCacheBuildThreadMutex());
        std::thread& current = PhysxStaticCacheBuildThread();
        if (current.joinable()) {
            worker = std::move(current);
        }
    }
    if (worker.joinable()) {
        worker.join();
    }
}

inline void PhysxDetachStaticCacheBuildThreadForExit() {
    std::lock_guard<std::mutex> guard(PhysxStaticCacheBuildThreadMutex());
    std::thread& current = PhysxStaticCacheBuildThread();
    if (current.joinable()) {
        current.detach();
    }
}

struct PhysxBatchReadRequest {
    uintptr_t remote_va;
    void* local_va;
    size_t size;
};

inline void BatchReadProcessMemory(const std::vector<PhysxBatchReadRequest>& requests) {
    if (requests.empty()) {
        return;
    }

    const int pid = GetTargetPid();
    if (pid <= 0) {
        return;
    }

    // ops 原来每次调用现建现毁。三条 PhysX 更新线程按各自节拍反复进来, 每次
    // 都要为上千个 op 申请一块新内存再还回去 —— 和渲染/reader 线程抢同一个
    // allocator。改成线程本地复用: clear() 保容量, 稳态下零堆操作。
    // (每线程一份, 本函数不递归也不重入。)
    static thread_local std::vector<PhysxDriverBatchReadOp> ops;
    ops.clear();
    ops.reserve(requests.size());
    for (const auto& request : requests) {
        if (request.remote_va == 0 || request.local_va == nullptr || request.size == 0) {
            continue;
        }
        ops.push_back(PhysxDriverBatchReadOp{
            request.remote_va,
            reinterpret_cast<uintptr_t>(request.local_va),
            request.size,
            -1
        });
    }

    if (ops.empty()) {
        return;
    }

    if (physx_driver_batch_read(pid, ops.data(), ops.size()) == 1) {
        // 批量调用本身成功：只对失败的单项(op.result != 0)补读，绝不整批重读。
        // 场景 actor 指针经常瞬时失效(进出场)，只要一个失败就整批逐个重读 =
        // 失败放大：大批量下一个坏指针→上千次冗余单读调用，每周期都触发，
        // 慢读驱动(Dev/Hook/KMA)单读更贵 → 直接拖垮渲染。这是卡顿主导成本之一。
        for (const auto& op : ops) {
            if (op.result != 0) {
                physx_driver_read_memory(pid,
                                         op.remote_va,
                                         reinterpret_cast<void*>(op.local_va),
                                         op.size);
            }
        }
        return;
    }

    // 批量调用整体失败(驱动不支持/出错)：才回退到逐项单读。
    for (const auto& request : requests) {
        if (request.remote_va == 0 || request.local_va == nullptr || request.size == 0) {
            continue;
        }
        physx_driver_read_memory(pid, request.remote_va, request.local_va, request.size);
    }
}

template <typename T>
inline void BatchReadFixedObjects(const std::vector<uint64_t>& addresses, std::vector<T>* out) {
    if (out == nullptr) {
        return;
    }
    out->assign(addresses.size(), T{});
    // 同上: 按 T 各一份线程本地缓冲, 复用容量。
    static thread_local std::vector<PhysxBatchReadRequest> requests;
    requests.clear();
    requests.reserve(addresses.size());
    for (size_t i = 0; i < addresses.size(); ++i) {
        if (addresses[i] == 0) {
            continue;
        }
        requests.push_back(PhysxBatchReadRequest{
            addresses[i],
            &(*out)[i],
            sizeof(T)
        });
    }
    BatchReadProcessMemory(requests);
}

struct PhysxActorScanView {
    char pad0[0x8]{};
    uint16_t actor_type{};
    char pad1[0x28 - 0x8 - sizeof(uint16_t)]{};
    uint64_t shape_ptr{};       // 0x28: NpShapeManager mShapes.mPtrs (single shape ptr, or array base when count>1)
    uint16_t shape_count{};      // 0x30: NpShapeManager mShapes.mCount (reference reads this u16 verbatim)
    char pad2[6]{};
};

static_assert(offsetof(PhysxActorScanView, actor_type) == 0x8);
static_assert(offsetof(PhysxActorScanView, shape_ptr) == 0x28);
static_assert(offsetof(PhysxActorScanView, shape_count) == 0x30);

/* kernel内存读写 — 按页拆分，防止跨页读到错误物理内存 */
inline void GetAddress(unsigned long off, void *buffer, int size) /* 读 */
{
    if (buffer == nullptr || size <= 0) {
        return;
    }
    memset(buffer, 0, static_cast<size_t>(size));
    const int pid = GetTargetPid();
    if (off == 0 || pid <= 0) {
        return;
    }
    if (physx_driver_read_memory(
            pid,
            static_cast<uintptr_t>(off),
            buffer,
            static_cast<size_t>(size)) != 1) {
        memset(buffer, 0, static_cast<size_t>(size));
    }
}

template <class T>
inline T read(uintptr_t P_addr) /* 取值 */
{
    T value;
    GetAddress(P_addr, &value, sizeof(T));
    return value;
}

template <typename T>
struct TArray
{
    uintptr_t base;
    int32_t count;
    int32_t max;

    std::vector<T> ToVec() const
    {
        if (!IsValid())
        {
            return {};
        }
        std::vector<T> vec{};
        vec.resize(static_cast<size_t>(count));
        iovec l_iov{&vec[0], static_cast<size_t>(count) * sizeof(T)};
        iovec r_iov{reinterpret_cast<void*>(base), static_cast<size_t>(count) * sizeof(T)};
        return vec;
    }

    T operator[](size_t u) const
    {
        return read<T>(base + u * sizeof(T));
    }

    bool IsValid() const
    {
        return base && count > 0 && count <= max && max > 0;
    }
};


#include <set>        // std::set
#include <numeric>    // std::accumulate
#include <sstream>    // std::ostringstream
#include <array>
#include <unordered_set>
#include "foundation/PxTransform.h"
#include "foundation/PxVec3.h"
#include "foundation/PxVec4.h"
#include "px_filter.h"   // UE4 FilterData decode layer (px_filter::IsLineOfSightOccluder)

#ifndef OffsetPhysxInstancePtr
#define OffsetPhysxInstancePtr 0xB85B468  // CODV 1.25.0 UEDump3r
#endif
#define SQManager 0x2430
#define RigidActors 0x25E8


enum class PxGeometryType : int32_t
{
    eSPHERE        = 0, // 球体
    ePLANE         = 1, // 平面
    eCAPSULE       = 2, // 胶囊体（圆柱 + 半球两端）
    eBOX           = 3, // 盒子（立方体或矩形体）
    eCONVEXMESH    = 4, // 凸包网格（凸面多边形网格）
    eTRIANGLEMESH  = 5, // 三角形网格（可凹多边形，常用于静态物体）
    eHEIGHTFIELD   = 6, // 高度图（用于地形碰撞）
    eGEOMETRY_COUNT, //!< internal use only!
    eINVALID = -1	 //!< internal use only!
};

struct FIntVector2D {
    int X, Y;
};

struct FilterDataT
{
    uint32_t word0;
    uint32_t word1;
    uint32_t word2;
    uint32_t word3;
};

struct PrunerPayload
{
    uint64_t Shape;
    uint64_t Actor;
    bool operator==(const PrunerPayload& other) const {
        return Shape == other.Shape && Actor == other.Actor;
    }
    bool operator<(const PrunerPayload& other) const {
        return std::tie(Shape, Actor) < std::tie(other.Shape, other.Actor);
    }
};

struct PrunerPayloadHash {
    size_t operator()(const PrunerPayload& p) const {
        return std::hash<uint64_t>()(p.Shape) ^ (std::hash<uint64_t>()(p.Actor) << 1);
    }
};

struct Int64Hash {
    size_t operator()(const uint64_t& p) const {
        return std::hash<uint64_t>()(p);
    }
};

struct TriangleMeshData
{
    std::vector<physx::PxVec3> Vertices{};
    std::vector<uint32_t> Indices{};
    uint8_t Flags{};
    FilterDataT QueryFilterData{};
    FilterDataT SimulationFilterData{};
    PrunerPayload UniqueKey1;
    uint64_t UniqueKey2;
    PrunerPayload UniqueKey3;
    PxGeometryType Type{};
    physx::PxTransform Transform;
};
enum class PhysxCacheMode : int32_t {
    Off = 0,
    ReadOnly = 1,
    ReadWrite = 2,
    ReadOnlyMixedDynamic = 3,
};

struct PhysxCacheStatus {
    uint64_t map_sig = 0;
    bool has_cache = false;
    bool using_cache = false;
    bool building = false;
    float progress = 0.0f;
};

#pragma pack(push, 1)
struct PhysxCacheHeaderV1 {
    uint32_t magic = 0x43535850;  // "PXSC"
    uint32_t version = 1;
    uint64_t map_sig = 0;
    uint32_t mesh_count = 0;
};

struct PhysxCacheMeshRecordV1 {
    uint64_t unique_shape = 0;
    uint64_t unique_actor = 0;
    uint64_t unique2 = 0;
    uint32_t geom_type = 0;
    float tx = 0;
    float ty = 0;
    float tz = 0;
    float qx = 0;
    float qy = 0;
    float qz = 0;
    float qw = 1;
    uint32_t vertex_count = 0;
    uint32_t index_count = 0;
    uint64_t data_offset = 0;
};

// Neutral fallback map produced by tools/fuzz_model_extract.py. This is a
// transport-only geometry format: each mesh record is followed immediately by
// vertex_count PxVec3 values and index_count uint32 triangle indices.
struct WbcMapHeaderV1 {
    char magic[8];          // "WBCMAP01"
    uint32_t version;
    uint32_t map_key;
    uint64_t mesh_count;
    uint64_t vertex_count;
    uint64_t index_count;
};

struct WbcMapMeshHeaderV1 {
    uint64_t vertex_count;
    uint64_t index_count;
};

// Uncompressed indexed container for distributing all neutral map files as a
// single artifact. Payload bytes are complete WBCMAP01 files; no geometry is
// rewritten, so selecting an entry is behavior-identical to opening the old
// glevel_<map_key>.wbcmap path.
struct WbcMapBundleHeaderV1 {
    char magic[8];          // "WBCPAK1\0"
    uint32_t version;
    uint32_t entry_size;
    uint32_t entry_count;
    uint32_t reserved;
    uint64_t index_offset;
    uint64_t data_offset;
    uint64_t file_size;
};

struct WbcMapBundleEntryV1 {
    uint32_t map_key;
    uint32_t reserved;
    uint64_t data_offset;
    uint64_t data_size;
    uint64_t fnv1a64;
};
#pragma pack(pop)

static_assert(sizeof(WbcMapHeaderV1) == 40, "WBCMAP01 header layout changed");
static_assert(sizeof(WbcMapBundleHeaderV1) == 48, "WBCPAK1 header layout changed");
static_assert(sizeof(WbcMapBundleEntryV1) == 32, "WBCPAK1 entry layout changed");

inline uint64_t Fnv1a64(const uint8_t* data, size_t len) {
    constexpr uint64_t kOffset = 1469598103934665603ull;
    constexpr uint64_t kPrime = 1099511628211ull;
    uint64_t hash = kOffset;
    for (size_t i = 0; i < len; ++i) {
        hash ^= static_cast<uint64_t>(data[i]);
        hash *= kPrime;
    }
    return hash;
}

inline uint64_t Fnv1a64Update(uint64_t hash, const void* data, size_t len) {
    constexpr uint64_t kPrime = 1099511628211ull;
    const auto* bytes = static_cast<const uint8_t*>(data);
    for (size_t i = 0; i < len; ++i) {
        hash ^= static_cast<uint64_t>(bytes[i]);
        hash *= kPrime;
    }
    return hash;
}

inline uint64_t Fnv1a64Words(const std::vector<uint64_t>& words) {
    uint64_t hash = 1469598103934665603ull;
    constexpr uint64_t kPrime = 1099511628211ull;
    for (const uint64_t w : words) {
        uint64_t v = w;
        for (int i = 0; i < 8; ++i) {
            hash ^= static_cast<uint8_t>(v & 0xFFu);
            hash *= kPrime;
            v >>= 8u;
        }
    }
    return hash;
}

template <typename T>
inline void ClearAndReleaseVector(std::vector<T>& values) {
    std::vector<T>().swap(values);
}

inline bool EnsureDirRecursive(const std::string& dir) {
    if (dir.empty()) {
        return false;
    }
    std::string current;
    current.reserve(dir.size());
    for (size_t i = 0; i < dir.size(); ++i) {
        const char ch = dir[i];
        current.push_back(ch);
        if (ch != '/') {
            continue;
        }
        if (current.size() <= 1) {
            continue;
        }
        if (::mkdir(current.c_str(), 0755) != 0 && errno != EEXIST) {
            return false;
        }
    }
    if (::mkdir(current.c_str(), 0755) != 0 && errno != EEXIST) {
        return false;
    }
    return true;
}

inline bool FileExists(const std::string& path) {
    struct stat st{};
    return ::stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

class StaticCacheManager {
public:
    StaticCacheManager() = default;

    void SetRoot(const char* root) {
        std::lock_guard<std::mutex> lock(mu_);
        if (root != nullptr && root[0] != '\0') {
            root_ = root;
        }
    }

    std::string GetRoot() const {
        std::lock_guard<std::mutex> lock(mu_);
        return root_;
    }

    void SetMode(int mode) {
        const int clamped = std::max(0, std::min(mode, 3));
        mode_.store(static_cast<PhysxCacheMode>(clamped), std::memory_order_release);
    }

    PhysxCacheMode GetMode() const {
        return mode_.load(std::memory_order_acquire);
    }

    void UpdateStatus(const PhysxCacheStatus& s) {
        map_sig_.store(s.map_sig, std::memory_order_release);
        has_cache_.store(s.has_cache, std::memory_order_release);
        using_cache_.store(s.using_cache, std::memory_order_release);
        building_.store(s.building, std::memory_order_release);
        progress_.store(s.progress, std::memory_order_release);
    }

    PhysxCacheStatus GetStatus() const {
        PhysxCacheStatus s{};
        s.map_sig = map_sig_.load(std::memory_order_acquire);
        s.has_cache = has_cache_.load(std::memory_order_acquire);
        s.using_cache = using_cache_.load(std::memory_order_acquire);
        s.building = building_.load(std::memory_order_acquire);
        s.progress = progress_.load(std::memory_order_acquire);
        return s;
    }

    // 只要 using_cache 的路径别拉整个 status: TraceBlockingScene 每条 raycast
    // 都问一次(自瞄一帧最多 16 次 + ESP 每人 2 次), 而它只看这一个 bool。
    bool IsUsingCache() const {
        return using_cache_.load(std::memory_order_acquire);
    }

    // A local map model is an optimization, never a prerequisite.  When the
    // file is missing or rejected, the live scene threads remain authoritative
    // and DynamicRigid must stay active.
    void MarkLiveFallback(uint64_t map_sig, bool has_cache_file = false) {
        map_sig_.store(map_sig, std::memory_order_release);
        has_cache_.store(has_cache_file, std::memory_order_release);
        using_cache_.store(false, std::memory_order_release);
        building_.store(false, std::memory_order_release);
        progress_.store(0.0f, std::memory_order_release);
    }

    bool TryBeginBuild(uint64_t map_sig) {
        bool expected = false;
        if (!building_.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
            return false;
        }
        progress_.store(0.0f, std::memory_order_release);
        map_sig_.store(map_sig, std::memory_order_release);
        return true;
    }

    void FinishBuild(bool success, bool has_cache_file, bool using_cache_now) {
        building_.store(false, std::memory_order_release);
        has_cache_.store(has_cache_file, std::memory_order_release);
        using_cache_.store(using_cache_now && success, std::memory_order_release);
        progress_.store(success ? 1.0f : 0.0f, std::memory_order_release);
    }

    void SetProgress(float v) {
        if (v < 0.0f) {
            v = 0.0f;
        } else if (v > 1.0f) {
            v = 1.0f;
        }
        progress_.store(v, std::memory_order_release);
    }

    std::string BuildPathForSig(uint64_t map_sig) const {
        char name[64]{};
        std::snprintf(name, sizeof(name), "%016llx.pxsc", static_cast<unsigned long long>(map_sig));
        const std::string root = GetRoot();
        if (root.empty() || root.back() == '/') {
            return root + name;
        }
        return root + "/" + name;
    }

    bool EnsureRootExists() const {
        return EnsureDirRecursive(GetRoot());
    }

private:
    mutable std::mutex mu_{};
    std::string root_ = "/data/adb/.sfcfg/physx_cache/codv/v1/";
    std::atomic<PhysxCacheMode> mode_{PhysxCacheMode::Off};
    std::atomic<uint64_t> map_sig_{0};
    std::atomic<bool> has_cache_{false};
    std::atomic<bool> using_cache_{false};
    std::atomic<bool> building_{false};
    std::atomic<float> progress_{0.0f};
};

inline StaticCacheManager& GetStaticCacheManager() {
    static StaticCacheManager manager;
    return manager;
}

inline void PhysxSetCacheRoot(const char* root) {
    GetStaticCacheManager().SetRoot(root);
}

inline void PhysxSetCacheMode(int mode) {
    GetStaticCacheManager().SetMode(mode);
}

inline PhysxCacheStatus PhysxGetCacheStatus() {
    return GetStaticCacheManager().GetStatus();
}

inline bool PhysxIsUsingCache() {
    return GetStaticCacheManager().IsUsingCache();
}

inline bool PhysxUseLocalStaticModelOnly() {
    return false;
}

inline bool PhysxUseLocalStaticMixedDynamic() {
    return false;
}

inline bool PhysxUseLocalStaticModel() {
    return PhysxIsUsingCache();
}


#endif // PX_TYPES_H
