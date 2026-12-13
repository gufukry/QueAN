#include "los_cache.h"

#include <atomic>
#include <vector>

#include "dynamic_occluder.h"
#include "../physx_bridge/PhysxBridge.h"

namespace codv::visibility {

namespace {

// boost::hash_combine 的魔数。反汇编里写作 `MOV X8, #-0x61C8864680B583EB`,
// 是同一个 64 位常量的补码形式,别当成两个数。
constexpr uint64_t kHashCombineMagic = 0x9E3779B97F4A7C15ull;

uint64_t HashCombine(uint64_t seed, uint64_t value)
{
    return ((seed << 6) + (seed >> 2) + value + kHashCombineMagic) ^ seed;
}

std::atomic<uint64_t>& ConfigGenerationRef()
{
    static std::atomic<uint64_t> value{0};
    return value;
}

std::atomic<uint64_t>& ConfigTagRef()
{
    static std::atomic<uint64_t> value{0};
    return value;
}

// 超过这个条目数才回收 —— 一局里同时在册的敌人远小于这个数,正常永远不触发。
constexpr size_t kEvictThreshold = 128;
constexpr uint64_t kEvictIdleMs = 1000;

} // namespace

void SetLosConfigTag(uint64_t tag)
{
    uint64_t prev = ConfigTagRef().exchange(tag, std::memory_order_acq_rel);
    if (prev == tag) {
        return;
    }
    // 与 DynamicOccluders::Publish / PhysxBumpSceneGeneration 同款 CSINC 惯用法:
    // 回绕跳过 0,0 只表示"从未设置过"。
    auto& gen = ConfigGenerationRef();
    uint64_t cur = gen.load(std::memory_order_relaxed);
    uint64_t next;
    do {
        next = cur + 1;
        if (next <= 1) {
            next = 1;
        }
    } while (!gen.compare_exchange_weak(cur, next,
                                        std::memory_order_release,
                                        std::memory_order_relaxed));
}

uint64_t LosConfigGeneration()
{
    return ConfigGenerationRef().load(std::memory_order_acquire);
}

uint64_t CurrentVisibilityGeneration()
{
    // 分层代际：静态地图/HeightField 与动态刚体分开计数，
    // 动态物体移动不再依赖一个“所有场景共用”的计数源。
    // 这些都是 relaxed-ish 的原子读,单帧内几十次调用的开销可以忽略
    // (对方这里甚至每次都抢一把互斥锁去读解析体那个计数器)。
    const uint64_t static_scene = static_cast<uint64_t>(physx_static_generation());
    const uint64_t heightfield = static_cast<uint64_t>(physx_heightfield_generation());
    const uint64_t dynamic_scene = static_cast<uint64_t>(physx_dynamic_generation());
    const uint64_t analytic = DynamicOccluders::Instance().Generation();
    const uint64_t config = LosConfigGeneration();
    const uint64_t scene = HashCombine(static_scene, heightfield);
    return HashCombine(HashCombine(HashCombine(scene, dynamic_scene), analytic), config);
}

LosCache& LosCache::Instance()
{
    static thread_local LosCache s_cache;
    return s_cache;
}

void LosCache::Tick(uint64_t now_ms)
{
    if (entries_.size() <= kEvictThreshold) {
        return;
    }
    for (auto it = entries_.begin(); it != entries_.end();) {
        if (now_ms >= it->second.touch_ms &&
            now_ms - it->second.touch_ms > kEvictIdleMs) {
            it = entries_.erase(it);
        } else {
            ++it;
        }
    }
}

void LosCache::Clear()
{
    std::unordered_map<uintptr_t, Entry> empty;
    entries_.swap(empty);
}

} // namespace codv::visibility
