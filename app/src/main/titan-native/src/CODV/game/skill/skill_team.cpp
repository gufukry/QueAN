#include "skill_team.h"

#include "../game_state.h"
#include "../ue4/UE4Offsets.h"

namespace codv::skill {

bool SkillTeamResolver::IsValidPtr(uintptr_t p)
{
    return UE4::Offsets::Address::IsValid(p);
}

int SkillTeamResolver::ReadTeamIdFromPlayerState(BaseRW* drv, uintptr_t player_state)
{
    if (!drv || !IsValidPtr(player_state)) return 0;

    int team = drv->read<int>(player_state + UE4::Offsets::APlayerState::CampID);
    if (team > 0 && team < 128) {
        player_state_cache_[player_state] = {team, GameState::NowMs()};
        return team;
    }

    const auto cached = player_state_cache_.find(player_state);
    if (cached != player_state_cache_.end()) {
        const uint64_t now = GameState::NowMs();
        if (now >= cached->second.timestamp_ms &&
            now - cached->second.timestamp_ms <= CacheTtlMs) {
            return cached->second.team_id;
        }
    }
    return 0;
}

int SkillTeamResolver::ReadTeamIdFromActor(BaseRW* drv,
                                           uintptr_t actor,
                                           uintptr_t* out_player_state)
{
    if (out_player_state) *out_player_state = 0;
    if (!drv || !IsValidPtr(actor)) return 0;
    const uintptr_t player_state =
        drv->read<uintptr_t>(actor + UE4::Offsets::ACharacter::PlayerState);
    if (IsValidPtr(player_state)) {
        const int team = ReadTeamIdFromPlayerState(drv, player_state);
        if (team > 0) {
            if (out_player_state) *out_player_state = player_state;
            return team;
        }
    }

    const auto cached = pawn_team_cache_.find(actor);
    if (cached == pawn_team_cache_.end()) return 0;
    const uint64_t now = GameState::NowMs();
    if (now >= cached->second.timestamp_ms &&
        now - cached->second.timestamp_ms <= CacheTtlMs) {
        return cached->second.team_id;
    }
    pawn_team_cache_.erase(cached);
    return 0;
}

void SkillTeamResolver::RememberPawnTeam(uintptr_t pawn, int team_id)
{
    if (!IsValidPtr(pawn) || team_id <= 0 || team_id >= 128) return;
    Trim();
    pawn_team_cache_[pawn] = {team_id, GameState::NowMs()};
}

void SkillTeamResolver::Trim()
{
    auto trim = [](auto& entries) {
        if (entries.size() < MaxCacheEntries) return;
        auto it = entries.begin();
        while (entries.size() > MaxCacheEntries / 2 && it != entries.end()) {
            it = entries.erase(it);
        }
    };
    trim(cache_);
    trim(player_state_cache_);
    trim(pawn_team_cache_);
}

TeamSide SkillTeamResolver::GetSkillPropTeamSide(BaseRW* drv,
                                                 uintptr_t prop,
                                                 int self_team_id,
                                                 TeamResolution* out_resolution)
{
    if (out_resolution) *out_resolution = {};
    if (!drv || !IsValidPtr(prop)) {
        return TeamSide::Unknown;
    }

    const uint64_t now = GameState::NowMs();
    int resolved_team = 0;
    auto try_resolve = [&](uintptr_t actor) -> bool {
        uintptr_t player_state = 0;
        const int team = ReadTeamIdFromActor(drv, actor, &player_state);
        if (team <= 0) return false;
        resolved_team = team;
        if (out_resolution) {
            out_resolution->resolved_actor = actor;
            out_resolution->resolved_player_state = player_state;
            out_resolution->team_id = team;
        }
        return true;
    };

    // GetSkillPropTeamSide:
    //   prop+0x140 owner -> owner+0x2E8 playerstate
    //   owner+0x140 secondary owner -> +0x2E8
    //   prop+0x180 instigator -> +0x2E8
    uintptr_t owner = drv->read<uintptr_t>(prop + UE4::Offsets::AActor::Owner);
    if (!IsValidPtr(owner)) owner = 0;
    uintptr_t owner2 = 0;
    if (IsValidPtr(owner)) {
        owner2 = drv->read<uintptr_t>(owner + UE4::Offsets::AActor::Owner);
        if (!IsValidPtr(owner2)) owner2 = 0;
    }
    uintptr_t instigator =
        drv->read<uintptr_t>(prop + UE4::Offsets::AActor::Instigator);
    if (!IsValidPtr(instigator)) instigator = 0;
    if (out_resolution) {
        out_resolution->owner = owner;
        out_resolution->owner2 = owner2;
        out_resolution->instigator = instigator;
    }

    if (owner != 0) {
        if (!try_resolve(owner) && owner2 != 0) {
            try_resolve(owner2);
        }
    }

    if (resolved_team <= 0 && instigator != 0) {
        try_resolve(instigator);
    }

    if (resolved_team <= 0) {
        auto cached = cache_.find(prop);
        if (cached != cache_.end()) {
            if (now >= cached->second.timestamp_ms &&
                now - cached->second.timestamp_ms <= CacheTtlMs) {
                resolved_team = cached->second.team_id;
                if (out_resolution) out_resolution->team_id = resolved_team;
            } else {
                cache_.erase(cached);
            }
        }
    }

    if (resolved_team <= 0) return TeamSide::Unknown;
    if (out_resolution) out_resolution->team_id = resolved_team;
    Trim();
    cache_[prop] = {resolved_team, now};
    if (self_team_id <= 0) return TeamSide::Unknown;
    return resolved_team == self_team_id ? TeamSide::SameTeam : TeamSide::Enemy;
}

void SkillTeamResolver::Clear()
{
    decltype(cache_){}.swap(cache_);
    decltype(player_state_cache_){}.swap(player_state_cache_);
    decltype(pawn_team_cache_){}.swap(pawn_team_cache_);
}

} // namespace codv::skill
