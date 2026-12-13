// Uses the production VisibleScene and real Embree. Only rtcCommitScene is
// intercepted to reproducibly hold the writer lock during a slow build.
#include "include/VectorStruct.h"
#include "Game/PhysX.h"
#include <cassert>
#include <condition_variable>

FGameData GameData{};
namespace {
std::mutex gate_mutex;
std::condition_variable gate_cv;
bool intercept = false, entered = false, release_commit = false;
}
extern "C" void __real_rtcCommitScene(RTCScene scene);
extern "C" void __wrap_rtcCommitScene(RTCScene scene) {
    {
        std::unique_lock<std::mutex> lock(gate_mutex);
        if (intercept) {
            entered = true;
            gate_cv.notify_all();
            gate_cv.wait(lock, [] { return release_commit; });
        }
    }
    __real_rtcCommitScene(scene);
}
int main() {
    Physics::VisibleScene<uint64_t, Int64Hash> scene(Physics::int64Extractor);
    {
        std::lock_guard<std::mutex> lock(gate_mutex);
        intercept = true;
    }
    std::thread build([&] {
        TriangleMeshData mesh{};
        mesh.UniqueKey2=1;
        mesh.Vertices={{50,-100,-100},{50,100,-100},{50,0,100}};
        mesh.Indices={0,1,2};
        std::vector<TriangleMeshData> additions;additions.push_back(std::move(mesh));
        scene.UpdateMesh(std::move(additions),{}); // Empty ClearAll is deliberately a no-op.
    });
    {
        std::unique_lock<std::mutex> lock(gate_mutex);
        assert(gate_cv.wait_for(lock, std::chrono::seconds(3), [] { return entered; }));
    }
    physx::PxVec3 origin{0, 0, 0}, target{100, 0, 0};
    bool available = true;
    const auto begin = std::chrono::steady_clock::now();
    scene.Raycast(origin, target, 0.0f, &available);
    assert(!available);
    assert(scene.GetNearMesh(FVector{0, 0, 0}, 10000).empty());
    const auto us = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - begin).count();
    assert(us < 50000);
    std::atomic<bool> control_started{false}, control_done{false};
    std::thread control([&] {
        control_started = true;
        scene.Raycast(origin, target); // explicit low-level blocking API only
        control_done = true;
    });
    while (!control_started) std::this_thread::yield();
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    assert(!control_done);
    {
        std::lock_guard<std::mutex> lock(gate_mutex);
        release_commit = true;
        gate_cv.notify_all();
    }
    build.join();
    control.join();
    assert(control_done);
    const auto hit = scene.Raycast(origin, target, 0.0f, &available);
    assert(available && hit.hit.geomID != RTC_INVALID_GEOMETRY_ID);
    physx::PxVec3 miss_target{0, 100, 0};
    const auto miss = scene.Raycast(origin, miss_target, 0.0f, &available);
    assert(available && miss.hit.geomID == RTC_INVALID_GEOMETRY_ID);
    printf("PASS real Embree: nonblocking/debug returned in %lld us; explicit blocking API waited; queries resumed\n",
           static_cast<long long>(us));
}
