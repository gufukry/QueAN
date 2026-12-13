#pragma once

#include "../../utils/game_math.h"
#include "../../memory/base_rw.h"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>

namespace codv::visibility {
enum class OcclusionLayer : uint8_t { Clear=0,Skill=1,DynamicRigid=2,HeightField=3,Static=4 };

class SceneManager {
public:
    static SceneManager& Instance();

    bool Initialize(BaseRW* drv, int pid, uintptr_t lib_ue4);
    // Runtime config changes enqueue teardown; only final Shutdown joins.
    void RequestShutdown();
    void Shutdown();
    bool IsReady() const;
    bool IsInitialized() const;
    void SetRefreshIntervalMs(int interval_ms) const;
    void SetDiagnosticsEnabled(bool enabled) const;

    // Unified dynamic-first entry for ESP, aim and anti-flash. Physical layers
    // cache independently in the bridge; busy/unavailable is never cached clear.
    // wait_for_scene is retained for source compatibility; no consumer waits
    // for a scene commit. Optional hit layer is internal diagnostics, not UI.
    bool QueryBlocked(const Vector3& origin, const Vector3& target, bool* out_blocked,
                      bool wait_for_scene = true,OcclusionLayer* out_layer=nullptr) const;

private:
    SceneManager() = default;
    ~SceneManager();
    void WorkerLoop();

    static bool IsFiniteVec(const Vector3& v);

    // mutex_ protects only the latest request, never a build, ioctl or join.
    // The runtime must join this worker before releasing its BaseRW.
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::thread worker_;
    bool stopping_ = false;
    uint64_t request_generation_ = 0;
    BaseRW* requested_driver_ = nullptr;
    int requested_pid_ = 0;
    uintptr_t requested_base_ = 0;
    std::atomic<bool> initialized_{false};
    std::atomic<bool> backend_ready_{false};
    mutable std::atomic<int> last_refresh_interval_ms_{-1};
    mutable std::atomic<int> last_diagnostics_enabled_{-1};
};

} // namespace codv::visibility
