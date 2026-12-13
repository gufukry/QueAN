#include "reader.h"
#include "game_state.h"
#include "item_catalog.h"
#include "spike_reader.h"
#include "spike_sites.h"

#include "Android_driver/kernel_driver.h"

#include <android/log.h>
#include "ue4/FNamePool.h"
#include "ue4/ActorArrayResolver.h"
#include "../runtime/driver_diagnostics.h"
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <chrono>

#include "reader_detail.h"
#include "top_pro_coordinate_memory.h"
#include "ue4/BoneResolver.h"
#include "visibility/dynamic_occluder.h"

using namespace codv::reader_detail;
using codv::visibility::ClassifyDynamicOccluder;
using codv::visibility::DynamicOccluders;
using codv::visibility::EDynamicOccluderClass;

namespace {

template <typename ContainerT>
void ReleaseIfNonEmpty(ContainerT& container, size_t reserve_count = 0) {
    if (container.empty()) {
        return;
    }
    ContainerT empty;
    container.swap(empty);
    if (reserve_count > 0) {
        container.reserve(reserve_count);
    }
}

bool NeedsWorldSkillAimItems(const CheatConfig& cfg) {
    const auto& aim_groups = cfg.aim_weapon.groups;
    return std::any_of(aim_groups.begin(), aim_groups.end(), [](const AimWeaponCheats& aim) {
        // aim_ultimate_item 只负责保留 Items 供本地 held-ultimate 名称/owner
        // fallback 探测；它不能进入 runtime 的世界 actor 目标 gate。
        return HasWorldSkillAimCandidates(aim) ||
               (aim.enabled && aim.aim_ultimate_item);
    });
}

bool NeedsIsoBallAimItems(const CheatConfig& cfg) {
    const auto& aim_groups = cfg.aim_weapon.groups;
    return std::any_of(aim_groups.begin(), aim_groups.end(), [](const AimWeaponCheats& aim) {
        return aim.enabled && aim.aim_iso_ball;
    });
}

bool NeedsWorldItemList(const CheatConfig& cfg) {
    return cfg.world.draw_material ||
           cfg.world.draw_throwable_projectile ||
           cfg.world.draw_hack_pc ||
           cfg.world.draw_code_door ||
           cfg.skill.destroyable ||
           cfg.skill.flash ||
           cfg.skill.damage ||
           cfg.skill.utility ||
           cfg.skill.smoke ||
           cfg.skill.iso_ball ||
           cfg.skill.exp_ball ||
           cfg.skill.pickup_weapon ||
           NeedsWorldSkillAimItems(cfg);
}

bool IsVolatileSkillItem(const FItemData& item) {
    const auto kind = static_cast<ESkillItemKind>(item.SkillKind);
    return kind != ESkillItemKind::None &&
           kind != ESkillItemKind::PickupWeapon;
}

bool NeedsFastKnownItemRefresh(const FItemData& item) {
    return IsVolatileSkillItem(item);
}

bool IsSnapshotFreshItem(const FItemData& item, uint64_t now_ms) {
    if (IsSpikeItem(item) && !item.bSpikeVisible) return false;
    if (now_ms == 0 || item.LastRefreshMs == 0 || now_ms < item.LastRefreshMs) {
        return true;
    }

    constexpr uint64_t kSpikeSnapshotTtlMs = 750;
    constexpr uint64_t kIsoBallSnapshotTtlMs = 100;
    constexpr uint64_t kSkillItemSnapshotTtlMs = 900;
    constexpr uint64_t kWorldItemSnapshotTtlMs = 2500;
    const auto kind = static_cast<ESkillItemKind>(item.SkillKind);
    const uint64_t ttl = IsSpikeItem(item)
        ? kSpikeSnapshotTtlMs
        : (kind == ESkillItemKind::IsoBall
            ? kIsoBallSnapshotTtlMs
            : (IsVolatileSkillItem(item) ? kSkillItemSnapshotTtlMs : kWorldItemSnapshotTtlMs));
    return now_ms - item.LastRefreshMs <= ttl;
}

constexpr uint8_t kSpikeItemMaxMiss = 8;
constexpr uint8_t kFlashItemMaxMiss = 3;
constexpr uint64_t kIsoBallAimRefreshIntervalMs = 25;
// 世界道具刷新间隔。此前是 22 帧 ÷ reader_hz，即 30 Hz=733ms / 240 Hz=92ms，
// 同一个"22"在两端相差 8 倍。改成绝对毫秒(120 Hz 基准下的 22 帧 ≈ 183ms)。
constexpr uint64_t kItemRefreshIntervalMs = 183;
constexpr uint64_t kNanosPerMilli = 1000000ull;
constexpr uint64_t kCadenceMaxCatchupIntervals = 8;

uint64_t SteadyNowNs() {
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}

bool ConsumeCadenceDue(uint64_t now_ns, uint64_t interval_ns, uint64_t& next_ns) {
    if (interval_ns == 0) return true;
    if (next_ns == 0) {
        next_ns = now_ns + interval_ns;
        return true;
    }
    if (now_ns < next_ns) return false;

    const uint64_t overdue_intervals = (now_ns - next_ns) / interval_ns;
    if (overdue_intervals >= kCadenceMaxCatchupIntervals) {
        // Resume from a long stall/suspend without replaying missed work.
        next_ns = now_ns + interval_ns;
    } else {
        // Preserve the absolute phase. This avoids 61 Hz readers quantizing a 60 Hz task to
        // every second tick, while still executing at most one expensive update per reader tick.
        next_ns += (overdue_intervals + 1u) * interval_ns;
    }
    return true;
}

bool IsItemRefreshDue(const FItemData& item, uint64_t now_ms, uint64_t interval_ms) {
    return item.LastRefreshMs == 0 || now_ms == 0 || now_ms < item.LastRefreshMs ||
           now_ms - item.LastRefreshMs >= interval_ms;
}

} // namespace

