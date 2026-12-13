#include "CODV/game/ue4/actor_array_snapshot.h"
#include "CODV/game/visibility/visible_scene.h"
#include "CODV/game/visibility/dynamic_occluder.h"
#include "CODV/game/visibility/los_cache.h"

#include <atomic>
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <thread>

using namespace std::chrono_literals;
namespace {
std::mutex mock_mutex;
std::condition_variable mock_cv;
std::atomic<int> entered_pid{0}, calls{0}, stops{0}, blocked_pid{0}, fail_count{0};
bool release_build = false;
std::atomic<uint64_t> generation{1};

template <typename Predicate> void Await(Predicate p) {
    const auto deadline = std::chrono::steady_clock::now() + 3s;
    while (!p() && std::chrono::steady_clock::now() < deadline) std::this_thread::sleep_for(1ms);
    assert(p());
}
void ReleaseBuild() {
    std::lock_guard<std::mutex> lock(mock_mutex);
    release_build = true;
    mock_cv.notify_all();
}
void BlockBuild(int pid) {
    std::lock_guard<std::mutex> lock(mock_mutex);
    release_build = false;
    blocked_pid = pid;
}
template <typename Fn> void MustNotWait(Fn fn) {
    const auto start = std::chrono::steady_clock::now();
    fn();
    const auto us = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - start).count();
    printf("nonblocking request: %lld us\n", static_cast<long long>(us));
    assert(us < 50000);
}

struct FakeMemory {
    static constexpr uintptr_t net = 0x7000000000;
    static constexpr uintptr_t array_a = 0x7100000040;
    static constexpr uintptr_t array_b = 0x7200000040;
    int count = 279;
    int headers = 0, payloads = 0, pages = 0;
    bool reject_bulk = false, bad_page = false, reallocate = false, unstable = false;
    bool moved = false;
    bool operator()(uintptr_t address, void* out, size_t size) {
        if (address == net + UE4::Offsets::UNetDriver::ActorsArray) {
            assert(size == 12);
            ++headers;
            const uintptr_t array = unstable
                ? array_a + uintptr_t(headers) * 0x10000
                : (moved ? array_b : array_a);
            const int n = moved ? 20 : count;
            std::memcpy(out, &array, 8);
            std::memcpy(static_cast<char*>(out) + 8, &n, 4);
            return true;
        }
        ++payloads;
        const uintptr_t array = moved ? array_b : array_a;
        const size_t chunk = BaseRW::kPageSize - address % BaseRW::kPageSize;
        if (reject_bulk && size > chunk) {
            std::memset(out, 0xCC, std::min(size, size_t(32))); // failed partial copy
            errno = EIO;
            return false;
        }
        if (reject_bulk) ++pages;
        if (bad_page && address >= array + (BaseRW::kPageSize - array % BaseRW::kPageSize)) {
            errno = EFAULT;
            return false;
        }
        std::memset(out, moved ? 0xB2 : 0xA1, size);
        if (reallocate) moved = true;
        return true;
    }
};
void TestActorSnapshots() {
    FActorArrayResult result{};
    FActorArrayReadStats stats{};
    std::vector<uint8_t> entries;
    auto run = [&](FakeMemory& memory) {
        return codv::actor_array::ReadSnapshot(memory, FakeMemory::net, result, entries, stats);
    };
    FakeMemory normal;
    assert(run(normal) && entries.size() == 4464 && normal.payloads == 1 && normal.headers == 2);
    assert(!stats.paged && !stats.retried_header);
    FakeMemory crossing; crossing.reject_bulk = true;
    assert(run(crossing) && stats.paged && crossing.pages == 2);
    assert(std::all_of(entries.begin(), entries.end(), [](auto b) { return b == 0xA1; }));
    FakeMemory broken; broken.reject_bulk = broken.bad_page = true;
    assert(!run(broken) && entries.empty() && stats.error == EFAULT && broken.payloads == 3);
    FakeMemory changed; changed.reallocate = true;
    assert(run(changed) && stats.retried_header && result.ArrayPtr == FakeMemory::array_b);
    assert(result.Count == 20 && entries.size() == 320 && changed.payloads == 2);
    assert(std::all_of(entries.begin(), entries.end(), [](auto b) { return b == 0xB2; }));
    FakeMemory unstable; unstable.unstable = true;
    assert(!run(unstable) && entries.empty() && unstable.payloads == 2 && stats.error == EAGAIN);
    FakeMemory invalid; invalid.count = 4097;
    assert(!run(invalid) && entries.empty() && invalid.payloads == 0);
    constexpr uintptr_t header_address = 0x7000000FF8;
    unsigned char split_header[12]{};
    const uintptr_t array = FakeMemory::array_a;
    const int count = 20;
    std::memcpy(split_header, &array, 8);
    std::memcpy(split_header + 8, &count, 4);
    int header_calls = 0;
    auto split_read = [&](uintptr_t address, void* out, size_t size) {
        ++header_calls;
        if (size == 12) return false;
        assert(address >= header_address && address + size <= header_address + 12);
        std::memcpy(out, split_header + address - header_address, size);
        return true;
    };
    const auto split = codv::actor_array::ReadHeader(
        split_read, header_address - UE4::Offsets::UNetDriver::ActorsArray);
    assert(split.ArrayPtr == array && split.Count == 20 && header_calls == 3);
    puts("PASS actor snapshots: normal, partial bulk recovery, bad page, reallocation, bounded retry, invalid header");
    puts("PASS cross-page header: bounded split read");
}
void TestLosCache() {
    auto& cache = codv::visibility::LosCache::Instance();
    int probes = 0;
    bool success = true;
    auto query = [&](bool& visible) { ++probes; visible = false; return success; };
    assert(!cache.Visible(0x10000, 1000, true, query));
    success = false;
    assert(!cache.Visible(0x10000, 1100, true, query)); // preserve valid blocked result
    assert(!cache.Visible(0x10000, 1101, true, query) && probes == 2);
    assert(cache.Visible(0x10000, 1300, true, query)); // existing TTL fail-open semantics
    assert(cache.Visible(0x10000, 1301, true, query) && probes == 3);
    assert(cache.Visible(0x10000, 1310, true, query) && probes == 4);
    ++generation;
    success = true;
    assert(!cache.Visible(0x10000, 1311, true, query) && probes == 5);
    puts("PASS LOS: retain valid result, no busy-as-clear caching, 10ms backoff, generation invalidation");
}
void TestAsyncScene() {
    auto& scene = codv::visibility::SceneManager::Instance();
    auto* driver = reinterpret_cast<BaseRW*>(uintptr_t(0x100000));
    constexpr uintptr_t base = 0x7000000000;
    BlockBuild(1);
    MustNotWait([&] { assert(!scene.Initialize(driver, 1, base)); });
    Await([] { return entered_pid == 1; });
    MustNotWait([&] { for (int i = 0; i < 1000; ++i) assert(!scene.Initialize(driver, 1, base)); });
    assert(calls == 1); // repeated reader ticks coalesce
    MustNotWait([&] { scene.RequestShutdown(); });
    assert(!scene.IsReady() && !scene.IsInitialized());
    ReleaseBuild();
    Await([] { return stops > 0; });
    assert(!scene.IsReady()); // cancelled initialization cannot publish ready

    BlockBuild(2);
    scene.Initialize(driver, 2, base);
    Await([] { return entered_pid == 2; });
    MustNotWait([&] { scene.Initialize(driver, 3, base + 0x1000); });
    assert(!scene.IsReady());
    ReleaseBuild();
    Await([&] { return entered_pid == 3 && scene.IsReady(); });
    assert(scene.Initialize(driver, 3, base + 0x1000));
    bool blocked = true;
    assert(!scene.QueryBlocked(Vector3{1, 2, 3}, Vector3{4, 5, 6}, &blocked, false));
    assert(!scene.QueryBlocked(Vector3{1, 2, 3}, Vector3{4, 5, 6}, &blocked)); // All consumers now use nonblocking queries.
    assert(!scene.Initialize(nullptr, 3, base));
    assert(!scene.IsReady() && !scene.IsInitialized());
    assert(!scene.QueryBlocked(Vector3{1, 2, 3}, Vector3{4, 5, 6}, &blocked, false));
    scene.Shutdown();
    assert(!scene.IsReady() && !scene.IsInitialized());

    const int before = calls;
    fail_count = 1;
    blocked_pid = 0;
    scene.Initialize(driver, 4, base);
    Await([&] { return scene.IsReady(); }); // retry without more caller ticks
    assert(calls == before + 2);
    scene.Shutdown();
    const int done = calls;
    std::this_thread::sleep_for(550ms);
    assert(calls == done); // no retries or reads after final join
    BlockBuild(5);
    scene.Initialize(driver, 5, base);
    Await([] { return entered_pid == 5; });
    std::atomic<bool> joined{false};
    std::thread shutdown([&] { scene.Shutdown(); joined = true; });
    std::this_thread::sleep_for(20ms);
    assert(!joined); // BaseRW cannot be destroyed until the in-flight init finishes.
    ReleaseBuild();
    shutdown.join();
    assert(joined && !scene.IsReady() && !scene.IsInitialized());
    puts("PASS PhysX: async init/disable, coalescing, stale generation rejection, switch, retry, final join, busy query");
}
} // namespace

