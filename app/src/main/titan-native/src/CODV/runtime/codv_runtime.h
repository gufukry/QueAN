#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct CheatConfig;

namespace titan::codv {

struct PlayerRosterEntry {
    uintptr_t address = 0;
    std::string player_name;
    int hero_id = 0;
    int64_t uid = 0;
    float current_hp = 0.f;
    float max_hp = 0.f;
    float armor = 0.f;
    int weapon_id = 0;
    float distance_m = -1.f;
    bool is_bot = false;
    bool is_self = false;
    bool is_teammate = false;
    bool has_spike = false;
    bool is_alive = false;
    bool has_distance = false;
};

struct PlayerRosterSnapshot {
    std::vector<PlayerRosterEntry> players;
};

struct SelfWeaponStatusSnapshot {
    bool valid = false;
    bool firing = false;
    int weapon_id = 0;
    int ammo_cur = 0;
    int ammo_max = 0;
    int ammo_reserve = 0;
    uint64_t timestamp_ms = 0;
};

struct SpikeCountdownSnapshot {
    bool active = false;
    bool timer_valid = false;
    float remaining_seconds = 0.0f;
    float total_seconds = 45.0f;
    uint64_t timestamp_ms = 0;
};

// Returns true when the game/snapshot state is ready to produce overlay drawable work.
bool DrawFrame(float screen_w, float screen_h);
void ApplyVisualConfigToEsp(const CheatConfig& config);
// 返回调用线程的 thread_local 缓存引用：reader 快照没换就是同一张表，不重算。
// 引用在下一次同线程调用前保持有效。
const PlayerRosterSnapshot& GetPlayerRosterSnapshot();
SelfWeaponStatusSnapshot GetSelfWeaponStatusSnapshot();
SpikeCountdownSnapshot GetSpikeCountdownSnapshot();
void Shutdown();

} // namespace titan::codv