void FDataReader::UpdateFrame(BaseRW* drv, uintptr_t world, const CheatConfig& cfg)
{
    const int coordinate_decrypt_mode = std::clamp(cfg.misc.coordinate_decrypt_mode, 0, 2);
    if (CoordinateDecryptMode != coordinate_decrypt_mode) {
        CoordinateDecryptMode = coordinate_decrypt_mode;
        RecoveredCoordinates.Reset();
        TopProCoordinates.Reset();
    }
    // 全局节流基准。三个字段级节流(武器 ID / 弹药 / spike 携带位)与 actor 发现
    // 走同一套绝对 deadline —— 此前它们是 FrameTick % N 取模，在 30..240 Hz 区间
    // 实际间隔漂移 8 倍。这里帧首消费一次，self 与所有 actor 共用同一个判定。
    const uint64_t cadence_now_ns = SteadyNowNs();
    const int reader_hz = std::clamp(
        cfg.misc.fps, kReaderSamplingMinHz, kReaderSamplingMaxHz);
    WeaponIdDueThisFrame = ConsumeCadenceDue(
        cadence_now_ns, WeaponIdReadIntervalMs * kNanosPerMilli, NextWeaponIdReadNs);
    AmmoDueThisFrame = ConsumeCadenceDue(
        cadence_now_ns, AmmoReadIntervalMs * kNanosPerMilli, NextAmmoReadNs);
    SpikeCarrierDueThisFrame = ConsumeCadenceDue(
        cadence_now_ns, SpikeCarrierReadIntervalMs * kNanosPerMilli, NextSpikeCarrierReadNs);

    const bool ak_want = cfg.misc.coord_range == 0;
    if (bAkFallbackEnabled != ak_want) {
        bAkFallbackEnabled = ak_want;
        if (!bAkFallbackEnabled) {
            AkDiscovery.Clear();
        }
    }

    if (LastWorld != 0 && world != LastWorld) {
        ClearCaches();
        LastPawn = 0;
        FNamePool::clear_cache();
    }
    LastWorld = world;

    const bool trigger_enabled = AnyTriggerGroupEnabled(cfg);
    const bool radar_enabled = cfg.radar.enabled;
    const bool need_radar_data =
        cfg.misc.show_overlay_minimap ||
        radar_enabled;
    const bool need_world_items = NeedsWorldItemList(cfg);
    // 背闪自己要闪光弹 actor。菜单勾背闪会连带打开闪光弹显示(ZEN 0x41046EB08),
    // 但反向不联动 —— 用户随后关掉显示时 need_world_items 会掉回 false,
    // 若不在这里独立要一份, KnownItems 会被释放, 背闪就再也看不到闪光弹。
    const bool need_anti_flash_items = cfg.anti_flash.enabled;
    const bool need_iso_ball_aim = NeedsIsoBallAimItems(cfg);
    const bool need_spike_item_state = need_radar_data || cfg.world.draw_spike ||
                                       cfg.world.draw_spike_status ||
                                       cfg.world.draw_spike_countdown;
    const bool physx_los_enabled =
        cfg.physx.enabled && cfg.physx.use_line_of_sight &&
        NeedsPhysxLineOfSight(cfg);
    // 动态遮挡层(技能烟墙 + 赛博笼)。它自己维护一份轻量登记表, 不走 KnownItems
    // —— 八个类名里只有赛博笼在 item_catalog 里, 把另外七个塞进去会连带进 ESP 绘制。
    const bool need_dynamic_occluders =
        (physx_los_enabled || cfg.anti_flash.enabled) && cfg.physx.dynamic_smoke;
    // Exactly one skill-state-machine step per reader cycle, including every
    // early return. The normal path flushes after actor discovery, not before.
    struct SkillPublishScope {
        BaseRW* driver;bool enabled;bool done=false;
        void Flush() {
            if (!done) {done=true;DynamicOccluders::Instance().Update(driver,enabled,GameState::NowMs());}
        }
        ~SkillPublishScope() {Flush();}
    } skill_publish{drv,need_dynamic_occluders};
    const bool need_items =
        need_world_items ||
        need_anti_flash_items ||
        need_spike_item_state ||
        need_iso_ball_aim;
    const bool need_bones =
        cfg.player.draw_box || cfg.player.draw_bone ||
        cfg.gyro.enabled || cfg.touch.enabled || trigger_enabled ||
        physx_los_enabled;
    const auto should_keep_item = [&](const FItemData& item) {
        return IsSpikeItem(item) ||
               need_world_items ||
               (need_anti_flash_items &&
                static_cast<ESkillItemKind>(item.SkillKind) ==
                    ESkillItemKind::Flash);
    };

    if (!need_items) {
        ReleaseIfNonEmpty(KnownItems, 30);
        ReleaseIfNonEmpty(ItemMissCount);
    }

    const bool read_weapon_names = cfg.aim_weapon.use_group_config
        ? cfg.aim_weapon.groups[static_cast<size_t>(EWeaponAimGroup::Other)].enabled
        : cfg.gyro.enabled;
    // world+NetDriver 每帧只读一次：self 链和下方 actor 数组枚举共用。
    const uintptr_t net_driver =
        IsValidPtr(world) ? drv->read<uintptr_t>(world + UE4::Offsets::UWorld::NetDriver) : 0;
    ReadSelfData(drv, net_driver, radar_enabled, read_weapon_names);
    if (!SelfData.bValid) {
        // self 单帧读失败（驱动瞬时抖动 / 解密坐标不稳）不能核平全部敌人的位置
        // 池缓存 —— 那会触发 2~3s 全图闪（扫描器从零重发现）。只有连续多帧持续
        // 失效（真死亡 / 退局 / 旁观）才拆缓存；短暂抖动保留缓存与 LastPawn，靠
        // 下一帧 self 恢复无缝续上。真换人由下方 PawnAddress != LastPawn 分支处理。
        if (++SelfInvalidStreak <=
                static_cast<uint32_t>(UE4::Offsets::Limits::ReadFailTolerance)) {
            return;
        }
        ClearActorAndItemCaches();
        LastWorld = world;  // 保留 world 跟踪
        LastPawn = 0;
        return;
    }
    SelfInvalidStreak = 0;

    if (LastPawn != 0 && SelfData.PawnAddress != LastPawn) {
        RecoveredCoordinates.Reset();
        TopProCoordinates.Reset();
        ReleaseIfNonEmpty(KnownActors, 20);
        ReleaseIfNonEmpty(PendingCharacters, 20);
        ReleaseIfNonEmpty(KnownItems, 30);
        SpikeState = {};
        ReleaseIfNonEmpty(SeenThisCycle, 50);
        ReleaseIfNonEmpty(ActorMissCount);
        ReleaseIfNonEmpty(ItemMissCount);
        ReleaseIfNonEmpty(s_team_id_cache);
        AkDiscovery.Clear();
        SkillTeams.Clear();
        ScanCursor = 0;
        ReadFailStreak = 0;
        LastActorArrayPtr = 0;
        LastActorEntryStride = 0;
    }
    LastPawn = SelfData.PawnAddress;
    SkillTeams.RememberPawnTeam(SelfData.PawnAddress, SelfData.TeamId);
    if (CoordinateDecryptMode != 0) {
        const int pid = drv ? drv->GetPid() : 0;
        const uintptr_t module_base = GameState::GetLibUE4();
        const uintptr_t self_actor = SelfData.PawnAddress;
        const uint64_t process_start =
            pid > 0 ? BaseRW::GetProcessStartTime(pid) : 0;
        const codv::recovered::Context context{
            pid, process_start, module_base, world, self_actor};
        const coordinate_recovery::acquisition::MemoryReader memory =
            CoordinateDecryptMode == 2
                ? codv::top_pro::DriverMemoryReader(drv, pid)
                : coordinate_recovery::acquisition::MemoryReader{
                      [drv, pid](uint64_t address, void* destination, size_t size) {
                          return drv != nullptr && drv->GetPid() == pid &&
                                 drv->readv(static_cast<uintptr_t>(address),
                                            destination, size);
                      }};
        const codv::recovered::BoneMappingResolver resolve_bones =
            [this, drv, world, pid, self_actor, memory](uint64_t selected_mesh) {
                codv::recovered::BoneMapping mapping{};
                namespace Acquisition = coordinate_recovery::acquisition;
                if (drv == nullptr || drv->GetPid() != pid ||
                    GameState::GetWorld() != world ||
                    SelfData.PawnAddress != self_actor ||
                    !Acquisition::valid_pointer(selected_mesh)) {
                    return mapping;
                }

                const auto read_asset = [&memory, selected_mesh](
                                            uint64_t& asset, uint32_t& name) {
                    return Acquisition::detail::read_address(
                               memory,
                               selected_mesh +
                                   UE4::Offsets::USkinnedMeshComponent::SkeletalMesh0,
                               asset) &&
                           Acquisition::valid_pointer(asset) &&
                           memory(asset + UE4::Offsets::UObject::NamePrivate,
                                  &name, sizeof(name)) &&
                           name != 0;
                };
                if (!read_asset(mapping.skeletal_mesh,
                                mapping.asset_name_index)) {
                    return mapping;
                }
                const FBoneData bones = BoneResolver::ResolveBones(drv, selected_mesh);
                uint64_t after_asset = 0;
                uint32_t after_name = 0;
                if (!read_asset(after_asset, after_name) ||
                    after_asset != mapping.skeletal_mesh ||
                    after_name != mapping.asset_name_index ||
                    GameState::GetWorld() != world ||
                    SelfData.PawnAddress != self_actor ||
                    drv->GetPid() != pid || !bones.bValid) {
                    return mapping;
                }
                mapping.indices = {
                    bones.HeadIndex, bones.NeckIndex, bones.PelvisIndex,
                    bones.LeftShoulderIndex, bones.RightShoulderIndex,
                    bones.LeftElbowIndex, bones.RightElbowIndex,
                    bones.LeftHandIndex, bones.RightHandIndex,
                    bones.LeftHipIndex, bones.RightHipIndex,
                    bones.LeftKneeIndex, bones.RightKneeIndex,
                    bones.LeftFootIndex, bones.RightFootIndex,
                };
                mapping.valid = true;
                return mapping;
            };
        if (CoordinateDecryptMode == 1) {
            RecoveredCoordinates.BeginFrame(
                context, memory, static_cast<int64_t>(cadence_now_ns), resolve_bones);
        } else {
            const codv::top_pro::Context top_context{
                pid, process_start, module_base, world, self_actor};
            const codv::top_pro::BoneMappingResolver top_resolve_bones =
                [resolve_bones](uint64_t mesh) {
                    const auto old = resolve_bones(mesh);
                    return codv::top_pro::BoneMapping{
                        old.skeletal_mesh, old.asset_name_index, old.indices, old.valid};
                };
            TopProCoordinates.BeginFrame(
                top_context, memory, static_cast<int64_t>(cadence_now_ns),
                top_resolve_bones);
        }
    }

    const uint64_t item_now_ms = GameState::NowMs();
    const uint32_t discovery_read_fail_tolerance = std::max<uint32_t>(
        1u, static_cast<uint32_t>(UE4::Offsets::Limits::ReadFailTolerance));

    // Actor discovery follows the reader frame cadence. Read the full actor array on every tick.
    ScanCursor = 0;
    SeenThisCycle.clear();

    RealtimeReadGates gates{};
    gates.ammo = cfg.player.draw_ammo;
    gates.spike_carrier = cfg.player.draw_spike_marker ||
                          (cfg.player.draw_player_name && cfg.player.spike_carrier_red_name) ||
                          cfg.world.draw_spike_status ||
                          cfg.world.draw_spike_countdown ||
                          cfg.misc.show_overlay_minimap ||
                          radar_enabled;
    gates.crouched = cfg.player.draw_crouch_marker;
    gates.weapon_id = cfg.player.draw_weapon_icon ||
                      cfg.player.draw_weapon_text ||
                      cfg.player.draw_ammo ||
                      trigger_enabled ||
                      cfg.gyro.enabled ||
                      cfg.touch.enabled;
    // bRecentlyRendered 仅偏移量掩体色需要; PhysX 模式下墙/烟统一走 LOS。
    gates.recently_rendered =
        !physx_los_enabled &&
        cfg.misc.enable_esp &&
        (cfg.player.draw_box || cfg.player.draw_bone || cfg.player.cover_color_enabled);
    gates.velocity =
        (cfg.gyro.enabled || cfg.touch.enabled) &&
        std::any_of(cfg.aim_weapon.groups.begin(), cfg.aim_weapon.groups.end(),
                    [](const AimWeaponCheats& aim) {
                        return aim.enabled && aim.predict > 0.001f;
                    });
    gates.rotation = need_radar_data;
    gates.aim_target_state = cfg.gyro.enabled || cfg.touch.enabled || trigger_enabled;


    if (!KnownActors.empty()) {
        for (auto& [addr, cd] : KnownActors) {
            bool confirmed_drop = false;
            if (!UpdateCharacterRealtime(drv, addr, cd, gates, /*first_seen=*/false,
                                         /*is_training_robot=*/false, &confirmed_drop)) {
                // 确认死亡以前是整条 erase(KnownActors/MissCount/Ak/池映射)。那意味着
                // 复活必须重新走一整轮 actor 发现 + 一次性入库判据才能回来, 少则半秒
                // 多则几秒 —— "漏人"的另一半。改成留着条目(HP 已被置 0, 骨骼已清,
                // 坐标无效, 不出框也不进自瞄), 下一拍读到 HP>0 就直接回来。真正的
                // 消失仍由下面 SeenThisCycle 的 MAX_MISS 和 ClassAddress 变更来淘汰,
                // 那两条本来就是为"actor 没了 / 地址被复用"准备的。
                if (confirmed_drop) {
                    // 死了就把 spike 携带位清掉 —— 条目现在会留下来, 不清的话
                    // 上一帧的携带者标记会一直残留。
                    cd.bHasSpike = false;
                }
                continue;
            }
            SkillTeams.RememberPawnTeam(addr, cd.TeamId);
            if (need_bones && cd.HasValidPosition()) {
                const bool dead = cd.CurrentHp <= 0.f;
                const bool same_team = SelfData.TeamId > 0 && cd.TeamId > 0 && cd.TeamId == SelfData.TeamId;
                if (dead || same_team) {
                    cd.BonePositions = {};
                } else if (CoordinateDecryptMode == 0) {
                    ReadBones(drv, addr, cd);
                }
            } else if (!need_bones) {
                cd.BonePositions = {};
            }
        }
    }

    // 首次入库被拒的 Character 每拍重试(确认死亡的降到 250 ms 一次)。整条入库序列
    // 重新读一遍, 不复用上一次的任何值; 命中就进 KnownActors。真正的淘汰交给下面
    // 一轮游标走完时的 SeenThisCycle 检查, 和 KnownActors 用同一套liveness。
    if (!PendingCharacters.empty()) {
        for (auto it = PendingCharacters.begin(); it != PendingCharacters.end();) {
            const uintptr_t addr = it->first;
            if (KnownActors.count(addr) != 0) {
                it = PendingCharacters.erase(it);
                continue;
            }
            if (item_now_ms < it->second.NextRetryMs) {
                ++it;
                continue;
            }
            FCharacterData cd;
            cd.ClassAddress = it->second.ClassAddress;
            const bool is_training_robot = it->second.bTrainingRobot;
            bool confirmed_drop = false;
            UpdateCharacterRealtime(drv, addr, cd, gates, /*first_seen=*/true,
                                    is_training_robot, &confirmed_drop);
            if (cd.HasValidPosition() && cd.CurrentHp > 0.f &&
                (cd.TeamId > 0 || is_training_robot)) {
                SkillTeams.RememberPawnTeam(addr, cd.TeamId);
                if (need_bones && CoordinateDecryptMode == 0) {
                    ReadBones(drv, addr, cd);
                }
                KnownActors[addr] = cd;
                it = PendingCharacters.erase(it);
                continue;
            }
            it->second.NextRetryMs =
                confirmed_drop ? item_now_ms + kPendingDeadRetryMs : 0;
            ++it;
        }
    }

    if (need_spike_item_state && !KnownItems.empty()) {
        for (auto it = KnownItems.begin(); it != KnownItems.end(); ) {
            if (!IsSpikeItem(it->second)) {
                ++it;
                continue;
            }
            const uintptr_t addr = it->first;
            bool confirmed_absent = false;
            if (!RefreshActorArrayEntryBinding(drv, net_driver, addr, it->second,
                                               &confirmed_absent) &&
                confirmed_absent) {
                ItemMissCount.erase(addr);
                if (SpikeState.ActorAddress == addr) {
                    SpikeState = {};
                }
                it = KnownItems.erase(it);
                continue;
            }
            if (RefreshItemDynamicData(drv, addr, it->second)) {
                ItemMissCount.erase(addr);
                ++it;
                continue;
            }
            auto& miss = ItemMissCount[addr];
            if (miss < 255) {
                ++miss;
            }
            if (miss >= kSpikeItemMaxMiss) {
                ItemMissCount.erase(addr);
                it = KnownItems.erase(it);
            } else {
                ++it;
            }
        }
    }

    // Refresh active aim-ball candidates independently so a destroyed ball cannot
    // publish its last position until the next full actor-array scan.
    if (need_iso_ball_aim && !KnownItems.empty()) {
        for (auto it = KnownItems.begin(); it != KnownItems.end();) {
            if (static_cast<ESkillItemKind>(it->second.SkillKind) !=
                    ESkillItemKind::IsoBall) {
                ++it;
                continue;
            }

            const uintptr_t actor = it->first;
            bool confirmed_absent = false;
            if (!RefreshActorArrayEntryBinding(drv, net_driver, actor, it->second,
                                               &confirmed_absent) &&
                confirmed_absent) {
                ItemMissCount.erase(actor);
                it = KnownItems.erase(it);
                continue;
            }
            if (!IsItemRefreshDue(
                    it->second, item_now_ms, kIsoBallAimRefreshIntervalMs)) {
                ++it;
                continue;
            }
            if (RefreshItemDynamicData(drv, actor, it->second)) {
                ItemMissCount.erase(actor);
                ++it;
                continue;
            }

            ItemMissCount.erase(actor);
            it = KnownItems.erase(it);
        }
    }

    // 背闪要按闪光弹的实时速度/事件位判起飞与激活时刻,而上面的道具刷新只覆盖
    // spike。这里对 Flash 类道具单独补一遍轻量刷新(root 坐标+速度+Skye/Vyse 事件)。
    // 连续失败说明 actor 已隐藏、销毁或地址已被别的 UClass 复用；尽快淘汰，避免旧速度
    // 把 anti-flash 的 handled 周期永久钉在同一个裸地址上。
    if (cfg.anti_flash.enabled && !KnownItems.empty()) {
        for (auto it = KnownItems.begin(); it != KnownItems.end();) {
            if (static_cast<ESkillItemKind>(it->second.SkillKind) !=
                ESkillItemKind::Flash) {
                ++it;
                continue;
            }

            const uintptr_t actor = it->first;
            if (RefreshFlashMotionData(drv, actor, it->second)) {
                ItemMissCount.erase(actor);
                RefreshFlashEventData(drv, actor, it->second);
                ++it;
                continue;
            }

            auto& miss = ItemMissCount[actor];
            if (miss < 255) {
                ++miss;
            }
            if (miss >= kFlashItemMaxMiss) {
                ItemMissCount.erase(actor);
                it = KnownItems.erase(it);
            } else {
                ++it;
            }
        }
    }

    {
        FActorArrayResult actors_result{};
        FActorArrayReadStats read_stats{};
        if (!ReadLevelActorEntries(drv, net_driver, actors_result, EntryReadBuffer, read_stats)) {
            ReadFailStreak++;
            if (ReadFailStreak > discovery_read_fail_tolerance) {
                static uint64_t last_log = 0;
                const uint64_t now = GameState::NowMs();
                if (now - last_log > 2000) {
                    last_log = now;
                    __android_log_print(ANDROID_LOG_WARN, "TitanReader",
                        "ClearActorAndItemCaches: actor snapshot failed arr=0x%lx count=%d "
                        "errno=%d paged=%d header_retry=%d streak=%u",
                        static_cast<unsigned long>(actors_result.ArrayPtr), actors_result.Count,
                        read_stats.error, read_stats.paged, read_stats.retried_header,
                        static_cast<unsigned>(ReadFailStreak));
                }
                ClearActorAndItemCaches();
            }
            return;
        }
        if (read_stats.paged || read_stats.retried_header) {
            static uint64_t last_recovery_log = 0;
            const uint64_t now = GameState::NowMs();
            if (now - last_recovery_log > 2000) {
                last_recovery_log = now;
                __android_log_print(ANDROID_LOG_INFO, "TitanReader",
                    "actor snapshot recovered arr=0x%lx count=%d paged=%d header_retry=%d",
                    static_cast<unsigned long>(actors_result.ArrayPtr), actors_result.Count,
                    read_stats.paged, read_stats.retried_header);
            }
        }
        ReadFailStreak = 0;
        const uintptr_t actors_arr = actors_result.ArrayPtr;
        const int actors_count = actors_result.Count;
        const size_t entry_stride = actors_result.EntryStride;

        // A reallocated/resolved actor array starts a new discovery generation. Continuing
        // from the previous cursor would skip the beginning of the new array for a full pass.
        if (actors_arr != LastActorArrayPtr || entry_stride != LastActorEntryStride) {
            ScanCursor = 0;
            SeenThisCycle.clear();
            LastActorArrayPtr = actors_arr;
            LastActorEntryStride = entry_stride;
        } else if (ScanCursor >= actors_count) {
            ScanCursor = 0;
            SeenThisCycle.clear();
        }

        static titan::codv::DriverDiagnosticLimiter discovery_diag;
        const bool log_discovery = discovery_diag.Due();
        int invalid_entry = 0, invalid_actor = 0, self_actor = 0;
        int classified[4]{};
        int character_samples = 0, unresolved_names = 0;
        const int scan_count = actors_count;
        if (scan_count > 0) {
            for (int i = 0; i < scan_count; ++i) {
                const size_t base_off = static_cast<size_t>(i) * entry_stride;
                if (base_off + sizeof(uintptr_t) > EntryReadBuffer.size()) {
                    break;
                }

                uintptr_t entry_ptr = 0;
                std::memcpy(&entry_ptr, EntryReadBuffer.data() + base_off, sizeof(uintptr_t));
                if (!IsValidPtr(entry_ptr)) {
                    ++invalid_entry;
                    continue;
                }
                const uintptr_t actor = drv->read<uintptr_t>(entry_ptr + actors_result.ActorPtrOffset);
                if (!IsValidPtr(actor) || actor == SelfData.PawnAddress) {
                    if (actor == SelfData.PawnAddress) ++self_actor;
                    else ++invalid_actor;

                    continue;
                }

                SeenThisCycle.insert(actor);

                auto known_it = KnownActors.find(actor);
                if (known_it != KnownActors.end()) {
                    const uintptr_t current_class = ReadActorClassPtr(drv, actor);
                    if (!IsValidPtr(current_class) ||
                        !IsValidPtr(known_it->second.ClassAddress) ||
                        current_class == known_it->second.ClassAddress) {
                        if (IsValidPtr(current_class)) {
                            known_it->second.ClassAddress = current_class;
                        }
                        continue;
                    }
                    RecoveredCoordinates.Forget(actor);
                    TopProCoordinates.Forget(actor);
                    KnownActors.erase(known_it);
                    ActorMissCount.erase(actor);
                    PendingCharacters.erase(actor);
                    AkDiscovery.RemoveActor(actor);
                }

                auto item_it = KnownItems.find(actor);
                if (item_it != KnownItems.end()) {
                    item_it->second.ActorArrayEntryAddress = entry_ptr;
                    const uintptr_t current_class = ReadActorClassPtr(drv, actor);
                    if (IsValidPtr(current_class) &&
                        IsValidPtr(item_it->second.ClassAddress) &&
                        current_class != item_it->second.ClassAddress) {
                        ItemMissCount.erase(actor);
                        KnownItems.erase(item_it);
                        item_it = KnownItems.end();
                    } else if (IsValidPtr(current_class)) {
                        item_it->second.ClassAddress = current_class;
                    }
                }
                if (item_it != KnownItems.end()) {
                    const bool known_spike = IsSpikeItem(item_it->second);
                    const bool dedicated_flash_refresh =
                        need_anti_flash_items &&
                        static_cast<ESkillItemKind>(item_it->second.SkillKind) ==
                            ESkillItemKind::Flash;
                    const bool fast_refresh_item = NeedsFastKnownItemRefresh(item_it->second);
                    const bool item_refresh_due = IsItemRefreshDue(
                        item_it->second, item_now_ms, kItemRefreshIntervalMs);
                    if (known_spike || dedicated_flash_refresh ||
                        (!item_refresh_due && !fast_refresh_item)) {
                        continue;
                    }
                    if (RefreshItemDynamicData(drv, actor, item_it->second)) {
                        ItemMissCount.erase(actor);
                        if (!should_keep_item(item_it->second)) {
                            KnownItems.erase(item_it);
                        }
                        continue;
                    }
                    ItemMissCount.erase(actor);
                    KnownItems.erase(item_it);
                }

                std::string actor_name;
                std::string class_name;
                uintptr_t class_address = 0;
                ItemClassMatch item_match{};
                const ActorClassKind kind = GetActorClassKind(
                    drv, actor, &class_name, &class_address, &actor_name, &item_match);
                ++classified[static_cast<int>(kind)];
                if (actor_name.empty() &&
                    (class_name.empty() || class_name.rfind("Class_", 0) == 0)) {
                    ++unresolved_names;
                }



                // 动态遮挡层的八个类名里, 七个在 item_catalog 里没有对应项 ——
                // 它们会走到下面的 Unknown/Ignore 直接 continue。所以登记必须在
                // 这道闸门**之前**做。class_name 此时已由 GetActorClassKind 填好。
                if (need_dynamic_occluders) {
                    const std::string& occ_name = class_name.empty() ? actor_name : class_name;
                    auto occ_kind = ClassifyDynamicOccluder(occ_name);
                    if (occ_kind == EDynamicOccluderClass::None &&
                        item_match.kind == ESkillItemKind::Smoke) {
                        occ_kind = EDynamicOccluderClass::GenericSmoke;
                    }
                    if (occ_kind != EDynamicOccluderClass::None) {
                        DynamicOccluders::Instance().Observe(actor, occ_kind);
                    }
                }

                if (kind == ActorClassKind::Unknown || kind == ActorClassKind::Ignore) {
                    continue;
                }

                if (kind == ActorClassKind::Character) {
                    FCharacterData cd;
                    cd.ClassAddress = class_address;
                    const bool is_training_robot = IsTrainingRobotName(class_name);
                    bool confirmed_drop = false;
                    UpdateCharacterRealtime(drv, actor, cd, gates, /*first_seen=*/true,
                                            is_training_robot, &confirmed_drop);
                    if (log_discovery && character_samples++ < 1) {
                        std::fprintf(stderr,
                            "[WBC-DIAG] discovery-character class=%.100s hp=%.1f health=%d position=%d source=%d team=%d robot=%d drop=%d\n",
                            class_name.c_str(), cd.CurrentHp, cd.bHealthReadValid,
                            cd.HasValidPosition(), int(cd.PositionSource), cd.TeamId,
                            is_training_robot, confirmed_drop);
                    }
                    if (cd.HasValidPosition() && cd.CurrentHp > 0.f &&
                        (cd.TeamId > 0 || is_training_robot)) {
                        SkillTeams.RememberPawnTeam(actor, cd.TeamId);
                        if (need_bones && CoordinateDecryptMode == 0) {
                            ReadBones(drv, actor, cd);
                        }
                        KnownActors[actor] = cd;
                        PendingCharacters.erase(actor);
                    } else {
                        // 判据一次没过不代表这个 actor 不该入库 —— 挂进重试队列,
                        // 下一拍就再试, 而不是等游标转完一整轮(见 PendingCharacters)。
                        auto& pending = PendingCharacters[actor];
                        pending.ClassAddress = class_address;
                        pending.bTrainingRobot = is_training_robot;
                        pending.NextRetryMs =
                            confirmed_drop ? item_now_ms + kPendingDeadRetryMs : 0;
                    }
                    continue;
                }



                if (need_items && kind == ActorClassKind::Item) {
                    FItemData item;
                    item.ClassAddress = class_address;
                    const bool item_ok = InitializeItemData(
                        drv, actor, item, actor_name, class_name, item_match);
                    if (item_ok) {
                        item.ActorArrayEntryAddress = entry_ptr;
                        if (should_keep_item(item)) {
                            KnownItems[actor] = item;
                            ItemMissCount.erase(actor);
                        }
                    }
                }
            }

            if (log_discovery) {
                std::fprintf(stderr,
                    "[WBC-DIAG] discovery array=%lx count=%d stride=%zu invalid_entry=%d invalid_actor=%d self=%d kinds=%d,%d,%d,%d unresolved_names=%d known=%zu pending=%zu\n",
                    (unsigned long)actors_arr, scan_count, entry_stride,
                    invalid_entry, invalid_actor, self_actor, classified[0], classified[1],
                    classified[2], classified[3], unresolved_names, KnownActors.size(), PendingCharacters.size());
            }
            ScanCursor = scan_count;
        }


        if (ScanCursor >= actors_count) {
            constexpr uint8_t MAX_MISS = 5;
            std::vector<uintptr_t> to_remove;
            for (auto& [addr, _] : KnownActors) {
                if (SeenThisCycle.count(addr)) {
                    ActorMissCount[addr] = 0;
                } else {
                    auto& n = ActorMissCount[addr];
                    n = (n < 255) ? n + 1 : 255;
                    if (n >= MAX_MISS) to_remove.push_back(addr);
                }
            }
            for (auto addr : to_remove) {
                RecoveredCoordinates.Forget(addr);
                TopProCoordinates.Forget(addr);
                KnownActors.erase(addr);
                ActorMissCount.erase(addr);
                PendingCharacters.erase(addr);
                AkDiscovery.RemoveActor(addr);
                            }
            // 重试队列跟 KnownActors 共用同一套 liveness: 一整轮游标走完还没在
            // actor 数组里出现过, 就是真没了, 立刻丢掉(不用等 MAX_MISS —— 它还
            // 没入过库, 留着只是白读)。
            for (auto it = PendingCharacters.begin(); it != PendingCharacters.end();) {
                if (SeenThisCycle.count(it->first) != 0) {
                    ++it;
                } else {
                    RecoveredCoordinates.Forget(it->first);
                    TopProCoordinates.Forget(it->first);
                    it = PendingCharacters.erase(it);
                }
            }
            for (auto it = KnownItems.begin(); it != KnownItems.end(); ) {
                const bool is_spike = IsSpikeItem(it->second);
                const bool missing_this_cycle = !SeenThisCycle.count(it->first);
                if (missing_this_cycle ||
                    !should_keep_item(it->second)) {
                    if (is_spike && missing_this_cycle) {
                        auto& miss = ItemMissCount[it->first];
                        if (miss < 255) {
                            ++miss;
                        }
                        if (miss < kSpikeItemMaxMiss) {
                            ++it;
                            continue;
                        }
                    }
                    ItemMissCount.erase(it->first);
                    it = KnownItems.erase(it);
                } else {
                    ItemMissCount.erase(it->first);
                    ++it;
                }
            }
            constexpr size_t kMaxKnownActors = 128;
            constexpr size_t kMaxKnownItems = 256;
            if (KnownActors.size() > kMaxKnownActors) {
                std::vector<std::pair<float, uintptr_t>> ranked;
                ranked.reserve(KnownActors.size());
                for (const auto& [addr, cd] : KnownActors) {
                    if (!cd.HasValidPosition() || cd.CurrentHp <= 0.0f) {
                        to_remove.push_back(addr);
                        continue;
                    }
                    ranked.emplace_back(SelfData.Position.Distance(cd.Position), addr);
                }
                std::sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) {
                    return a.first < b.first;
                });
                for (size_t i = kMaxKnownActors; i < ranked.size(); ++i) {
                    to_remove.push_back(ranked[i].second);
                }
                for (auto addr : to_remove) {
                    RecoveredCoordinates.Forget(addr);
                    TopProCoordinates.Forget(addr);
                    KnownActors.erase(addr);
                    ActorMissCount.erase(addr);
                    AkDiscovery.RemoveActor(addr);
                                    }
                to_remove.clear();
            }
            if (KnownItems.size() > kMaxKnownItems) {
                std::vector<std::pair<float, uintptr_t>> ranked_items;
                ranked_items.reserve(KnownItems.size());
                for (const auto& [addr, item] : KnownItems) {
                    const float dist = item.Position.IsFinite()
                        ? SelfData.Position.Distance(item.Position)
                        : 1.0e9f;
                    ranked_items.emplace_back(dist, addr);
                }
                std::sort(ranked_items.begin(), ranked_items.end(), [](const auto& a, const auto& b) {
                    return a.first < b.first;
                });
                for (size_t i = kMaxKnownItems; i < ranked_items.size(); ++i) {
                    ItemMissCount.erase(ranked_items[i].second);
                    KnownItems.erase(ranked_items[i].second);
                }
            }
            ScanCursor = 0;
            SeenThisCycle.clear();
        }

    }

    UpdateSpikeState(drv, world, need_spike_item_state);

    // 本拍 actor 扫描若首次发现技能墙/烟/笼，立即刷新解析遮挡层，
    // 不再等下一次 reader 周期。
    skill_publish.Flush();

    UpdateLineOfSight(drv, cfg);
  }

