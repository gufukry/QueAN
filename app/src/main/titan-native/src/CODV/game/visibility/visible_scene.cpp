#include "visible_scene.h"

#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdint>
#include <cstdio>
#ifdef __ANDROID__
#include <pthread.h>
#endif

#include "dynamic_occluder.h"
#include "../physx_bridge/PhysxBridge.h"
#include "../ue4/UE4Offsets.h"

namespace codv::visibility {

namespace {
constexpr float kMaxTraceDistanceSq = 2.5e11f;
constexpr uint64_t kInitRetryDelayMs = 500;

} // namespace

SceneManager& SceneManager::Instance()
{
    static SceneManager inst;
    return inst;
}

bool SceneManager::Initialize(BaseRW* drv, int pid, uintptr_t lib_ue4)
{
    if (!drv || pid <= 0 || !UE4::Offsets::Address::IsValid(lib_ue4)) {
        RequestShutdown();
        return false;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (stopping_) return false;
    if (requested_driver_ == drv && requested_pid_ == pid && requested_base_ == lib_ue4) {
        return backend_ready_.load(std::memory_order_acquire);
    }
    if (!worker_.joinable()) {
        worker_ = std::thread(&SceneManager::WorkerLoop, this);
    }
    backend_ready_.store(false, std::memory_order_release);
    requested_driver_ = drv;
    requested_pid_ = pid;
    requested_base_ = lib_ue4;
    ++request_generation_;
    initialized_.store(true, std::memory_order_release);
    wake_.notify_one();
    return false;
}

void SceneManager::RequestShutdown()
{
    std::lock_guard<std::mutex> lock(mutex_);
    initialized_.store(false, std::memory_order_release);
    backend_ready_.store(false, std::memory_order_release);
    if (requested_driver_ == nullptr) return;
    requested_driver_ = nullptr;
    requested_pid_ = 0;
    requested_base_ = 0;
    ++request_generation_;
    last_refresh_interval_ms_.store(-1, std::memory_order_release);
    last_diagnostics_enabled_.store(-1, std::memory_order_release);
    wake_.notify_one();
}

void SceneManager::WorkerLoop()
{
#ifdef __ANDROID__
    pthread_setname_np(pthread_self(), "TitanPhysxInit");
#endif
    std::unique_lock<std::mutex> lock(mutex_);
    uint64_t handled = 0;
    bool retry = false;
    while (!stopping_) {
        const auto changed = [&] { return stopping_ || request_generation_ != handled; };
        if (retry) {
            wake_.wait_for(lock, std::chrono::milliseconds(kInitRetryDelayMs), changed);
        } else {
            wake_.wait(lock, changed);
        }
        if (stopping_) break;
        const uint64_t generation = request_generation_;
        BaseRW* const drv = requested_driver_;
        const int pid = requested_pid_;
        const uintptr_t base = requested_base_;
        lock.unlock();

        const auto begin = std::chrono::steady_clock::now();
        bool ready = false;
        if (drv) {
            physx_set_cache_mode(3);
            ready = physx_init_with_driver(drv, pid, base) == 1 && physx_ready() == 1;
        } else {
            physx_shutdown();
        }
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - begin).count();
        // Startup/transition evidence, not a per-frame log.
        if (!retry || ready) {
            std::fprintf(stderr, "[WBC-PhysX] worker generation=%llu pid=%d ready=%d elapsed_ms=%lld\n",
                         static_cast<unsigned long long>(generation), pid, ready,
                         static_cast<long long>(elapsed));
        }
        lock.lock();
        handled = generation;
        retry = drv != nullptr && !ready;
        // A disable or target switch may have arrived while the build ran.
        // Never publish an obsolete context as ready.
        if (!stopping_ && generation == request_generation_) {
            backend_ready_.store(ready, std::memory_order_release);
        }
    }
    lock.unlock();
    physx_shutdown();
}

void SceneManager::Shutdown()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = true;
        initialized_.store(false, std::memory_order_release);
        backend_ready_.store(false, std::memory_order_release);
        wake_.notify_one();
    }
    if (worker_.joinable()) worker_.join();
    std::lock_guard<std::mutex> lock(mutex_);
    requested_driver_ = nullptr;
    requested_pid_ = 0;
    requested_base_ = 0;
    request_generation_ = 0;
    last_refresh_interval_ms_.store(-1, std::memory_order_release);
    last_diagnostics_enabled_.store(-1, std::memory_order_release);
    stopping_ = false;
}

