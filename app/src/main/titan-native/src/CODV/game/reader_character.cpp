#include "reader.h"

#include "reader_detail.h"
#include "id_catalog.h"

#include <algorithm>
#include <cstdint>
#include <cmath>
#include <string>

using namespace codv::reader_detail;

namespace {

constexpr int kBotHeroId = 3201;
constexpr uint64_t kHealthDisplayHoldMs = 1200;

bool IsPlausiblePlayerNameChar(char c) {
    const unsigned char u = static_cast<unsigned char>(c);
    return u >= 0x20 && u != 0x7F;
}

void AppendUtf8(uint32_t cp, std::string& out) {
    if (cp == 0) return;
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

bool ReadFStringUtf8(BaseRW* drv, uintptr_t fstring_addr, std::string& out) {
    struct FStringView {
        uintptr_t data;
        int32_t len;
        int32_t cap;
    } view{};
    if (!drv || !drv->readv(fstring_addr, &view, sizeof(view))) {
        return false;
    }
    if (!GameState::IsValidPtr(view.data) || view.len <= 0 || view.len > 32 || view.cap < view.len || view.cap > 128) {
        return false;
    }

    char16_t buf[33]{};
    const int32_t to_read = std::min<int32_t>(view.len, 32);
    if (!drv->readv(view.data, buf, static_cast<size_t>(to_read) * sizeof(char16_t))) {
        return false;
    }

    std::string text;
    text.reserve(static_cast<size_t>(to_read) * 3);
    for (int32_t i = 0; i < to_read; ++i) {
        const uint32_t cp = static_cast<uint16_t>(buf[i]);
        if (cp == 0) break;
        if (cp < 0x80 && !IsPlausiblePlayerNameChar(static_cast<char>(cp))) {
            return false;
        }
        AppendUtf8(cp, text);
    }
    if (text.empty() || text.size() > 96) {
        return false;
    }
    out = text;
    return true;
}

bool ReadPlayerName(BaseRW* drv, uintptr_t player_state, std::string& out) {
    static constexpr uintptr_t kNameOffsets[] = {
        UE4::Offsets::APlayerState::PlayerDisplayNamePrivate,
        UE4::Offsets::APlayerState::PlayerNamePrivate,
    };
    for (uintptr_t off : kNameOffsets) {
        if (ReadFStringUtf8(drv, player_state + off, out)) {
            return true;
        }
    }
    return false;
}

} // namespace

FDataReader::CharacterHealthStatus FDataReader::ReadCharacterHealthAndArmor(
    BaseRW* drv, uintptr_t actor, FCharacterData& out) {
    uintptr_t hp3 = out.HealthComponentChain3;
    if (!IsValidPtr(hp3)) {
        uintptr_t hp1 = drv->read<uintptr_t>(actor + UE4::Offsets::UHealthComponent::Chain0);
        if (!IsValidPtr(hp1)) {
            out.HealthComponentChain3 = 0;
            return CharacterHealthStatus::ReadFailed;
        }
        uintptr_t hp2 = drv->read<uintptr_t>(hp1 + UE4::Offsets::UHealthComponent::Chain1);
        if (!IsValidPtr(hp2)) {
            out.HealthComponentChain3 = 0;
            return CharacterHealthStatus::ReadFailed;
        }
        hp3 = drv->read<uintptr_t>(hp2 + UE4::Offsets::UHealthComponent::Chain2);
        if (!IsValidPtr(hp3)) {
            out.HealthComponentChain3 = 0;
            return CharacterHealthStatus::ReadFailed;
        }
        out.HealthComponentChain3 = hp3;
    }

    struct HealthValues {
        float current;
        float maximum;
    } health_values{};
    static_assert(
        UE4::Offsets::UHealthComponent::HpMax ==
            UE4::Offsets::UHealthComponent::HpValue + sizeof(float),
        "HP current/max must be adjacent for one driver read");
    if (!drv->readv(hp3 + UE4::Offsets::UHealthComponent::HpValue,
                    &health_values,
                    sizeof(health_values))) {
        out.HealthComponentChain3 = 0;
        return CharacterHealthStatus::ReadFailed;
    }
    const float hp_cur = health_values.current;
    if (!::isfinite(hp_cur)) {
        return CharacterHealthStatus::ReadFailed;
    }
    out.CurrentHp = SanitizeCurrentHp(hp_cur);

    if (IsSaneHpMaxRelativeToCur(health_values.maximum, out.CurrentHp)) {
        out.MaxHp = health_values.maximum;
    } else {
        out.MaxHp = DefaultMaxHpForCurrent(out.CurrentHp, out.MaxHp);
    }

    float armor_cur = 0.0f;
    if (drv->readv(hp3 + UE4::Offsets::UHealthComponent::ArmorPrimary,
                   &armor_cur,
                   sizeof(armor_cur)) &&
        IsSaneArmor(armor_cur)) {
        out.Armor = armor_cur;
        out.ArmorMax = DefaultArmorMaxForCurrent(out.Armor);
    } else {
        out.Armor = 0.f;
        out.ArmorMax = 0.f;
    }
    return out.CurrentHp > 0.f
        ? CharacterHealthStatus::Alive
        : CharacterHealthStatus::Dead;
}

bool FDataReader::UpdateCharacterRealtime(
    BaseRW* drv,
    uintptr_t actor,
    FCharacterData& cd,
    const RealtimeReadGates& gates,
    bool first_seen,
    bool is_training_robot,
    bool* out_confirmed_drop) {
    if (out_confirmed_drop) {
        *out_confirmed_drop = false;
    }
    cd.Address = actor;
    cd.bAimExcludedByState = false;

    // Skill resurrection can reuse the same pawn address while replacing its
    // skeletal mesh. Remember the previous life state before health refresh;
    // the cached mesh/bone banks are actor-keyed and otherwise survive the
    // dead -> alive edge.
    const bool was_alive = cd.CurrentHp > 0.0f;

    // ZEN DrawPlayer 循环 1 (body 0x4e0518) 每个 actor 只有一条读序列：
    // health<=0 在 0x4e0594 就 continue，只花 2 次读。first_seen 只控制"仅入库时
    // 读一次"的身份字段，其余共用同一条序列。
    const CharacterHealthStatus health = ReadCharacterHealthAndArmor(drv, actor, cd);
    if (health != CharacterHealthStatus::Alive) {
        cd.bHealthReadValid = health != CharacterHealthStatus::ReadFailed;
        if (health == CharacterHealthStatus::ReadFailed) {
            if (cd.HealthReadFailStreak != UINT8_MAX) {
                ++cd.HealthReadFailStreak;
            }
            const uint64_t now_ms = GameState::NowMs();
            const bool display_hold_valid = was_alive &&
                cd.HealthLastSuccessMs != 0 && now_ms >= cd.HealthLastSuccessMs &&
                now_ms - cd.HealthLastSuccessMs <= kHealthDisplayHoldMs;
            if (display_hold_valid) {
                // Keep only the render snapshot. Control-runtime target
                // selection requires bHealthReadValid and rejects this actor
                // until a fresh health sample arrives.
                return false;
            }
        }
        cd.CurrentHp = 0.0f;
        if (health == CharacterHealthStatus::Dead) {
            cd.BonePositions = {};
        }
        if (out_confirmed_drop) {
            *out_confirmed_drop = health == CharacterHealthStatus::Dead;
        }
        return false;
    }
    cd.bHealthReadValid = true;
    cd.HealthReadFailStreak = 0;
    cd.HealthLastSuccessMs = GameState::NowMs();

    const bool revived = !first_seen && !was_alive && cd.CurrentHp > 0.0f;
    if (revived) {
        cd.MeshAddress = 0;
        cd.CachedBoneKey = 0;
        cd.BonePositions = {};
        cd.BoneCache = {};
        cd.bRecentlyRendered = false;
    }

    cd.Velocity = {};
    cd.bVelocityValid = false;
    Vector3 pos{};
    EPositionSource pos_source = EPositionSource::None;
    uintptr_t resolved_ps = 0;
    // 上一帧缓存的 Mesh 指针喂进去,兜底路径需要时才不必再读一次。
    uintptr_t resolved_mesh = cd.MeshAddress;
    FBonePositions recovery_bones{};
    if (ResolveCharacterPosition(drv, actor, false, pos, pos_source,
                                 first_seen ? &resolved_ps : nullptr, &resolved_mesh,
                                 &recovery_bones,
                                 {cd.ClassAddress, cd.HealthComponentChain3})) {
        cd.Position = pos;
        cd.bPositionValid = true;
        cd.PositionSource = pos_source;
        if (CoordinateDecryptMode != 0) {
            cd.BonePositions = recovery_bones;
        }
        if (gates.velocity) {
            Vector3 velocity{};
            if (ReadCharacterVelocity(drv, actor, velocity)) {
                cd.Velocity = velocity;
                cd.bVelocityValid = true;
            }
        }
    } else {
        // ZEN _ZL14ReadActorCoordmR7FVector @0x4d729c: 解析失败就是没坐标, 不保持上一帧。
        // 那边成功路直接 return, 全函数唯一的持久层是 AK 音频缓存(0xBB8=3000ms), 由
        // AkComponentDiscovery 自己管。这里曾有一层 2001ms 全来源保持 —— 读失败时把旧
        // 坐标连同来源一起冻结最长两秒, 人跑走了框留在原地, 就是"脱框"。
        cd.Position = {};
        cd.bPositionValid = false;
        cd.PositionSource = EPositionSource::None;
    }

    // ZEN sub_498E68 does NOT clear the +0x4C8 smooth bank when the actor origin
    // source flips (pool z-100 <-> mesh). Clearing it was a Titan-only addition
    // that drops the hold path for one frame and makes a single bad bone sample
    // show at full magnitude (box/skeleton size flash). Don't add it back.

    // 闸门前置：无效目标不再往下读 ammo/rotation/crouch/mesh/weapon。
    if (!cd.HasValidPosition()) return false;

    // 身份字段（队伍/英雄/UID/名字）只在入库那一帧读 —— ZEN 把这些放在 1 Hz 的
    // main_thread(0x4d9820)，不在每帧路径里。
    if (first_seen) {
        if (!IsValidPtr(cd.ClassAddress)) {
            cd.ClassAddress = ReadActorClassPtr(drv, actor);
        }
        if (IsValidPtr(resolved_ps)) {
            cd.TeamId = GetCachedTeamId(drv, resolved_ps);
            cd.HeroId = drv->read<int>(resolved_ps + UE4::Offsets::APlayerState::HeroId);
            cd.AvatarId = drv->read<int>(resolved_ps + UE4::Offsets::APlayerState::AvatarId);
            cd.Uid = drv->read<int64_t>(resolved_ps + UE4::Offsets::APlayerState::Uid);
            if (cd.Uid < 0) {
                cd.Uid = 0;
            }
            const uint8_t flags =
                drv->read<uint8_t>(resolved_ps + UE4::Offsets::APlayerState::BotFlags);
            cd.bIsBot = ((flags & UE4::Offsets::APlayerState::IsBotMask) != 0) ||
                        cd.HeroId == kBotHeroId;
            std::string player_name;
            if (!cd.bIsBot && ReadPlayerName(drv, resolved_ps, player_name)) {
                cd.PlayerName = player_name;
            } else if (cd.bIsBot) {
                cd.PlayerName.clear();
                cd.Uid = 0;
            }
        }
        if (is_training_robot) {
            cd.bIsBot = true;
            if (cd.TeamId <= 0) {
                cd.TeamId = -1;
            }
        }
    }

    // This state changes while the actor remains in the cache, so it must be
    // sampled on every character refresh rather than only on first discovery.
    cd.bUltimateRouteSignal =
        ::codv::id_catalog::IsYoruHeroId(cd.HeroId) &&
        drv->read<int32_t>(actor + UE4::Offsets::AShooterCharacter::YoruUltimateRouteSignal) != 0;

    if (gates.aim_target_state) {
        uint32_t state = 0;
        cd.bAimExcludedByState =
            drv->readv(actor + UE4::Offsets::AShooterCharacter::TargetAimExclusionState,
                       &state, sizeof(state)) &&
            (state == 1u || state == 2u);
    }

    if (gates.ammo && (first_seen || AmmoDueThisFrame)) {
        ReadWeaponAmmo(drv, actor, cd.AmmoCur, cd.AmmoMax);
    } else if (!gates.ammo) {
        cd.AmmoCur = 0;
        cd.AmmoMax = 0;
    }

    if (gates.rotation) {
        FRotator rotation{};
        if (ReadCharacterRotation(drv, actor, rotation)) {
            cd.Rotation = rotation;
            cd.bRotationValid = true;
        } else {
            cd.bRotationValid = false;
        }
    }

    if (gates.crouched) {
        const uint8_t flags =
            drv->read<uint8_t>(actor + UE4::Offsets::ACharacter::bIsCrouched);
        cd.bIsCrouched = (flags & 0x01) != 0;
    } else {
        cd.bIsCrouched = false;
    }

    // resolved_mesh 进来时已经带着上一帧缓存(Mesh ptr 在 actor 生命周期内稳定),
    // 兜底解析只在真有人要 mesh 时才发 ioctl —— 不要 recently_rendered 时,
    // ReadBones 自己会在需要的那一刻解析。
    uintptr_t mesh = resolved_mesh;
    if (!IsValidPtr(mesh) && gates.recently_rendered) {
        mesh = drv->read<uintptr_t>(actor + UE4::Offsets::ACharacter::Mesh);
    }
    if (IsValidPtr(mesh)) {
        cd.MeshAddress = mesh;
        if (gates.recently_rendered) {
            uint8_t render_byte = drv->read<uint8_t>(mesh + UE4::Offsets::USkinnedMeshComponent::RecentlyRenderedByte);
            cd.bRecentlyRendered = (render_byte & UE4::Offsets::USkinnedMeshComponent::RecentlyRenderedMask) != 0;
        }
    } else {
        cd.MeshAddress = 0;
        cd.bRecentlyRendered = false;
    }

    if (gates.weapon_id && (first_seen || WeaponIdDueThisFrame)) {
        cd.WeaponId = ReadWeaponId(drv, actor);
    } else if (!gates.weapon_id) {
        cd.WeaponId = 0;
    }
    if (gates.spike_carrier) {
        if (IsSpikeWeaponId(cd.WeaponId)) {
            cd.bHasSpike = true;
        } else if (first_seen || SpikeCarrierDueThisFrame) {
            cd.bHasSpike = HasSpikeCarrierFlag(drv, actor);
        }
    } else {
        cd.bHasSpike = false;
    }

    return true;
}