bool FDataReader::RefreshActorArrayEntryBinding(BaseRW* drv,
                                                uintptr_t net_driver,
                                                uintptr_t actor,
                                                FItemData& item,
                                                bool* out_confirmed_absent) {
    if (out_confirmed_absent) {
        *out_confirmed_absent = false;
    }
    if (!drv || !IsValidPtr(actor) || !IsValidPtr(net_driver)) {
        return false;
    }

    const auto current_actor_from_entry = [&](uintptr_t entry,
                                               uintptr_t actor_ptr_offset,
                                               uintptr_t& out_actor) {
        out_actor = 0;
        if (!IsValidPtr(entry)) {
            return false;
        }
        return drv->readv(entry + actor_ptr_offset, &out_actor, sizeof(out_actor));
    };

    // The cached wrapper is the common path: one read per tracked item. Actor
    // array growth can move/reuse wrappers while the actor itself is still live,
    // so a readable mismatch must fall through to a complete array search.
    const auto cached_entry = item.ActorArrayEntryAddress;
    if (IsValidPtr(cached_entry)) {
        uintptr_t cached_actor = 0;
        if (current_actor_from_entry(cached_entry,
                                     UE4::Offsets::UNetDriver::ActorPtrOffset,
                                     cached_actor)) {
            if (cached_actor == actor) {
                return true;
            }
            // The wrapper may have been reused after an array reallocation.
            // Confirm absence against the current complete array below.
        }
    }

    FActorArrayResult cached_result{};
    FActorArrayReadStats read_stats{};
    if (!ReadLevelActorEntries(drv, net_driver, cached_result, EntryReadBuffer, read_stats)) {
        return false; // Unknown; never evict from an incomplete discovery snapshot.
    }

    bool complete = true;
    for (int i = 0; i < cached_result.Count; ++i) {
        const size_t base = static_cast<size_t>(i) * cached_result.EntryStride;
        uintptr_t entry = 0;
        std::memcpy(&entry, EntryReadBuffer.data() + base, sizeof(entry));
        if (!IsValidPtr(entry)) {
            continue;
        }
        uintptr_t listed_actor = 0;
        if (!current_actor_from_entry(entry, cached_result.ActorPtrOffset,
                                      listed_actor)) {
            complete = false;
            continue;
        }
        if (listed_actor == actor) {
            item.ActorArrayEntryAddress = entry;
            return true;
        }
    }

    if (complete && out_confirmed_absent) {
        *out_confirmed_absent = true;
    }
    return false;
}

