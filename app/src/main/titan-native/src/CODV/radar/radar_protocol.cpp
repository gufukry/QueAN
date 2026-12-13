#include "radar_protocol.h"

#include "../game/game_state.h"
#include "../game/id_catalog.h"
#include "../game/target_runtime_state.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <unordered_map>

namespace titan::radar {

namespace {

// UWorld 名通常含一个 codename(Ascent/Duality/...)加后缀。匹配只看关键词。
struct MapKeywordEntry {
    const char* keyword;
    MapId       map_id;
};

const MapKeywordEntry kMapKeywords[] = {
    {"ascent",   MapId::Ascent},
    {"yahai",    MapId::Ascent},
    {"duality",  MapId::Duality},
    {"yuangong", MapId::Duality},
    {"bind",     MapId::Duality},
    {"port",     MapId::Port},
    {"donggang", MapId::Port},
    {"icebox",   MapId::Port},
    {"triad",    MapId::Triad},
    {"yinshi",   MapId::Triad},
    {"haven",    MapId::Triad},
    {"bonsai",   MapId::Bonsai},
    {"nihong",   MapId::Bonsai},
    {"split",    MapId::Bonsai},
    {"foxtrot",  MapId::Foxtrot},
    {"weifeng",  MapId::Foxtrot},
    {"breeze",   MapId::Foxtrot},
    {"canyon",   MapId::Canyon},
    {"liebian",  MapId::Canyon},
    {"fracture", MapId::Canyon},
    {"rook",     MapId::Rook},
    {"guzhai",   MapId::Rook},
    {"corrode",  MapId::Rook},
    {"pitt",     MapId::Pitt},
    {"shenhai",  MapId::Pitt},
    {"pearl",    MapId::Pitt},
    {"jam",      MapId::Jam},
    {"lianhua",  MapId::Jam},
    {"lotus",    MapId::Jam},
    {"juliett",  MapId::Juliett},
    {"riluo",    MapId::Juliett},
    {"sunset",   MapId::Juliett},
    {"infinity", MapId::Infinity},
    {"abyss",    MapId::Infinity},
    {"yousuidiku", MapId::Infinity},
    {"yousui",   MapId::Infinity},
    {"map_plummet_main", MapId::Plummet},
    {"plummet",  MapId::Plummet},
};

inline char ToLowerAscii(char c) {
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

} // namespace

MapId DetectMapFromHash(uint32_t hash) {
    switch (hash) {
    case 0x3E76F28A: return MapId::Ascent;
    case 0x9A9A1A8A: return MapId::Duality;
    case 0x4230C264: return MapId::Port;
    case 0xDFE4F3E6: return MapId::Triad;
    case 0xD1C94207: return MapId::Bonsai;
    case 0xB5A57994: return MapId::Foxtrot;
    case 0x89E9F90E: return MapId::Canyon;
    case 0x38A0CB86: return MapId::Rook;
    case 0xF61B3E9D: return MapId::Pitt;
    case 0xD38C2194: return MapId::Jam;
    case 0x2624B312: return MapId::Juliett;
    case 0x6AD0EF1F: return MapId::Infinity;
    case 0xBC88506D: return MapId::Plummet;
    default:         return MapId::Unknown;
    }
}

MapId DetectMapFromWorldName(const std::string& world_name) {
    if (world_name.empty()) return MapId::Unknown;
    std::string lower;
    lower.reserve(world_name.size());
    for (char c : world_name) lower.push_back(ToLowerAscii(c));
    for (const auto& e : kMapKeywords) {
        if (lower.find(e.keyword) != std::string::npos) {
            return e.map_id;
        }
    }
    return MapId::Unknown;
}

uint32_t MapBuildKey(MapId map_id) {
    switch (map_id) {
    case MapId::Ascent:   return 0x3E76F28Au;
    case MapId::Duality:  return 0x9A9A1A8Au;
    case MapId::Port:     return 0x4230C264u;
    case MapId::Triad:    return 0xDFE4F3E6u;
    case MapId::Bonsai:   return 0xD1C94207u;
    case MapId::Foxtrot:  return 0xB5A57994u;
    case MapId::Canyon:   return 0x89E9F90Eu;
    case MapId::Rook:     return 0x38A0CB86u;
    case MapId::Pitt:     return 0xF61B3E9Du;
    case MapId::Jam:      return 0xD38C2194u;
    case MapId::Juliett:  return 0x2624B312u;
    case MapId::Infinity: return 0x6AD0EF1Fu;
    case MapId::Plummet:  return 0xBC88506Du;
    default:              return 0;
    }
}

MapId DetectCurrentMap() {
    const MapId hash_match = DetectMapFromHash(GameState::GetCurrentMapKey());
    if (hash_match != MapId::Unknown) return hash_match;

    static thread_local uint32_t cached_version = UINT32_MAX;
    static thread_local MapId cached_map = MapId::Unknown;
    const uint32_t version = GameState::GetCurrentMapNameVersion();
    if (version != cached_version) {
        cached_map = DetectMapFromWorldName(GameState::GetCurrentMapName());
        cached_version = version;
    }
    return cached_map;
}

namespace {

inline void WriteU8(std::vector<uint8_t>& out, uint8_t v) {
    out.push_back(v);
}

inline void WriteF32LE(std::vector<uint8_t>& out, float v) {
    uint32_t bits;
    std::memcpy(&bits, &v, 4);
    out.push_back(static_cast<uint8_t>(bits & 0xFF));
    out.push_back(static_cast<uint8_t>((bits >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((bits >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((bits >> 24) & 0xFF));
}

inline uint8_t ClampHp(float v) {
    if (!std::isfinite(v)) return 0;
    if (v <= 0.f) return 0;
    if (v >= 255.f) return 255;
    return static_cast<uint8_t>(std::lroundf(v));
}

} // namespace

uint8_t MapWeaponIdToProtocol(int codv_weapon_id) {
    return ::codv::id_catalog::LookupWeaponProtocolId(codv_weapon_id);
}

uint8_t MapHeroIdToProtocol(int codv_hero_id) {
    return ::codv::id_catalog::LookupHeroProtocolId(codv_hero_id);
}

RadarFrame BuildRadarFrame(
    MapId map_id,
    const FSelfData& self,
    const std::unordered_map<uintptr_t, FCharacterData>& characters,
    const FSpikeState& spike)
{
    RadarFrame frame;
    frame.map_id = map_id;
    frame.my_team = static_cast<uint8_t>(self.TeamId & 0xFF);

    frame.players.reserve(characters.size() + 1);

    RadarPlayer self_player;
    self_player.world_x = std::isfinite(self.Position.x) ? self.Position.x : 0.f;
    self_player.world_y = std::isfinite(self.Position.y) ? self.Position.y : 0.f;
    self_player.yaw_deg = std::isfinite(self.CameraYaw) ? self.CameraYaw : 0.f;
    self_player.team = static_cast<uint8_t>(self.TeamId & 0xFF);
    self_player.hero_id = MapHeroIdToProtocol(self.HeroId);
    self_player.hp = ClampHp(self.CurrentHp);
    self_player.armor = ClampHp(self.Armor);
    self_player.weapon_id = MapWeaponIdToProtocol(self.WeaponId);
    self_player.is_self = true;
    self_player.is_teammate = false;
    self_player.has_c4 = self.bHasSpike;

    frame.players.push_back(self_player);

    for (const auto& kv : characters) {
        const FCharacterData& cd = kv.second;
        if (self.PawnAddress != 0 &&
            (kv.first == self.PawnAddress || cd.Address == self.PawnAddress)) {
            continue;
        }
        const codv::TargetRuntimeState target_state =
            codv::BuildTargetRuntimeState(cd, self);
        if (!codv::IsTargetUsableForRadar(target_state)) continue;

        RadarPlayer p;
        p.world_x   = cd.Position.x;
        p.world_y   = cd.Position.y;
        p.yaw_deg   = cd.bRotationValid ? cd.Rotation.Yaw : 0.f;
        p.team      = static_cast<uint8_t>(cd.TeamId & 0xFF);
        p.hero_id   = MapHeroIdToProtocol(cd.HeroId);
        p.hp        = ClampHp(cd.CurrentHp);
        p.armor     = ClampHp(cd.Armor);
        p.weapon_id = MapWeaponIdToProtocol(cd.WeaponId);
        p.is_self   = false;
        p.is_teammate = (cd.TeamId == self.TeamId);
        p.has_c4    = cd.bHasSpike;
        frame.players.push_back(p);
    }

    // 协议玩家数为 uint8,超过 255 截断 —— 一局 Valorant 不可能超 10。
    if (frame.players.size() > 255) frame.players.resize(255);

    frame.spike.active        = spike.bActive;
    frame.spike.remaining_sec = spike.RemainingTime;
    frame.spike.total_sec     = spike.TotalTime > 0.f ? spike.TotalTime : 45.f;
    frame.spike.progress      = spike.Progress;
    frame.spike.can_defuse    = spike.bCanDefuse;
    frame.spike.defusing      = spike.bDefusing;
    frame.spike.half_defuse   = spike.bHalfDefuse;
    if (spike.bPositionValid) {
        frame.spike.world_x = spike.Position.x;
        frame.spike.world_y = spike.Position.y;
    }
    return frame;
}

void EncodeFrame(const RadarFrame& frame, std::vector<uint8_t>& out) {
    const uint8_t count = static_cast<uint8_t>(std::min<size_t>(frame.players.size(), 255));
    out.clear();
    // v2: 4B header + 20B/player + 22B spike
    out.reserve(4 + 20 * static_cast<size_t>(count) + 22);

    WriteU8(out, 0x02);
    WriteU8(out, static_cast<uint8_t>(frame.map_id));
    WriteU8(out, frame.my_team);
    WriteU8(out, count);

    for (uint8_t i = 0; i < count; ++i) {
        const RadarPlayer& p = frame.players[i];
        WriteF32LE(out, std::isfinite(p.world_x) ? p.world_x : 0.f);
        WriteF32LE(out, std::isfinite(p.world_y) ? p.world_y : 0.f);
        float yaw = std::isfinite(p.yaw_deg) ? std::fmod(p.yaw_deg, 360.f) : 0.f;
        if (yaw < 0.f) yaw += 360.f;
        WriteF32LE(out, yaw);
        WriteU8(out, p.team);
        WriteU8(out, p.hero_id);
        WriteU8(out, p.hp);
        WriteU8(out, p.armor);
        WriteU8(out, p.weapon_id);
        uint8_t flags = 0;
        if (p.is_teammate) flags |= 0x01;
        if (p.is_self)     flags |= 0x02;
        if (p.has_c4)      flags |= 0x04;
        WriteU8(out, flags);
        WriteU8(out, 0);   // pad
        WriteU8(out, 0);   // pad
    }

    if (frame.spike.active) {
        WriteU8(out, 1);
        WriteF32LE(out, std::isfinite(frame.spike.remaining_sec) ? frame.spike.remaining_sec : 0.f);
        WriteF32LE(out, std::isfinite(frame.spike.total_sec) ? frame.spike.total_sec : 45.f);
        WriteF32LE(out, std::isfinite(frame.spike.progress) ? frame.spike.progress : 0.f);
        uint8_t sflags = 0;
        if (frame.spike.can_defuse)  sflags |= 0x01;
        if (frame.spike.defusing)    sflags |= 0x02;
        if (frame.spike.half_defuse) sflags |= 0x04;
        WriteU8(out, sflags);
        WriteF32LE(out, std::isfinite(frame.spike.world_x) ? frame.spike.world_x : 0.f);
        WriteF32LE(out, std::isfinite(frame.spike.world_y) ? frame.spike.world_y : 0.f);
    } else {
        for (int i = 0; i < 22; ++i) WriteU8(out, 0);
    }
}

} // namespace titan::radar
