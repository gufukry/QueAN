#pragma once

// Titan 网页雷达 - 二进制协议打包
//
// v2 帧格式(对齐 ZEN wscoord float32 精度):
//   [type=0x02 u8][mapId u8][myTeam u8][playerCount u8]
//   重复 playerCount 次 (20B each):
//     [x f32 le][y f32 le][yaw f32 le, 0~360]
//     [team u8][heroId u8][hp u8][armor u8][weaponId u8][flags u8][pad u16]
//   spike (22B):
//     [active u8]
//     若 active:[remaining f32 le][total f32 le][progress f32 le, 0~1]
//              [sflags u8][sx f32 le][sy f32 le]
//     若 !active: 22 字节填 0
//
// flags 位定义:
//   bit0 = teammate, bit1 = self, bit2 = hasC4
// sflags 位定义:
//   bit0 = canDefuse, bit1 = defusing, bit2 = halfDefuse

#include "../game/types.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace titan::radar {

// 与接收端 mapIdLookup 一致。0 = 未知/未识别,1-13 是当前现役地图。
enum class MapId : uint8_t {
    Unknown  = 0,
    Ascent   = 1,
    Duality  = 2,   // Bind
    Port     = 3,
    Triad    = 4,   // Haven
    Bonsai   = 5,
    Foxtrot  = 6,   // Breeze
    Canyon   = 7,
    Rook     = 8,
    Pitt     = 9,
    Jam      = 10,  // Lotus
    Juliett  = 11,
    Infinity = 12,  // Abyss
    Plummet  = 13,  // 天枢云阙
};

struct RadarPlayer {
    float    world_x = 0.f;
    float    world_y = 0.f;
    float    yaw_deg = 0.f;   // 0~360
    uint8_t  team = 0;        // 0 蓝方,1 红方
    uint8_t  hero_id = 0;     // 与接收端 heroIdLookup 对齐
    uint8_t  hp = 0;          // 0~100
    uint8_t  armor = 0;       // 0~100
    uint8_t  weapon_id = 0;   // 与接收端 weaponIdLookup 对齐
    bool     is_self = false;
    bool     is_teammate = false;
    bool     has_c4 = false;
};

struct RadarSpike {
    bool  active = false;
    float remaining_sec = 0.f;
    float total_sec = 45.f;
    float progress = 0.f;       // 0~1
    bool  can_defuse = false;
    bool  defusing = false;
    bool  half_defuse = false;
    float world_x = 0.f;
    float world_y = 0.f;
};

struct RadarFrame {
    MapId   map_id = MapId::Unknown;
    uint8_t my_team = 0;
    std::vector<RadarPlayer> players;
    RadarSpike spike;
};

// 把已有 reader 状态映射成 RadarFrame。
// 不读一次新内存,纯粹是结构 → 结构。
RadarFrame BuildRadarFrame(
    MapId map_id,
    const FSelfData& self,
    const std::unordered_map<uintptr_t, FCharacterData>& characters,
    const FSpikeState& spike);

// 把 RadarFrame 序列化成 v2 二进制帧。固定长度 = 4 + 20*N + 22。
void EncodeFrame(const RadarFrame& frame, std::vector<uint8_t>& out);

// CODV WeaponId 转接收端 weaponIdLookup 索引。
uint8_t MapWeaponIdToProtocol(int codv_weapon_id);

// CODV HeroId → 接收端 heroIdLookup 索引。
uint8_t MapHeroIdToProtocol(int codv_hero_id);

// LevelMapCodeNameHash → MapId (ZEN 同款哈希查表)。未识别返回 MapId::Unknown。
MapId DetectMapFromHash(uint32_t level_map_code_name_hash);

// 把 UWorld 名匹配到 MapId(大小写不敏感 substring)。未识别返回 MapId::Unknown。
// 当哈希查表未命中时做兜底(如 Ascent 不在 ZEN 哈希表中)。
MapId DetectMapFromWorldName(const std::string& world_name);

// MapId 对应的 LevelBuildDataId 首 DWORD，也是本地模型文件名使用的 key。
// Unknown 返回 0。
uint32_t MapBuildKey(MapId map_id);
MapId DetectCurrentMap();

} // namespace titan::radar
