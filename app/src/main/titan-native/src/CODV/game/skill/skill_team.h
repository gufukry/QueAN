#pragma once

#include "../../memory/base_rw.h"

#include <cstdint>
#include <cstddef>
#include <unordered_map>

namespace codv::skill {

enum class TeamSide : int32_t {
    Unknown = -1,
    SameTeam = 0,
    Enemy = 1,
};

struct TeamResolution {
    uintptr_t owner = 0;
    uintptr_t owner2 = 0;
    uintptr_t instigator = 0;
    uintptr_t resolved_actor = 0;
    uintptr_t resolved_player_state = 0;
    int team_id = 0;
};

class SkillTeamResolver {
public:
    TeamSide GetSkillPropTeamSide(BaseRW* drv,
                                  uintptr_t prop,
                                  int self_team_id,
                                  TeamResolution* out_resolution = nullptr);
    void RememberPawnTeam(uintptr_t pawn, int team_id);
    void Clear();

private:
    static bool IsValidPtr(uintptr_t p);
    int ReadTeamIdFromPlayerState(BaseRW* drv, uintptr_t player_state);
    int ReadTeamIdFromActor(BaseRW* drv,
                            uintptr_t actor,
                            uintptr_t* out_player_state = nullptr);

    struct CacheEntry {
        int team_id = 0;
        uint64_t timestamp_ms = 0;
    };

    void Trim();

    static constexpr uint64_t CacheTtlMs = 1000;
    static constexpr size_t MaxCacheEntries = 256;
    std::unordered_map<uintptr_t, CacheEntry> cache_;
    std::unordered_map<uintptr_t, CacheEntry> player_state_cache_;
    std::unordered_map<uintptr_t, CacheEntry> pawn_team_cache_;
};

} // namespace codv::skill
