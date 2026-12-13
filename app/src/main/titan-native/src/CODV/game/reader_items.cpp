#include "reader.h"

#include "reader_detail.h"

#include "game_state.h"
#include "ue4/FNamePool.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <cmath>

using namespace codv::reader_detail;

namespace {

bool IsDamageSkillItem(const FItemData& item) {
    return static_cast<ESkillItemKind>(item.SkillKind) == ESkillItemKind::Damage;
}

bool IsSmokeSkillItem(const FItemData& item) {
    return static_cast<ESkillItemKind>(item.SkillKind) == ESkillItemKind::Smoke;
}

bool IsIsoBallSkillItem(const FItemData& item) {
    return static_cast<ESkillItemKind>(item.SkillKind) == ESkillItemKind::IsoBall;
}

bool IsPickupWeaponItem(const FItemData& item) {
    return static_cast<ESkillItemKind>(item.SkillKind) == ESkillItemKind::PickupWeapon;
}

bool IsBombCarSkillItem(const FItemData& item) {
    constexpr const char* kClassName = "BP_AGT_RA_C_Robot_v2_C";
    return item.ClassName.find(kClassName) != std::string::npos ||
           item.ModelName.find(kClassName) != std::string::npos;
}

bool TryReadInactiveActorFlags(BaseRW* drv, uintptr_t actor, bool& inactive) {
    inactive = false;
    namespace AC = UE4::Offsets::AActor;
    constexpr size_t kFlagSpan = AC::ActorFlags65 - AC::bHidden + 1;
    uint8_t flags[kFlagSpan]{};
    if (!drv->readv(actor + AC::bHidden, flags, sizeof(flags))) {
        return false;
    }
    inactive = (flags[0] & AC::bHiddenMask) != 0 ||
               (flags[kFlagSpan - 1] & AC::bBeingDestroyedMask) != 0;
    return true;
}

bool HasInactiveActorFlags(BaseRW* drv, uintptr_t actor) {
    bool inactive = false;
    return TryReadInactiveActorFlags(drv, actor, inactive) && inactive;
}

bool RefreshSpikePickupVisibility(BaseRW* drv, uintptr_t actor, FItemData& item) {
    if (GetSpikeStage(item) != SpikeStage::InventoryOrDropped) return true;
    bool inactive = false;
    const bool flags_read = TryReadInactiveActorFlags(drv, actor, inactive);
    item.bSpikeVisible = flags_read && !inactive;
    return item.bSpikeVisible;
}

float ResolveSmokeLifetimeSeconds(const FItemData& item) {
    // ClassName 那一遍表扫描已经在 MatchItemClass 里做过, 结果存在
    // SmokeLifetimeFromClass; 这里只在它没命中时才为 ModelName 扫一遍表。
    float seconds = item.SmokeLifetimeFromClass;
    if (seconds <= 0.0f && item.ModelName != item.ClassName) {
        seconds = SmokeLifetimeSeconds(item.ModelName);
    }
    if (seconds <= 0.0f && IsSmokeSkillItem(item)) {
        seconds = 20.0f;
    }
    return seconds;
}

bool RefreshSmokeLifetime(FItemData& out) {
    if (!IsSmokeSkillItem(out)) {
        out.bSmokeLifetimeValid = false;
        out.SmokeFirstSeenMs = 0;
        out.SmokeRemainingTime = 0.f;
        out.SmokeTotalTime = 0.f;
        return true;
    }

    const float total = ResolveSmokeLifetimeSeconds(out);
    if (!std::isfinite(total) || total <= 0.0f) {
        out.bSmokeLifetimeValid = false;
        out.SmokeRemainingTime = 0.f;
        out.SmokeTotalTime = 0.f;
        return true;
    }

    const uint64_t now_ms = GameState::NowMs();
    if (out.SmokeFirstSeenMs == 0 || now_ms < out.SmokeFirstSeenMs) {
        out.SmokeFirstSeenMs = now_ms;
    }
    const float elapsed = static_cast<float>(now_ms - out.SmokeFirstSeenMs) * 0.001f;
    const float remaining = total - elapsed;
    out.bSmokeLifetimeValid = true;
    out.SmokeTotalTime = total;
    out.SmokeRemainingTime = remaining > 0.0f ? remaining : 0.0f;
    return remaining > 0.0f;
}

} // namespace