extern "C" int physx_init_with_driver(void*, int pid, unsigned long long) {
    ++calls;
    entered_pid = pid;
    std::unique_lock<std::mutex> lock(mock_mutex);
    if (pid == blocked_pid) mock_cv.wait(lock, [] { return release_build; });
    if (fail_count > 0) { --fail_count; return 0; }
    return 1;
}
extern "C" void physx_record_skill_hit() {}
extern "C" int physx_trace_scene_ex(float, float, float, float, float, float, int nonblocking, int*) { assert(nonblocking); return -1; }
extern "C" int physx_ready() { return 1; }
extern "C" void physx_shutdown() { ++stops; }
extern "C" void physx_set_cache_mode(int) {}
extern "C" void physx_set_refresh_interval_ms(int) {}
extern "C" void physx_set_diagnostics_enabled(int) {}
extern "C" int physx_trace_scene(float, float, float, float, float, float) { return 1; }
extern "C" int physx_try_trace_scene(float, float, float, float, float, float) { return -1; }
namespace codv::visibility {
uint64_t CurrentVisibilityGeneration() { return generation; }
LosCache& LosCache::Instance() { static LosCache cache; return cache; }
DynamicOccluders& DynamicOccluders::Instance() { static DynamicOccluders instance; return instance; }
bool DynamicOccluders::BlocksSegment(const Vector3&, const Vector3&) const { return false; }
}
int main() {
    TestActorSnapshots();
    TestLosCache();
    TestAsyncScene();
    puts("ALL REGRESSIONS PASSED (mock backend; no driver/input changes)");
}
