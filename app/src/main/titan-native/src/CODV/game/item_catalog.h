#pragma once
#include "types.h"
#include "../state/cheat_state.h"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

enum class ESkillItemKind : uint8_t {
    None = 0,
    Destroyable = 1,
    Flash = 2,
    Damage = 3,
    Utility = 4,
    Smoke = 5,
    IsoBall = 6,
    ExpBall = 7,
    PickupWeapon = 8,
};

struct ItemClassMatch {
    const char* display_name = nullptr;
    uint32_t color = 0;
    ESkillItemKind kind = ESkillItemKind::None;
    // 与 display_name/kind 在同一遍表扫描里得出。语义等价于对同一个字符串调用
    // SmokeLifetimeSeconds() —— 注意它选的是"命中的最长 lifetime>0 项", 与
    // display_name 选的"最长 classify 项"是两套独立取胜规则 (表里有两行
    // classify=false 的 Explosion_C 短串兜底专门只供 lifetime 用), 所以必须
    // 各自跟一个 best, 不能拿 classify 的 best 顺手读它的 lifetime 字段。
    float smoke_lifetime_seconds = 0.0f;

    explicit operator bool() const { return display_name != nullptr; }
};

// DisplayName 的绘制分类。ShouldDrawWorldItem 原先每 item 每帧跑最多 57 次
// strcmp 来回答这个问题；名字在 item 生命周期内只在 DisplayName 变更时才变,
// 所以入库时算一次存进 FItemData::NameCategory, 绘制侧只读枚举。
enum class EItemNameCategory : uint8_t {
    Default = 0,   // → world_cfg.draw_material
    Spike = 1,     // "爆能器"
    Throwable = 2, // → world_cfg.draw_throwable_projectile
    ReconTrap = 3, // → world_cfg.draw_hack_pc
    Special = 4,   // → world_cfg.draw_code_door
};

EItemNameCategory ClassifyItemName(const char* display_name);

// Spike 分类:
//  None                = 非 spike item
//  InventoryOrDropped  = 掉落/背包 spike (Model_ITEM_SPIKE_Bomb_C / BP_PickUp_Spike_C 等)
//  Planted             = 已种下 spike actor class
enum class SpikeStage : uint8_t {
    None = 0,
    InventoryOrDropped = 1,
    Planted = 2,
};

// 字符串判定本体。只在入库/改名时调用一次, 结果落在 FItemData::SpikeStageCached。
SpikeStage ComputeSpikeStage(const FItemData& item);
inline SpikeStage GetSpikeStage(const FItemData& item) {
    return static_cast<SpikeStage>(item.SpikeStageCached);
}
inline bool IsSpike(const FItemData& item) {
    return item.SpikeStageCached != 0;
}

bool MatchItemClass(const std::string& class_name, ItemClassMatch& out_match);
bool IsSpikePlantedClassName(const std::string& ClassName);
bool HasWorldSkillAimCandidates(const AimWeaponCheats& aim);
bool AllowWorldSkillAimItem(const FItemData& item, const AimWeaponCheats& aim);
bool IsAgentUltimateWeaponItem(const FItemData& item);
bool ResolveAgentUltimateAimGroup(const FItemData& item, EWeaponAimGroup& out_group);
bool ShouldDrawWorldItem(const FItemData& item, const WorldCheats& world_cfg, const SkillCheats& skill_cfg);
float SmokeLifetimeSeconds(const std::string& ClassName);
const char* WeaponNameFromId(int WeaponId);