bool FDataReader::IsCharacterActorName(const std::string& name) {
    // 实例名和 class fallback 共用这 3 项精确名。宽泛 Character 子串会把
    // HawkCharacter 等技能 NPC 吃进角色链。
    return name == "BP_PlayerCharacter_C"
        || name == "BP_TrainingRobot_C"
        || name == "BP_SimpleTrainingRobot_C";
}

bool FDataReader::IsTrainingRobotName(const std::string& name) {
    return name.find("TrainingRobot") != std::string::npos;
}

uintptr_t FDataReader::ReadActorClassPtr(BaseRW* drv, uintptr_t actor) {
    if (!IsValidPtr(actor)) {
        return 0;
    }
    const uintptr_t cls = drv->read<uintptr_t>(actor + UE4::Offsets::UObject::ClassPrivate);
    return IsValidPtr(cls) ? cls : 0;
}

bool FDataReader::InitializeItemData(
    BaseRW* drv,
    uintptr_t actor,
    FItemData& out,
    const std::string& actor_name_hint,
    const std::string& matched_name,
    const ItemClassMatch& item_match) {
    if (matched_name.empty() || !item_match) {
        return false;
    }

    out.Address = actor;
    if (!IsValidPtr(out.ClassAddress)) {
        out.ClassAddress = ReadActorClassPtr(drv, actor);
    }
    if (!IsValidPtr(out.ClassAddress)) {
        return false;
    }
    out.OwnerAddress = 0;
    out.Owner2Address = 0;
    out.InstigatorAddress = 0;
    out.ResolvedTeamActorAddress = 0;
    out.ResolvedTeamPlayerStateAddress = 0;
    out.ResolvedTeamId = 0;
    out.ModelName = actor_name_hint;
    out.ClassName = matched_name;
    out.DisplayName = item_match.display_name;
    out.Color = item_match.color;
    out.SkillKind = static_cast<uint8_t>(item_match.kind);
    out.NameCategory =
        static_cast<uint8_t>(ClassifyItemName(item_match.display_name));
    out.SpikeStageCached = static_cast<uint8_t>(ComputeSpikeStage(out));
    out.SmokeLifetimeFromClass = item_match.smoke_lifetime_seconds;
    return RefreshItemDynamicData(drv, actor, out);
}

