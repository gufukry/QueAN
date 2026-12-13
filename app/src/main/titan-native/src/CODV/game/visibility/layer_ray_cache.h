#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <unordered_map>

namespace codv::visibility {
// Exact endpoint bits: no spatial quantization which could erase a thin wall.
// This is the shared physical-layer cache for all three LOS consumers. Skill
// analytic bodies remain a cheap, always-current query before these layers.
class LayerRayCache {
public:
    struct Key {
        std::array<uint32_t,6> bits{};
        bool operator==(const Key& b) const { return bits==b.bits; }
        static Key From(const std::array<float,6>& coordinates) {
            Key key;
            static_assert(sizeof(key.bits)==sizeof(coordinates));
            std::memcpy(key.bits.data(),coordinates.data(),sizeof(coordinates));
            return key;
        }
    };
private:
    struct Hash {
        size_t operator()(const Key& k) const {
            size_t h=1469598103934665603ull;
            for (auto v:k.bits) h=(h^v)*1099511628211ull;
            return h;
        }
    };
    struct Result { uint64_t generation=0, time=0; bool blocked=false, valid=false; };
    struct Entry { std::array<Result,3> layers{}; uint64_t touched=0; };
    std::mutex mutex_;
    std::unordered_map<Key,Entry,Hash> entries_;
    uint64_t epoch_=1;
    // Conservative minimum: touches/eviction may leave it old, never too new.
    uint64_t oldest_touch_lower_bound_=UINT64_MAX;
public:
    uint64_t Epoch() { std::lock_guard<std::mutex> lock(mutex_);return epoch_; }
    void Clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        entries_.clear();++epoch_;oldest_touch_lower_bound_=UINT64_MAX;
    }
    bool Lookup(const Key& key,size_t layer,uint64_t generation,uint64_t now,
                uint64_t ttl,uint64_t epoch,bool& blocked) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (epoch!=epoch_) return false;
        auto it=entries_.find(key);
        if (it==entries_.end()) return false;
        const auto& r=it->second.layers.at(layer);
        if (!r.valid || r.generation!=generation || now<r.time || now-r.time>=ttl) return false;
        it->second.touched=now;
        if (now<oldest_touch_lower_bound_) oldest_touch_lower_bound_=now;
        blocked=r.blocked;return true;
    }
    void Store(const Key& key,size_t layer,uint64_t generation,uint64_t now,
               uint64_t epoch,bool blocked) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (epoch!=epoch_) return; // A target reset raced a ray, not a new-context result.
        if (entries_.size()>=4096 && entries_.find(key)==entries_.end()) {
            if (now>=oldest_touch_lower_bound_ && now-oldest_touch_lower_bound_>=1000) {
                oldest_touch_lower_bound_=UINT64_MAX;
                for (auto it=entries_.begin();it!=entries_.end();) {
                    if (now>=it->second.touched && now-it->second.touched>=1000) it=entries_.erase(it);
                    else {
                        if (it->second.touched<oldest_touch_lower_bound_)
                            oldest_touch_lower_bound_=it->second.touched;
                        ++it;
                    }
                }
            }
            // Bounded eviction without nuking every static layer on dynamic movement.
            if (entries_.size()>=4096) entries_.erase(entries_.begin());
        }
        auto& e=entries_[key];e.touched=now;
        if (now<oldest_touch_lower_bound_) oldest_touch_lower_bound_=now;
        e.layers.at(layer)={generation,now,blocked,true};
    }
};
} // namespace codv::visibility
