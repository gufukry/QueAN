#pragma once

// Per-actor ESP fallback for unavailable queries only. Every successful render
// query goes through the shared exact-endpoint LayerRayCache. The previous
// 50-70ms actor refresh gate is gone; only 10ms failed-query backoff and 251ms
// fallback TTL remain. Combined generation invalidates this fallback, NOT the
// independent static/HF/dynamic physical caches.

#include <cstdint>
#include <unordered_map>

namespace codv::visibility {

// ---- 配置代际（对方 qword_180EB4D90，由菜单侧写入）----
// Titan 侧没有"菜单写入"这个事件，配置是每 reader 拍整份泵下来的，所以改成
// 「喂一个指纹，变了才 ++」。判据仍是计数器而不是指纹本身：两份不同配置的
// 指纹撞车会导致该失效的缓存不失效。
void SetLosConfigTag(uint64_t tag);
uint64_t LosConfigGeneration();

// 三个代际计数器揉成一个 64 位指纹。对方 fn_001805601F8 整函数就干这件事：
//   h = combine(scene_gen, analytic_gen); return combine(h, config_gen);
// combine 是 boost::hash_combine：seed ^= v + 0x9E3779B97F4A7C15 + (seed<<6) + (seed>>2)
// （反汇编里是 `- 0x61C8864680B583EB`，同一个数的补码写法）。
uint64_t CurrentVisibilityGeneration();

class LosCache {
public:
    // ESP 是唯一消费者，只跑在渲染线程上 —— 按线程持有，全程无锁。
    static LosCache& Instance();

    // query 签名: bool(bool& out_visible)，返回 true = 射线真的跑了。
    // gate=false 对应对方 a3==nullptr 那条路: 不打射线，直接吐当前状态。
    template <typename Fn>
    bool Visible(uintptr_t key, uint64_t now_ms, bool gate, Fn&& query);

    // 容量回收。对方条目 +48 存"最后一次被访问"，这里同款用途。
    void Tick(uint64_t now_ms);
    void Clear();
    bool Empty() const { return entries_.empty(); }

private:
    LosCache() = default;

    struct Entry {
        uint64_t generation = 0;   // 对方 +24
        uint64_t last_ms = 0;      // 对方 +32
        uint64_t next_ms = 0;      // 对方 +40
        uint64_t touch_ms = 0;     // 对方 +48
        bool visible = true;       // 对方 +56（新建即 1）
        bool valid = false;        // 对方 +57（新建即 0）
    };

    std::unordered_map<uintptr_t, Entry> entries_;
};

// 0x18055EB60 `n0xFB` / 0x18055EC48 的立即数，逐条对过。
inline constexpr uint64_t kLosTtlMs         = 251;
inline constexpr uint64_t kLosRetryMs       = 10;

template <typename Fn>
bool LosCache::Visible(uintptr_t key, uint64_t now_ms, bool gate, Fn&& query)
{
    Entry& e = entries_[key];   // 新建条目 = {visible=true, valid=false}，对方 0x18055E720 同款
    e.touch_ms = now_ms;

    const uint64_t generation = CurrentVisibilityGeneration();
    if (e.generation != generation) {
        // 0x18055EB88: 代际对不上 → 整条重置，visible=1 / valid=0，然后必查。
        e.generation = generation;
        e.last_ms = 0;
        e.next_ms = 0;
        e.visible = true;
        e.valid = false;
    } else if (now_ms < e.last_ms || now_ms-e.last_ms>=kLosTtlMs) {
        e.valid = false;
    }

    // Failed queries also respect the retry deadline, including invalid/expired
    // entries. Otherwise a busy BVH is probed again on every render frame.
    // The authoritative query now owns the exact-ray, per-layer cache. This
    // actor cache is only an unavailable-query fallback; never hide new target
    // endpoints or a skill transition behind the old 50-70ms render cadence.
    if (gate && now_ms >= e.next_ms) {
        bool visible = true;   // 对方把结果数组预置成 1，射线没跑就是可见
        if (query(visible)) {
            e.visible = visible;
            e.last_ms = now_ms;
            e.valid = true;
            e.next_ms = now_ms;
        } else {
            e.next_ms = now_ms + kLosRetryMs;
        }
    }

    // 0x18055ECA8: (valid ^ 1) | visible —— 没有有效结论一律算可见。
    return !e.valid || e.visible;
}

} // namespace codv::visibility