bool FDataReader::RefreshItemDynamicData(BaseRW* drv, uintptr_t actor, FItemData& out) {
    if (!drv || !IsValidPtr(actor) || out.DisplayName.empty()) {
        return false;
    }

    // 游戏侧存活 gate: 读 AActor 基类 1-byte 状态, 隐藏/销毁即返回 false 交给 KnownItems eviction 清掉。
    //   bHidden bit0, bActorIsBeingDestroyed bit4 (1.24 SDK Mask 0x10)。
    // Planted spike has its own timer/defused gate. The dropped pickup has no
    // timer: when picked up it may retain its old readable world position.
    const SpikeStage spike_stage = GetSpikeStage(out);
    if (spike_stage == SpikeStage::InventoryOrDropped) {
        if (!RefreshSpikePickupVisibility(drv, actor, out)) return false;
    } else if (spike_stage == SpikeStage::None) {
        if (HasInactiveActorFlags(drv, actor)) {
            return false;
        }
    }
    if (IsIsoBallSkillItem(out)) {
        uint8_t consumed = 0;
        if (!drv->readv(actor + UE4::Offsets::IsoBallActor::ConsumedSignal,
                        &consumed, sizeof(consumed)) ||
            (consumed & UE4::Offsets::IsoBallActor::ConsumedMask) != 0) {
            return false;
        }
    }
    if (IsBombCarSkillItem(out)) {
        uint8_t active = 0;
        if (!drv->readv(actor + UE4::Offsets::BombCarActor::ActiveSignal,
                        &active, sizeof(active)) ||
            (active & UE4::Offsets::BombCarActor::ActiveMask) == 0) {
            return false;
        }
    }

    out.OwnerAddress = 0;
    out.Owner2Address = 0;
    out.InstigatorAddress = 0;
    out.ResolvedTeamActorAddress = 0;
    out.ResolvedTeamPlayerStateAddress = 0;
    out.ResolvedTeamId = 0;

    if (IsPickupWeaponItem(out)) {
        namespace PK = UE4::Offsets::ASGPickUpWrapperActor;
        //掉落武器
        const int weapon_id = drv->read<int32_t>(actor + PK::ResID);
        const char* weapon_name = WeaponNameFromId(weapon_id);
        if (!weapon_name) {
            return false;
        }
        const int count = drv->read<int32_t>(actor + PK::Count);
        if (count <= 0) {
            return false;
        }
        out.WeaponId = weapon_id;
        if (out.DisplayName != weapon_name) {
            out.DisplayName = weapon_name;
            // DisplayName 被武器名覆盖 → 重算绘制分类 (掉落武器名都落 Default)
            // 与 spike 分类 (DisplayName == "爆能器" 是它的判据之一)。
            out.NameCategory = static_cast<uint8_t>(ClassifyItemName(weapon_name));
            out.SpikeStageCached = static_cast<uint8_t>(ComputeSpikeStage(out));
        }
    } else {
        out.WeaponId = 0;
    }


    // Fuzz RVA E384B4: world position belongs to RootComponent, not actor+0x118.
    Vector3 Position{};
    bool got_position = false;
    Vector3 direct_position{};
    bool got_direct_position = false;
    uintptr_t root = 0;
    if (!got_position) {
        root = drv->read<uintptr_t>(actor + UE4::Offsets::AActor::RootComponent);
        if (IsValidPtr(root)) {
            got_position = ReadVector3(
                drv, root + UE4::Offsets::USceneComponent::WorldLocation, Position);
            if (out.SkillKind != 0 && !IsDamageSkillItem(out)) {
                got_direct_position = ReadVector3(
                    drv,
                    root + UE4::Offsets::USkinnedMeshComponent::DirectPosition,
                    direct_position);
                if (!got_position && got_direct_position) {
                    Position = direct_position;
                    got_position = true;
                }
            }
        }
    }
    if (!got_position) {
        return false;
    }

    out.Address = actor;
    out.Position = Position;
    out.Velocity = {};
    out.bVelocityValid = false;
    const uint64_t now_ms = GameState::NowMs();
    out.LastRefreshMs = now_ms;
    if (!RefreshSmokeLifetime(out)) {
        return false;
    }
    out.AimPosition = {};
    out.bAimPositionValid = false;
    // 1.22 IDA only supplies the control flow: StaticItemData[1] is the actor
    // RootComponent and component+0x1F0 is used by PropAimCandidate. The 1.24
    // SDK confirms RootComponent=0x198 and the same USceneComponent layout,
    // but +0x1F0 is an unreflected private field, so retain WorldLocation as a
    // fallback when that runtime-derived point is not initialized.
    if (got_direct_position) {
        out.AimPosition = direct_position;
        out.bAimPositionValid = true;
    }
    const bool is_haunt = out.ClassName.find("Haunt") != std::string::npos ||
                          out.ModelName.find("Haunt") != std::string::npos;
    if (is_haunt) {
        const uintptr_t aim_component =
            drv->read<uintptr_t>(actor + UE4::Offsets::HauntActor::AimComponent);
        Vector3 haunt_aim{};
        if (IsValidPtr(aim_component) &&
            ReadVector3(drv,
                        aim_component + UE4::Offsets::USceneComponent::WorldLocation,
                        haunt_aim) &&
            haunt_aim.IsFinite() && !haunt_aim.IsZero() &&
            haunt_aim.z > Position.z + 20.0f) {
            out.AimPosition = haunt_aim;
            out.bAimPositionValid = true;
        }
    }
    if (!out.bAimPositionValid && IsDamageSkillItem(out)) {
        const uintptr_t aim_obj =
            drv->read<uintptr_t>(actor + UE4::Offsets::SkillAimOffsets::DamageAimObject);
        if (IsValidPtr(aim_obj)) {
            Vector3 aim_position{};
            if (ReadVector3(drv, aim_obj + UE4::Offsets::SkillAimOffsets::DamageAimPosition,
                            aim_position)) {
                out.AimPosition = aim_position;
                out.bAimPositionValid = true;
            }
        }
    }
    // Spike state is sampled once, after actor discovery, by UpdateSpikeState.
    if (out.SkillKind != 0) {
        codv::skill::TeamResolution resolution{};
        const auto side = SkillTeams.GetSkillPropTeamSide(
            drv, actor, SelfData.TeamId, &resolution);
        out.OwnerAddress = resolution.owner;
        out.Owner2Address = resolution.owner2;
        out.InstigatorAddress = resolution.instigator;
        out.ResolvedTeamActorAddress = resolution.resolved_actor;
        out.ResolvedTeamPlayerStateAddress = resolution.resolved_player_state;
        out.ResolvedTeamId = resolution.team_id;
        out.TeamSide = static_cast<int8_t>(side);
    } else {
        out.TeamSide = -1;
    }
    return true;
}