void FDataReader::CaptureSnapshotInto(const CheatConfig& cfg, FReaderSnapshot& snap) const
{
    const uint64_t now_ms = GameState::NowMs();
    const bool need_items = NeedsWorldItemList(cfg);

    // 就地覆写而不是 clear()+emplace_back()。这两个数组每个 reader 拍(最高 240Hz)
    // 都要整份重建, 而 clear() 会把每个元素里的 std::string 一起析构 —— 下一拍再
    // 逐个 malloc 回来。角色的 PlayerName 一份、道具的 ModelName/ClassName/DisplayName
    // 三份, 几十个对象乘 240Hz 就是每秒上万次 malloc/free 砸在同一个分配器上,
    // 而这些名字入库后一整局都不变。改成覆写已有槽位: std::string 的赋值在容量
    // 够用时直接复用原缓冲区, 稳态下一次堆操作都不做。末尾 resize 保证 size()
    // 与旧写法逐帧一致(vector 的 resize 只缩 size 不还容量)。
    if (snap.Characters.capacity() < KnownActors.size()) {
        snap.Characters.reserve(KnownActors.size());
    }
    size_t character_count = 0;
    for (const auto& [_, cd] : KnownActors) {
        if (character_count >= snap.Characters.size()) {
            snap.Characters.emplace_back();
        }
        FRenderCharacterData& out = snap.Characters[character_count];
        ++character_count;
        out.Address = cd.Address;
        out.Position = cd.Position;
        out.Rotation = cd.Rotation;
        out.PositionSource = cd.PositionSource;
        out.bRotationValid = cd.bRotationValid;
        out.bIsBot = cd.bIsBot;
        out.TeamId = cd.TeamId;
        out.CurrentHp = cd.CurrentHp;
        out.MaxHp = cd.MaxHp;
        // 复用槽位后这两个条件赋值必须补 else 清零: 旧写法每帧 emplace_back 出来的是
        // 全新默认对象, 条件不成立时它天然是空的。少了 else 就会留上一帧别的角色的
        // 名字/骨骼。清空走 clear() 与默认对象赋值, 结果与旧写法逐字节一致。
        if (!cd.PlayerName.empty()) {
            out.PlayerName = cd.PlayerName;
        } else {
            out.PlayerName.clear();
        }
        if (!cd.BonePositions.IsEmpty()) {
            out.BonePositions = cd.BonePositions;
        } else {
            out.BonePositions = FBonePositions{};
        }
        out.Armor = cd.Armor;
        out.ArmorMax = cd.ArmorMax;
        out.AmmoCur = cd.AmmoCur;
        out.AmmoMax = cd.AmmoMax;
        out.HeroId = cd.HeroId;
        out.AvatarId = cd.AvatarId;
        out.Uid = cd.Uid;
        out.WeaponId = cd.WeaponId;
        out.bHasSpike = cd.bHasSpike;
        out.bIsCrouched = cd.bIsCrouched;
        out.bRecentlyRendered = cd.bRecentlyRendered;
    }
    snap.Characters.resize(character_count);

    size_t item_count = 0;
    const bool need_spike_items = cfg.world.draw_spike || cfg.world.draw_spike_status ||
                                  cfg.world.draw_spike_countdown;
    if (need_items || need_spike_items) {
        if (snap.Items.capacity() < KnownItems.size()) {
            snap.Items.reserve(KnownItems.size());
        }
        for (const auto& [address, item] : KnownItems) {
            if (!IsSnapshotFreshItem(item, now_ms)) {
                continue;
            }
            if (static_cast<ESkillItemKind>(item.SkillKind) == ESkillItemKind::Smoke &&
                item.bSmokeLifetimeValid &&
                item.SmokeRemainingTime <= 0.0f) {
                continue;
            }
            if (need_items || IsSpikeItem(item)) {
                // 同上: 覆写已有槽位。FItemData 的三个 std::string 走赋值而不是
                // 析构后重建, 容量够就不碰堆。
                if (item_count >= snap.Items.size()) {
                    snap.Items.emplace_back();
                }
                FItemData& out_item = snap.Items[item_count];
                ++item_count;
                out_item = item;
            }
        }
    }
    snap.Items.resize(item_count);

    FSelfData render_self{};
    render_self.PawnAddress = SelfData.PawnAddress;
    render_self.Position = SelfData.Position;
    render_self.CameraLocation = SelfData.CameraLocation;
    render_self.ViewOrigin = SelfData.ViewOrigin;
    render_self.CameraRotation = SelfData.CameraRotation;
    render_self.TeamId = SelfData.TeamId;
    render_self.HeroId = SelfData.HeroId;
    render_self.AvatarId = SelfData.AvatarId;
    render_self.Uid = SelfData.Uid;
    render_self.CurrentHp = SelfData.CurrentHp;
    render_self.MaxHp = SelfData.MaxHp;
    render_self.Armor = SelfData.Armor;
    render_self.ArmorMax = SelfData.ArmorMax;
    render_self.bValid = SelfData.bValid;
    render_self.bCameraValid = SelfData.bCameraValid;
    render_self.bFiring = SelfData.bFiring;
    render_self.WeaponId = SelfData.WeaponId;
    render_self.AmmoCur = SelfData.AmmoCur;
    render_self.AmmoMax = SelfData.AmmoMax;
    render_self.AmmoReserve = SelfData.AmmoReserve;
    render_self.Fov = SelfData.Fov;
    render_self.CameraManagerAddress = SelfData.CameraManagerAddress;
    snap.SelfData = std::move(render_self);
    snap.SpikeState = SpikeState;
    snap.TimestampMs = now_ms;
}