SceneManager::~SceneManager() { Shutdown(); }

bool SceneManager::IsReady() const
{
    return initialized_.load(std::memory_order_acquire) &&
           backend_ready_.load(std::memory_order_acquire);
}

bool SceneManager::IsInitialized() const
{
    return initialized_.load(std::memory_order_acquire);
}

bool SceneManager::IsFiniteVec(const Vector3& v)
{
    return ::isfinite(v.x) && ::isfinite(v.y) && ::isfinite(v.z);
}

void SceneManager::SetRefreshIntervalMs(int interval_ms) const
{
    // 完全不用锁:去重判据是原子的,physx_set_refresh_interval_ms 本身也只是一次
    // 原子 store(px_types.h PhysxRefreshIntervalMsRef)。原来为了比一个 int 就去抢
    // 那把 Shutdown 会持有跨线程 join 的 mutex_,而这函数每个 reader 拍调一次、
    // 值一整局都不变。exchange 保证同值只会真正下发一次。
    const int previous = last_refresh_interval_ms_.exchange(interval_ms, std::memory_order_acq_rel);
    if (previous == interval_ms) {
        return;
    }
    physx_set_refresh_interval_ms(interval_ms);
}

void SceneManager::SetDiagnosticsEnabled(bool enabled) const
{
    const int next = enabled ? 1 : 0;
    if (last_diagnostics_enabled_.exchange(next, std::memory_order_acq_rel) == next) {
        return;
    }
    physx_set_diagnostics_enabled(next);
}

// Shared dynamic-first, nonblocking query for ESP/aim/anti-flash. The optional
// layer is diagnostic only; unavailable is distinct from an authoritative clear.
bool SceneManager::QueryBlocked(const Vector3& origin, const Vector3& target,
                                bool* out_blocked, bool wait_for_scene,OcclusionLayer* out_layer) const
{
    (void)wait_for_scene;
    if (out_layer) *out_layer=OcclusionLayer::Clear;
    if (out_blocked) {
        *out_blocked = false;
    }

    const bool ready = initialized_.load(std::memory_order_acquire) &&
                       backend_ready_.load(std::memory_order_acquire);
    const Vector3 delta = target - origin;
    const float dist_sq = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
    if (!ready ||
        !IsFiniteVec(origin) ||
        !IsFiniteVec(target) ||
        !(dist_sq > 1.0e-12f) ||
        dist_sq > kMaxTraceDistanceSq) {
        return false;
    }

    // 技能解析体是动态优先层。它只读已发布快照，不会等待 Embree commit；
    // 命中后无需再消耗 DynamicRigid/HeightField/静态三次射线。
    if (DynamicOccluders::Instance().BlocksSegment(origin, target)) {
        if (out_layer) *out_layer=OcclusionLayer::Skill;
        physx_record_skill_hit();
        if (out_blocked) {
            *out_blocked = true;
        }
        return true;
    }

    int layer=0;
    const int blocked = physx_trace_scene_ex(
        origin.x, origin.y, origin.z,
        target.x, target.y, target.z,1,&layer);
    if (blocked < 0) {
        return false; // Unavailable is not a successful clear ray.
    }

    if (out_blocked) {
        *out_blocked = blocked == 1;
    }
    if (out_layer) *out_layer=static_cast<OcclusionLayer>(layer);
    return true;
}

} // namespace codv::visibility