std::string FDataReader::ReadClassNameByClassPtr(BaseRW* drv, uintptr_t cls) {
    if (!IsValidPtr(cls)) return "";

    // UClass -> FName (offset 0x28)。FNamePool 自带 name-idx 级缓存,
    // 之前 ClassCache 是叠加在 FNamePool 之上的重复层, 已删。
    const int name_idx = drv->read<int>(cls + UE4::Offsets::UClass::NamePrivate);
    std::string name = FNamePool::get_name(drv, static_cast<uint32_t>(name_idx));
    if (name.empty() || name == "None") {
        name = "Class_" + std::to_string(name_idx);
    }
    return name;
}

bool FDataReader::RefreshFlashMotionData(
    BaseRW* drv,
    uintptr_t actor,
    FItemData& out) {
    out.bFlashMotionValid = false;
    out.bVelocityValid = false;
    out.Velocity = {};
    if (!drv || !IsValidPtr(actor)) {
        return false;
    }

    // 【2026-07-31 新版 Zenith.primary.absolute.elf 逐指令核对: 此处**不能**加
    //   bHidden/bBeingDestroyed 闸门】
    // ZEN 背闪读速度的整段 @0x4104AA444-0x4104AA460 是无条件的:
    //     ADRP X9,#dword_410DC0464 ; LDR X8,[X24,#8]      ; X24+8 = 缓存的 root
    //     EOR  W9,W9,#0x5A3C7E1D   ; ADD X0,X8,W9,SXTW    ; 解出 +0x158
    //     BL   sub_4104B17CC                              ; 直接读, 前面无任何判据
    // 全区间 0x4104AA000-0x4104AC600 只有 20 条字节读, 逐条核对全是 libc++ 短字符串
    // 长度位(LDRB [X24,#0x10] 配 TST W8,#1 / LSR X10,X8,#1)与全局配置字节, **一条
    // actor+0x61/+0x65 标志读都没有**。
    // 原先这里的 HasInactiveActorFlags 是 Titan 自造: 飞行中的闪光弹一旦某帧读出
    // bHidden/bBeingDestroyed 位, bFlashMotionValid 即为 false, UpdateFlightState
    // 直接 bail, 再叠加 reader 的 kFlashItemMaxMiss 逐出 -> PruneTracks 连 launch_ms
    // 一起销毁 -> 起飞时刻丢失 -> 整颗弹再也不会触发。这是"10 次只触发 2 次"的主因。
    // 与普通道具路径同理(见本文件 spike 豁免同一闸门的注释), 别再加回来。
    const uintptr_t root = drv->read<uintptr_t>(
        actor + UE4::Offsets::AActor::RootComponent);
    if (!IsValidPtr(root)) {
        return false;
    }

    Vector3 position{};
    if (!ReadVector3Raw(
            drv,
            root + UE4::Offsets::USceneComponent::WorldLocation,
            position) ||
        position.IsZero()) {
        return false;
    }

    out.Address = actor;
    out.Position = position;
    out.AimPosition = position;
    out.bAimPositionValid = true;
    out.FlashRootComponent = root;
    out.bFlashMotionValid = true;
    out.LastRefreshMs = GameState::NowMs();

    Vector3 velocity{};
    if (ReadVector3Raw(
            drv,
            root + UE4::Offsets::USceneComponent::ComponentVelocity,
            velocity)) {
        out.Velocity = velocity;
        out.bVelocityValid = true;
    }
    return true;
}