void FDataReader::UpdateSpikeState(BaseRW* drv, uintptr_t world, bool enabled)
{
    const FSpikeState previous = SpikeState;
    FSpikeState next{};
    const uint64_t now_ms = GameState::NowMs();
    const double now = static_cast<double>(SteadyNowNs()) * 1.e-9;
    bool clock_read = false;
    float world_time = 0.f;
    const bool round_finished = enabled && !KnownItems.empty() &&
        codv::spike::ReadRoundPhase(drv, SelfData.PawnAddress) ==
            codv::spike::RoundPhase::Finished;
    if (enabled) for (auto& [addr, item] : KnownItems) {
        if (GetSpikeStage(item) != SpikeStage::Planted) continue;
        // A once-published spike must observe the terminal round even if its
        // item refresh or position is missing on exactly this reader tick.
        if (round_finished && item.SpikeClock.seen)
            item.SpikeClock.terminal_round = true;
        if (!IsSnapshotFreshItem(item, now_ms)) {
            if (!item.SpikeClock.terminal_round) item.SpikeClock = {};
            continue;
        }
        if (!item.Position.IsFinite() || item.Position.IsZero()) continue;
        if (!clock_read) {
            world_time = codv::spike::ReadWorldTime(drv, world);
            clock_read = true;
        }
        auto sample = codv::spike::ReadActorSample(drv, addr, world_time);
        sample.round_finished = round_finished;
        const auto state = codv::spike::Evaluate(sample, now, item.SpikeClock);
        // Fuzz chooses the active actor with the smallest remaining fuse.
        if (!state.active || (next.bActive && state.remaining >= next.RemainingTime)) continue;
        next.bActive = true;
        next.bPositionValid = true;
        next.bStateValid = true;
        next.bTimerValid = true;
        next.bDefuseProgressValid = true;
        next.bDefusing = state.defusing;
        next.bCanDefuse = state.can_defuse;
        next.bHalfDefuse = state.half;
        next.RemainingTime = state.remaining;
        next.TotalTime = state.total;
        next.Progress = state.life;
        next.DefuseProgress = state.progress;
        next.DefuseRemainingTime = codv::spike::DefuseRemaining(state);
        next.Position = item.Position;
        next.ActorAddress = addr;
        next.LastSeenMs = now_ms;
        next.FirstSeenMs = previous.ActorAddress == addr && previous.FirstSeenMs != 0
            ? previous.FirstSeenMs : now_ms;
        next.Site = codv::spike::ResolveSite(GameState::GetRawMapKey(), item.Position.x, item.Position.y);
    }
    if (!enabled) for (auto& entry : KnownItems) entry.second.SpikeClock = {};
    SpikeState = next;
}
