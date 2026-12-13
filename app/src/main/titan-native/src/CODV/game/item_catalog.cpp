#include "item_catalog.h"
#include "id_catalog.h"
#include "ImGui/imgui.h"
#include <algorithm>
#include <cstring>
#include <iterator>

namespace {

struct ItemPattern {
    const char* pattern;
    const char* DisplayName;
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
    ESkillItemKind kind;
    float smoke_lifetime_seconds = 0.0f;
    bool classify = true;
};

constexpr ItemPattern kItemPatterns[] = {
    // 精确技能类名表。必须放在短串兜底前，避免 AGT_* 短串误分类。
    {"BP_AGT_CY_C_Trapwire_Gear_C", "绊线", 255, 80, 80, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_CY_C_Trapwire_C", "绊线", 255, 80, 80, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_CY_E_Spycam_C", "摄像头", 220, 220, 80, 255, ESkillItemKind::Destroyable},
    {"GAA_AGT_RE_C_BulletActor_C", "致盲眼", 255, 100, 255, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_SO_C_UAV_C", "无人机", 50, 200, 255, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_SO_E_ArrowBulletActor_C", "探测箭", 70, 200, 255, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_RA_C_Robot_v2_C", "炸弹车", 255, 130, 50, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_SK_Q_Wolf_C", "狼", 50, 200, 255, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_SK_X_Jelly_C", "追猎", 255, 130, 50, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_KI_C_BulletActor_C", "蜂群手雷", 255, 130, 130, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_KI_E_Robot_C", "炮台机器人", 255, 130, 130, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_KI_Q_Robot_C", "哨兵机器人", 255, 130, 130, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_KI_X_Bomb_C", "全面封锁装置", 255, 130, 130, 255, ESkillItemKind::Destroyable},
    {"GAA_AGT_YO_E_TransportTarget_C", "夜露传送锚点", 130, 130, 255, 255, ESkillItemKind::Destroyable},
    {"Robot_AGT_CH_C_C", "侦查器", 255, 80, 80, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_CH_E_TeleportActor_C", "钱包传送锚点", 130, 130, 255, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_GE_E_DizzyBulletActor_C", "丢丢", 255, 200, 130, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_GE_Q_WingMan_C", "皮蛋", 50, 200, 255, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_GE_X_Thrash_C", "鲨鲨", 255, 100, 255, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_KA_E_BulletActor_C", "KO探针", 255, 130, 130, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_FA_C_Prowler_C", "黑梦狗", 255, 100, 255, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_FA_E_Haunt_C", "黑梦眼", 50, 200, 255, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_DE_Q_SonicSensor_C", "监听器", 70, 200, 255, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_TE_C_StealthDrone_C", "爬虫", 255, 130, 130, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_VY_C_BulletActor_C", "荆刺", 255, 80, 80, 255, ESkillItemKind::Destroyable},
    // 可摧毁道具自瞄目标 (曾被误归为"闪光")。
    {"BP_AGT_VY_E_FlowerActor_C", "毒花", 255, 80, 80, 255, ESkillItemKind::Destroyable},

    {"BP_AGT_SK_E_HawkCharacter_C", "闪光", 255, 255, 100, 255, ESkillItemKind::Flash},
    {"BP_AGT_BR_Q_BulletActor_C", "闪光", 255, 255, 100, 255, ESkillItemKind::Flash},
    {"BP_AGT_PH_Q_Projectile2_C", "闪光", 255, 255, 100, 255, ESkillItemKind::Flash},
    {"GAA_AGT_YO_Q_Bullet_C", "闪光", 255, 255, 100, 255, ESkillItemKind::Flash},
    {"BP_AGT_KA_Q_BulletActor_C", "闪光", 255, 255, 100, 255, ESkillItemKind::Flash},

    {"Actor_AGT_PH_E_Bullet_v2_C", "火球", 255, 120, 30, 255, ESkillItemKind::Damage},
    {"BP_AGT_SO_Q_ArrowBulletActor_C", "雷击箭", 255, 180, 50, 255, ESkillItemKind::Damage},
    {"BP_AGT_BS_Q_BulletActor_C", "燃烧弹", 255, 120, 30, 255, ESkillItemKind::Damage},
    {"BP_AGT_RA_E_BulletActor_v2_C", "手雷", 255, 180, 50, 255, ESkillItemKind::Damage},
    {"BP_Actor_AGT_RA_X_Bullet_v2_C", "小心火箭!!!", 255, 80, 40, 255, ESkillItemKind::Damage},
    {"GA_AGT_VI_C_Bullet_C", "毒液", 100, 255, 100, 255, ESkillItemKind::Damage},
    {"BP_AGT_BR_C_BulletActor_C", "小心爆破!!!", 255, 80, 40, 255, ESkillItemKind::Damage},
    {"BP_AGT_GE_C_MoshPitBulletActor_C", "嗨宝", 80, 220, 120, 255, ESkillItemKind::Damage},
    {"BP_AGT_KA_C_BulletActor_C", "KO手雷", 255, 180, 50, 255, ESkillItemKind::Damage},
    {"BP_AGT_FA_Q_BulletActor", "黑梦捆", 255, 100, 255, 255, ESkillItemKind::Damage},

    {"GAA_AGT_CY_Q_BulletActor_C", "囚笼", 130, 130, 255, 255, ESkillItemKind::Utility},
    {"BP_AGT_CY_Q_BulletActor_C", "囚笼", 130, 130, 255, 255, ESkillItemKind::Utility},
    {"GAA_AGT_PH_X_RebirthMarker_C", "火男开大点", 255, 120, 30, 255, ESkillItemKind::Utility},
    {"BP_AGT_WA_E_EndPoint_C", "幻棱回溯点", 130, 130, 255, 255, ESkillItemKind::Utility},
    {"BP_AGT_IS_X_ArenaLineCapture_C", "壹决大招点", 200, 100, 255, 255, ESkillItemKind::Utility},
    {"BP_AGT_SA_Q_SlowOrbGroundActor_C", "减速", 80, 220, 255, 255, ESkillItemKind::Utility},
    {"BP_AGT_SA_C_IceWallBlock_C", "冰墙", 120, 230, 255, 255, ESkillItemKind::Utility},
    {"BP_AGT_DE_C_WallActors_C", "钢索墙", 120, 230, 255, 255, ESkillItemKind::Utility},
    {"BP_AGT_VY_Q_BulletActor_C", "隔断", 130, 130, 255, 255, ESkillItemKind::Utility},
    {"BP_AGT_OM_Q_BulletActor_C", "小心推黑!!!", 200, 200, 200, 255, ESkillItemKind::Utility},
    {"GAA_AGT_YO_C_FakePlayer_C", "夜露假人", 255, 200, 130, 255, ESkillItemKind::Utility},

    {"Actor_AGT_CL_E_Explosion_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke, 14.5f},
    {"BP_AGT_OM_E_BulletActor_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke, 16.5f},
    {"GAA_AGT_AS_E_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke, 15.0f},
    {"BP_AGT_BS_E_SmokeActor_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke, 20.0f},
    {"BP_AGT_VI_Q_Explosion_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke, 14.5f},

    // Current 1.24 runtime name confirmed from a live shoot-ball instance.
    // Keep the legacy prefixes for older builds.
    {"BP_AGT_IS_E_ShootBall_C", "小球", 200, 100, 255, 255, ESkillItemKind::IsoBall},
    {"BP_AGT_IS_E_ShlSeconds", "小球", 200, 100, 255, 255, ESkillItemKind::IsoBall},
    {"BP_AGT_IS_E_Sh", "小球", 200, 100, 255, 255, ESkillItemKind::IsoBall},
    {"ITEM_AbilityEnergy_InterationaArea_C", "经验球", 0, 220, 255, 255, ESkillItemKind::ExpBall},
    {"BP_Pickup_Weapon_Base_C", "掉落武器", 255, 230, 170, 255, ESkillItemKind::PickupWeapon},

    // 旧版/跨版本短串兜底，保留在精确类名后。
    // Keep exact names first, then accept version/package suffixes used by
    // live builds (for example _Inst_C or numbered variants).
    {"Model_ITEM_SPIKE_Bomb_New_C", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"Model_ITEM_SPIKE_Bomb_C", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"BP_PickUp_Spike_C", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"Model_ITEM_SPIKE_Bomb", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"BP_PickUp_Spike", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"BP_SpikeActor", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"BP_SpikeActor_C", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"BP_Spike_C", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"SpikeActor", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"SpikeActor_C", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"Spike_Bomb", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"Spike_Bomb_C", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"PlacedSpike", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"PlantSpike", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"SpikeDevice", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    // Some builds add an agent/package prefix to the planted actor name.
    // Keep this generic fallback after the exact pickup/actor patterns.
    {"Spike", "爆能器", 255, 60, 60, 255, ESkillItemKind::None},
    {"AbilityEnergy", "经验球", 0, 220, 255, 255, ESkillItemKind::ExpBall},
    {"ExperienceOrb", "经验球", 0, 220, 255, 255, ESkillItemKind::ExpBall},
    {"PickupWeapon", "掉落武器", 255, 230, 170, 255, ESkillItemKind::PickupWeapon},

    {"AGT_SA_Q_SlowOrbGroundActor", "减速", 80, 220, 255, 255, ESkillItemKind::Utility},
    {"AGT_SA_C_IceWallBlock", "冰墙", 120, 230, 255, 255, ESkillItemKind::Utility},
    {"BlazeWall", "火墙", 255, 120, 30, 255, ESkillItemKind::Damage},
    {"ProjectileLineGroundDecalActor", "火", 255, 120, 30, 255, ESkillItemKind::Damage},
    {"AGT_PH_Bullet", "火球", 255, 120, 30, 255, ESkillItemKind::Damage},
    {"AGT_BS_Q_Bullet", "燃烧弹", 255, 120, 30, 255, ESkillItemKind::Damage},
    {"AGT_RA_E_Bullet", "手雷", 255, 180, 50, 255, ESkillItemKind::Damage},
    {"AGT_KI_C_Bullet", "蜂群手雷", 255, 130, 130, 255, ESkillItemKind::Destroyable},
    {"AGT_KA_C_Bullet", "KO手雷", 255, 180, 50, 255, ESkillItemKind::Damage},
    {"AGT_RA_Q_Bullet", "炸药包", 255, 180, 50, 255, ESkillItemKind::Damage},
    {"Patch_Aggrobot_C_ExplodeyPatch_C", "炸药包", 255, 180, 50, 255, ESkillItemKind::Damage},

    {"SmokeManager", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke},
    {"SmokeZone", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke},
    {"WorldSmoke", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke},
    {"SmokeActor", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke},
    {"AGT_VI_Q_Bullet", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke},
    {"AGT_OM_Q_Bullet", "小心推黑!!!", 200, 200, 200, 255, ESkillItemKind::Utility},
    {"Patch_Pandemic_X.Circular_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke},
    {"Projectile_Wushu_4_Smoke_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke},
    {"GameObject_Wushu_4_ _SmokeZone_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke},
    {"GameObject_Mage_E_WorIdSmoke_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke},
    {"GameObject_Mage_E_WorldSmoke_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke},
    {"GameObject_Sarge_4_SmokeManager_Production_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke},
    {"GameObject_Sarge_4_Smoke_ProductionNEW_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke},
    // Explosion_C / Exploseion_C 短串兜底: 用于 SmokeLifetimeSeconds 兜底命中，不改分类。
    {"Explosion_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke, 14.5f, false},
    {"Exploseion_C", "烟雾", 180, 180, 180, 255, ESkillItemKind::Smoke, 14.5f, false},

    {"AGT_SO_E_", "探测箭", 70, 200, 255, 255, ESkillItemKind::Destroyable},
    {"BP_AGT_SO_E_ArrowBull", "探测箭", 70, 200, 255, 255, ESkillItemKind::Destroyable},
    {"AGT_SO_C_UAV", "无人机", 50, 200, 255, 255, ESkillItemKind::Destroyable},
    {"AGT_SK_Q_Wolf", "狼", 50, 200, 255, 255, ESkillItemKind::Destroyable},
    {"AGT_FA_E_Haunt", "黑梦眼", 50, 200, 255, 255, ESkillItemKind::Destroyable},
    {"AGT_GE_Q_WingMan", "皮蛋", 50, 200, 255, 255, ESkillItemKind::Destroyable},
    {"Spycam", "摄像头", 220, 220, 80, 255, ESkillItemKind::Destroyable},
    {"Trapwire", "绊线", 255, 80, 80, 255, ESkillItemKind::Destroyable},
    {"Robot_AGT_CH", "侦查器", 255, 80, 80, 255, ESkillItemKind::Destroyable},
    {"AGT_KI_X_Equip", "炮台", 255, 130, 130, 255, ESkillItemKind::Destroyable},
    {"AGT_RA_Robot", "炸弹车", 255, 130, 50, 255, ESkillItemKind::Destroyable},
    {"AGT_RA_C_Robot", "炸弹车", 255, 130, 50, 255, ESkillItemKind::Destroyable},

    {"AGT_VI_C_Bullet", "毒液", 100, 255, 100, 255, ESkillItemKind::Damage},
    {"MoshPitBullet", "嗨宝", 80, 220, 120, 255, ESkillItemKind::Damage},
    {"AGT_PH_Q_Projectile", "闪光", 255, 255, 100, 255, ESkillItemKind::Flash},
    {"AGT_SK_E_Equip", "闪光", 255, 255, 100, 255, ESkillItemKind::Flash},
    {"AGT_YO_Q_Bullet", "闪光", 255, 255, 100, 255, ESkillItemKind::Flash},
    {"AGT_KA_E_Equip", "闪光", 255, 255, 100, 255, ESkillItemKind::Flash},
    {"AGT_KA_Q_Bullet", "闪光", 255, 255, 100, 255, ESkillItemKind::Flash},
    {"HawkCharacter", "闪光", 255, 255, 100, 255, ESkillItemKind::Flash},
    {"AGT_RE_C_Bullet", "致盲眼", 255, 100, 255, 255, ESkillItemKind::Destroyable},
    {"AGT_FA_C_Prowler", "黑梦狗", 255, 100, 255, 255, ESkillItemKind::Destroyable},

    {"TransportTarget", "夜露传送锚点", 130, 130, 255, 255, ESkillItemKind::Destroyable},
    {"TeleportActor", "钱包传送锚点", 130, 130, 255, 255, ESkillItemKind::Destroyable},
    {"RecallInteract", "丢丢", 255, 200, 130, 255, ESkillItemKind::Utility},
    {"FakePlayer", "夜露假人", 255, 200, 130, 255, ESkillItemKind::Utility},
    {"AGT_GE_X_Thrash", "鲨鲨", 255, 100, 255, 255, ESkillItemKind::Destroyable},
    {"BP_SG_WP_AGT_CH_X_C", "钱包大招狙", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"GA_AG_WP_AGT_CH_X_C", "钱包大招狙", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"AGT_CH_X_Weapon", "钱包大招", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"AGT_CH_X_Equip", "钱包大招", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"GA_AGT_CH_X_Equip", "钱包大招", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"AGT_JE_X_Weapon", "杰特大招", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"AGT_JE_X_Equip", "杰特大招", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"GA_AGT_JE_C_Equip", "杰特技能", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"GA_AGT_JE_E_Equip", "杰特技能", 255, 100, 255, 255, ESkillItemKind::Utility},
    // 霓虹加速(High Gear / Sprint)**不是**大招 —— 大招 Overdrive 的武器类只有
    // ACVAbility_AGT_NE_X_Weapon。核对过 1.23 SDK 里全部 AGT_NE 符号 = {C_Wall,
    // C_WallComponent, X_Weapon}, 运行态 dump 里全部 AGT_NE 字符串 =
    // {BP_AGT_NE_C_Wall_Actor_C, Actor_AGT_NE_Q_Bullet_v2_C} —— 两处都**没有**
    // Sprint 这个类, 原来那条 GA_AGT_NE_X_Sprint_C 是无出处的猜测, 却把 Sprint 归进
    // "霓虹大招" → 命中 IsAgentUltimateWeaponItem 白名单 → 手持分组被顶成 Other,
    // 正是用户反馈的"加速被判定成大招"。这里保留两条同名但**改标"霓虹加速"**的兜底
    // (Utility 而非大招, 不进白名单), 子串收短到不带 GA_/_C 前后缀, BP_/GA_/GAA_ 各
    // 前缀变体都能命中; MatchItemClass 取最长匹配, AGT_NE_X_Sprint(15) 长于
    // AGT_NE_X_Equip(14), 所以 X 槽的 Sprint actor 不会再被 Equip 那条抢走。
    {"AGT_NE_E_Sprint", "霓虹加速", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"AGT_NE_X_Sprint", "霓虹加速", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"AGT_NE_X_Weapon", "霓虹大招", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"AGT_NE_X_Equip", "霓虹大招", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"AGT_JE_Q_Equip", "杰特技能", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"AGT_JE_E_Motion", "杰特位移", 255, 100, 255, 255, ESkillItemKind::Utility},
    {"AGT_IS_X_Arena", "壹决大招点", 200, 100, 255, 255, ESkillItemKind::Utility},
};

// anonx sub_4D7988 的世界技能自瞄使用独立的 26 项 destroyable 白名单，
// 不能直接复用 ESP/世界物资的宽泛短串分类，否则新增 Utility 或兜底规则会
// 意外扩大自瞄目标集合。
constexpr const char* kDestroyableAimPatterns[] = {
    "BP_AGT_CY_C_Trapwire_Gear_C",
    "BP_AGT_CY_C_Trapwire_C",
    "BP_AGT_CY_E_Spycam_C",
    "GAA_AGT_RE_C_BulletActor_C",
    "BP_AGT_SO_C_UAV_C",
    "BP_AGT_SO_E_ArrowBulletActor_C",
    "BP_AGT_RA_C_Robot_v2_C",
    "BP_AGT_SK_Q_Wolf_C",
    "BP_AGT_SK_X_Jelly_C",
    "BP_AGT_KI_C_BulletActor_C",
    "BP_AGT_KI_E_Robot_C",
    "BP_AGT_KI_Q_Robot_C",
    "BP_AGT_KI_X_Bomb_C",
    "GAA_AGT_YO_E_TransportTarget_C",
    "Robot_AGT_CH_C_C",
    "BP_AGT_CH_E_TeleportActor_C",
    "BP_AGT_GE_E_DizzyBulletActor_C",
    "BP_AGT_GE_Q_WingMan_C",
    "BP_AGT_GE_X_Thrash_C",
    "BP_AGT_KA_E_BulletActor_C",
    "BP_AGT_FA_C_Prowler_C",
    "BP_AGT_FA_E_Haunt_C",
    "BP_AGT_DE_Q_SonicSensor_C",
    "BP_AGT_TE_C_StealthDrone_C",
    "BP_AGT_VY_C_BulletActor_C",
    "BP_AGT_VY_E_FlowerActor_C",
};

constexpr const char* kIsoBallAimPatterns[] = {
    "BP_AGT_IS_E_ShootBall_C",
};

template <size_t N>
bool ItemNameMatchesAnyAimPattern(const FItemData& item, const char* const (&patterns)[N]) {
    for (const char* pattern : patterns) {
        if ((!item.ClassName.empty() && item.ClassName.find(pattern) != std::string::npos) ||
            (!item.ModelName.empty() && item.ModelName.find(pattern) != std::string::npos)) {
            return true;
        }
    }
    return false;
}

inline bool is_throwable_name(const char* name) {
    return strcmp(name, "手雷") == 0
        || strcmp(name, "炸药包") == 0
        || strcmp(name, "烟雾弹") == 0
        || strcmp(name, "闪光") == 0
        || strcmp(name, "闪") == 0
        || strcmp(name, "火球") == 0
        || strcmp(name, "火墙") == 0
        || strcmp(name, "火") == 0
        || strcmp(name, "雷击箭") == 0
        || strcmp(name, "燃烧弹") == 0
        || strcmp(name, "小心火箭!!!") == 0
        || strcmp(name, "小心爆破!!!") == 0
        || strcmp(name, "KO手雷") == 0
        || strcmp(name, "黑梦捆") == 0
        || strcmp(name, "冰球") == 0
        || strcmp(name, "冰墙") == 0
        || strcmp(name, "炸弹车") == 0
        || strcmp(name, "毒液") == 0
        || strcmp(name, "毒气") == 0
        || strcmp(name, "沼泽") == 0
        || strcmp(name, "嗨宝") == 0
        || strcmp(name, "致盲眼") == 0;
}

inline bool is_recon_trap_name(const char* name) {
    return strcmp(name, "摄像头") == 0
        || strcmp(name, "无人机") == 0
        || strcmp(name, "探测箭") == 0
        || strcmp(name, "侦查器") == 0
        || strcmp(name, "侦查机") == 0
        || strcmp(name, "寻敌箭") == 0
        || strcmp(name, "狼") == 0
        || strcmp(name, "黑梦眼") == 0
        || strcmp(name, "监听器") == 0
        || strcmp(name, "爬虫") == 0
        || strcmp(name, "绊线") == 0
        || strcmp(name, "炮台机器人") == 0
        || strcmp(name, "哨兵机器人") == 0
        || strcmp(name, "侦查狼") == 0
        || strcmp(name, "侦查眼") == 0
        || strcmp(name, "侦查兽") == 0
        || strcmp(name, "陷阱") == 0
        || strcmp(name, "监控") == 0
        || strcmp(name, "炮台") == 0
        || strcmp(name, "假人") == 0
        || strcmp(name, "丢丢") == 0;
}

inline bool is_special_name(const char* name) {
    return strcmp(name, "夜露传送锚点") == 0
        || strcmp(name, "钱包传送锚点") == 0
        || strcmp(name, "火男开大点") == 0
        || strcmp(name, "壹决大招点") == 0
        || strcmp(name, "钢索墙") == 0
        || strcmp(name, "隔断") == 0
        || strcmp(name, "传送门") == 0
        || strcmp(name, "竞技场") == 0
        || strcmp(name, "盖可大招") == 0
        || strcmp(name, "钱包大招") == 0
        || strcmp(name, "钱包大招狙") == 0
        || strcmp(name, "霓虹大招") == 0
        || strcmp(name, "杰特大招") == 0;
}

} // namespace

static bool ShouldDrawSkillKind(ESkillItemKind kind, const SkillCheats& cfg) {
    switch (kind) {
        case ESkillItemKind::Destroyable: return cfg.destroyable;
        case ESkillItemKind::Flash: return cfg.flash;
        case ESkillItemKind::Damage: return cfg.damage;
        case ESkillItemKind::Utility: return cfg.utility;
        case ESkillItemKind::Smoke: return cfg.smoke;
        case ESkillItemKind::IsoBall: return cfg.iso_ball;
        case ESkillItemKind::ExpBall: return cfg.exp_ball;
        case ESkillItemKind::PickupWeapon: return cfg.pickup_weapon;
        default: return false;
    }
}

bool MatchItemClass(const std::string& class_name, ItemClassMatch& out_match) {
    out_match = {};
    // 一遍扫描同时挑两个 best: classify 项 (决定 DisplayName/颜色/kind) 与
    // lifetime>0 项 (决定烟雾寿命)。此前后者是 SmokeLifetimeSeconds() 对同一
    // 张表的第二次独立扫描, 每个 item 每次入库要走两遍 135 条 substring find。
    const ItemPattern* best = nullptr;
    size_t best_len = 0;
    const ItemPattern* best_lifetime = nullptr;
    size_t best_lifetime_len = 0;
    for (const auto& pattern : kItemPatterns) {
        const size_t pattern_len = std::char_traits<char>::length(pattern.pattern);
        const bool classify_candidate = pattern.classify && pattern_len > best_len;
        const bool lifetime_candidate =
            pattern.smoke_lifetime_seconds > 0.0f && pattern_len > best_lifetime_len;
        if (!classify_candidate && !lifetime_candidate) {
            continue;
        }
        if (class_name.find(pattern.pattern) == std::string::npos) {
            continue;
        }
        if (classify_candidate) {
            best = &pattern;
            best_len = pattern_len;
        }
        if (lifetime_candidate) {
            best_lifetime = &pattern;
            best_lifetime_len = pattern_len;
        }
    }
    if (best_lifetime) {
        out_match.smoke_lifetime_seconds = best_lifetime->smoke_lifetime_seconds;
    }
    if (best) {
        out_match.display_name = best->DisplayName;
        out_match.color = IM_COL32(best->r, best->g, best->b, best->a);
        out_match.kind = best->kind;
        return true;
    }
    return false;
}

bool IsSpikePlantedClassName(const std::string& ClassName) {
    if (ClassName.find("PickUp") != std::string::npos ||
        ClassName.find("Pickup") != std::string::npos) {
        return false;
    }
    return ClassName.find("Model_ITEM_SPIKE_Bomb") != std::string::npos ||
           ClassName.find("BP_Spike") != std::string::npos ||
           ClassName.find("SpikeActor") != std::string::npos ||
           ClassName.find("Spike_Bomb") != std::string::npos ||
           ClassName.find("PlacedSpike") != std::string::npos ||
           ClassName.find("PlantSpike") != std::string::npos ||
           ClassName.find("SpikeDevice") != std::string::npos ||
           ClassName.find("Spike") != std::string::npos;
}

namespace {
inline bool ContainsSpikeSubstr(const std::string& s) {
    return s.find("BP_PickUp_Spike") != std::string::npos ||
           s.find("Spike") != std::string::npos;
}
} // namespace

SpikeStage ComputeSpikeStage(const FItemData& item) {
    // ClassName is the actor's identity; ModelName can describe a reused
    // visual asset. Resolve an explicit class first, then use the model.
    const auto pickup_name = [](const std::string& name) {
        return name.find("Spike") != std::string::npos &&
            (name.find("PickUp") != std::string::npos ||
             name.find("Pickup") != std::string::npos);
    };
    if (pickup_name(item.ClassName)) {
        return SpikeStage::InventoryOrDropped;
    }
    if (IsSpikePlantedClassName(item.ClassName)) {
        return SpikeStage::Planted;
    }
    if (pickup_name(item.ModelName)) {
        return SpikeStage::InventoryOrDropped;
    }
    // 已种爆能器: Model_ITEM_SPIKE_Bomb 的包名变体均走 planted 状态。
    if (IsSpikePlantedClassName(item.ModelName)) return SpikeStage::Planted;
    // 2) 掉落/未安装爆能器: DisplayName == "爆能器" 或类名/模型名含拾取类名。
    if (item.DisplayName == "爆能器" ||
        ContainsSpikeSubstr(item.ClassName) ||
        ContainsSpikeSubstr(item.ModelName)) {
        return SpikeStage::InventoryOrDropped;
    }
    return SpikeStage::None;
}

bool HasWorldSkillAimCandidates(const AimWeaponCheats& aim) {
    // aim_ultimate_item 只用于保留本地 held-ultimate fallback 探测数据，
    // 不是锁定世界中的大招/技能 actor。世界技能物只接受显式候选开关。
    return aim.enabled && (aim.aim_destroyable_props || aim.aim_iso_ball);
}

bool AllowWorldSkillAimItem(const FItemData& item, const AimWeaponCheats& aim) {
    if (!HasWorldSkillAimCandidates(aim)) {
        return false;
    }
    // 人物大招类仅用于识别本地“手持大招模式”，绝不能作为世界坐标目标。
    if (IsAgentUltimateWeaponItem(item)) {
        return false;
    }
    switch (static_cast<ESkillItemKind>(item.SkillKind)) {
        case ESkillItemKind::Destroyable:
            // Destructible props remain enemy-only. Training-range shoot balls
            // are owned by the local pawn and use their own explicit option.
            return item.TeamSide == 1 && aim.aim_destroyable_props &&
                   ItemNameMatchesAnyAimPattern(item, kDestroyableAimPatterns);
        case ESkillItemKind::IsoBall:
            return aim.aim_iso_ball &&
                   ItemNameMatchesAnyAimPattern(item, kIsoBallAimPatterns);
        default:
            return false;
    }
}

bool IsAgentUltimateWeaponItem(const FItemData& item) {
    // MatchItemClass 已把这些 ClassName 都归到 Utility+对应 DisplayName;
    // 这里只需 kind==Utility 后按 DisplayName 断言即可,不再重复扫 Class 子串。
    if (static_cast<ESkillItemKind>(item.SkillKind) != ESkillItemKind::Utility) {
        return false;
    }
    return item.DisplayName == "钱包大招" ||
           item.DisplayName == "钱包大招狙" ||
           item.DisplayName == "杰特大招" ||
           item.DisplayName == "霓虹大招";
}

bool ResolveAgentUltimateAimGroup(const FItemData& item, EWeaponAimGroup& out_group) {
    if (!IsAgentUltimateWeaponItem(item)) {
        return false;
    }
    // The reference implementation routes every active character ultimate to
    // AimOther. Mapping Jett/Neon/Chamber to rifle/sniper bypasses the visible
    // "大招" toggle whenever those ordinary weapon groups are enabled.
    out_group = EWeaponAimGroup::Other;
    return true;
}

EItemNameCategory ClassifyItemName(const char* display_name) {
    if (display_name == nullptr || display_name[0] == '\0') {
        return EItemNameCategory::Default;
    }
    if (strcmp(display_name, "爆能器") == 0) return EItemNameCategory::Spike;
    if (is_throwable_name(display_name)) return EItemNameCategory::Throwable;
    if (is_recon_trap_name(display_name)) return EItemNameCategory::ReconTrap;
    if (is_special_name(display_name)) return EItemNameCategory::Special;
    return EItemNameCategory::Default;
}

bool ShouldDrawWorldItem(const FItemData& item, const WorldCheats& world_cfg, const SkillCheats& skill_cfg) {
    const auto kind = static_cast<ESkillItemKind>(item.SkillKind);
    if (kind == ESkillItemKind::Smoke &&
        item.bSmokeLifetimeValid &&
        item.SmokeRemainingTime <= 0.0f) {
        return false;
    }
    if (kind != ESkillItemKind::None && ShouldDrawSkillKind(kind, skill_cfg)) {
        return true;
    }

    // NameCategory 在 item 入库/DisplayName 变更时算一次 (ClassifyItemName),
    // 绘制侧不再每帧跑最多 57 次 strcmp。
    switch (static_cast<EItemNameCategory>(item.NameCategory)) {
        case EItemNameCategory::Spike:
            // The visible "draw spike" switch owns dropped/unplanted markers.
            // Planted actors are routed to DrawSpikeStatusLabel separately.
            return world_cfg.draw_spike;
        case EItemNameCategory::Throwable:
            return world_cfg.draw_throwable_projectile;
        case EItemNameCategory::ReconTrap:
            return world_cfg.draw_hack_pc;
        case EItemNameCategory::Special:
            return world_cfg.draw_code_door;
        case EItemNameCategory::Default:
            break;
    }
    return world_cfg.draw_material;
}

float SmokeLifetimeSeconds(const std::string& ClassName) {
    // ClassName 路径已由 MatchItemClass 在同一遍扫描里给出
    // (ItemClassMatch::smoke_lifetime_seconds)。这里只剩 ModelName 兜底一个调用者。
    const ItemPattern* best = nullptr;
    size_t best_len = 0;
    for (const auto& pattern : kItemPatterns) {
        if (pattern.smoke_lifetime_seconds <= 0.0f) {
            continue;
        }
        const size_t pattern_len = std::char_traits<char>::length(pattern.pattern);
        if (pattern_len <= best_len) {
            continue;
        }
        if (ClassName.find(pattern.pattern) != std::string::npos) {
            best = &pattern;
            best_len = pattern_len;
        }
    }
    return best ? best->smoke_lifetime_seconds : 0.0f;
}

const char* WeaponNameFromId(int WeaponId) {
    return codv::id_catalog::LookupWeaponDisplayName(WeaponId);
}