void FDataReader::RefreshFlashEventData(
    BaseRW* drv,
    uintptr_t actor,
    FItemData& out) {
    if (!drv || !IsValidPtr(actor)) {
        return;
    }

    if (out.ClassName.find("BP_AGT_SK_E_HawkCharacter_C") != std::string::npos) {
        // ZEN 0x4104AACF8..0x4104AB250: after the hawk reaches 500 uu/s,
        // arm on a clear bit and record the event on the next bit-0 rising edge.
        uint8_t signal = 0;
        out.bSkyeSignalValid = false;
        out.bSkyeSignalValid = drv->readv(
            actor + UE4::Offsets::AntiFlashActor::SkyeActivationSignal,
            &signal,
            sizeof(signal));
        out.bSkyeSignalActive = out.bSkyeSignalValid &&
            (signal & UE4::Offsets::AntiFlashActor::SkyeActivationMask) != 0;
        return;
    }

    if (out.ClassName.find("BP_AGT_VY_E_FlowerActor_C") == std::string::npos) {
        return;
    }

    // ZEN 0x4104AB2B4..0x4104AB440: the Vyse flower keeps an event-name
    // array at +0x700 with its count at +0x708. ZEN 的原文语义是 **each newly
    // appended Activated.Start** —— 每个新增事件都要单独检查,不是"最新那一个"。
    //
    // 旧实现只读 events[count-1] 一条: 若同一 reader 间隔内 flower 追加了
    // [Activated.Start, Activated.End] 或 [Activated.Start, OtherEvent] 这类
    // 序列(实战里花枯萎/穿墙立刻触发的场景很常见), 最新那条不是 Start,
    // Activated.Start 就永远被跳过 → VyseActivationMs 一直是 0 →
    // anti_flash::UpdateFlightState 里 vyse 分支 airborne=false → 花的闪光
    // 永远背不掉。用户报的"特定角色闪光背不掉"最典型的一种。
    //
    // 修法: 遍历新增区间 [prev_seq, count), 只要有一条包含 "Activated.Start"
    // 就把 VyseActivationMs 记为 NowMs()。上限 32 条防 reader 长时间挂起
    // 后一次读整个环形缓冲(实战中同一颗花两次 tick 之间新增事件 ≤ 3 条)。
    const int32_t count = drv->read<int32_t>(
        actor + UE4::Offsets::AntiFlashActor::VyseEventCount);
    if (count < 1 || count > UE4::Offsets::AntiFlashActor::VyseMaxEventCount) {
        return;
    }

    const uint32_t sequence = static_cast<uint32_t>(count);
    if (sequence < out.FlashEventSequence) {
        out.FlashEventSequence = 0;
        out.VyseActivationMs = 0;
    }
    if (sequence <= out.FlashEventSequence) {
        return;
    }

    const uintptr_t events = drv->read<uintptr_t>(
        actor + UE4::Offsets::AntiFlashActor::VyseEventArray);
    if (!IsValidPtr(events)) {
        return;
    }

    constexpr int32_t kMaxNewEventsToScan = 32;
    const int32_t begin_idx = static_cast<int32_t>(out.FlashEventSequence);
    const int32_t scan_from = std::max(begin_idx, count - kMaxNewEventsToScan);
    bool saw_activated_start = false;
    for (int32_t idx = scan_from; idx < count; ++idx) {
        const uint64_t event_value = drv->read<uint64_t>(
            events + static_cast<uintptr_t>(idx) * sizeof(uint64_t));
        const uint32_t name_index = static_cast<uint32_t>(event_value);
        const std::string event_name = FNamePool::get_name(drv, name_index);
        if (event_name.find("Activated.Start") != std::string::npos) {
            saw_activated_start = true;
        }
    }
    out.FlashEventSequence = sequence;
    if (saw_activated_start) {
        // 与 ZEN 每次追加 Start 都主动 erase actor from 3920 语义等价:
        // anti_flash.cpp Vyse 分支在 VyseActivationMs 变化时会重置 handled,
        // 让这颗花可以再次触发背闪。见 anti_flash.cpp 里 hero_index==6 分支。
        out.VyseActivationMs = GameState::NowMs();
    }
}

std::string FDataReader::ReadActorName(BaseRW* drv, uintptr_t actor) {
    if (!IsValidPtr(actor)) {
        return "";
    }
    const int name_idx = drv->read<int>(actor + UE4::Offsets::UObject::NamePrivate);
    std::string name = FNamePool::get_name(drv, static_cast<uint32_t>(name_idx));
    if (name == "None") {
        name.clear();
    }
    return name;
}

FDataReader::ActorClassKind FDataReader::GetActorClassKind(
    BaseRW* drv,
    uintptr_t actor,
    std::string* out_class_name,
    uintptr_t* out_class_ptr,
    std::string* out_actor_name,
    ItemClassMatch* out_item_match)
{
    if (out_item_match) {
        *out_item_match = {};
    }
    std::string actor_name = ReadActorName(drv, actor);
    if (out_actor_name) {
        *out_actor_name = actor_name;
    }
    std::string class_name;

    // 优先按 actor+0x18 的实例 FName 匹配, 防止技能物被 Character 兜底吃掉。
    if (!actor_name.empty()) {
        ItemClassMatch item_match{};
        if (MatchItemClass(actor_name, item_match)) {
            if (out_class_name) {
                *out_class_name = actor_name;
            }
            if (out_class_ptr) {
                *out_class_ptr = ReadActorClassPtr(drv, actor);
            }
            if (out_item_match) {
                *out_item_match = item_match;
            }
            return ActorClassKind::Item;
        }
        if (IsCharacterActorName(actor_name)) {
            if (out_class_name) {
                *out_class_name = actor_name;
            }
            if (out_class_ptr) {
                *out_class_ptr = ReadActorClassPtr(drv, actor);
            }
            return ActorClassKind::Character;
        }
    }

    const uintptr_t cls = ReadActorClassPtr(drv, actor);
    if (out_class_ptr) {
        *out_class_ptr = cls;
    }
    if (!IsValidPtr(cls)) {
        if (out_class_name) {
            out_class_name->clear();
        }
        return ActorClassKind::Unknown;
    }

    class_name = ReadClassNameByClassPtr(drv, cls);
    if (out_class_name) {
        *out_class_name = class_name;
    }

    if (class_name.empty()) {
        return ActorClassKind::Unknown;
    }
    ItemClassMatch item_match{};
    if (MatchItemClass(class_name, item_match)) {
        if (out_item_match) {
            *out_item_match = item_match;
        }
        return ActorClassKind::Item;
    }
    if (IsCharacterActorName(class_name)) {
        return ActorClassKind::Character;
    }
    return ActorClassKind::Ignore;
}
