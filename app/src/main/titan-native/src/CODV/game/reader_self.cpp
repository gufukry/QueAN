#include "reader.h"

#include "id_catalog.h"
#include "reader_detail.h"
#include "../runtime/driver_diagnostics.h"

#include <cinttypes>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <utility>

#if defined(__ANDROID__)
#include <android/log.h>
#endif

using namespace codv::reader_detail;

int ReadWeaponIdViaPtr(BaseRW* drv, uintptr_t actor, uintptr_t PtrOffset, uintptr_t IdOffset) {
    uintptr_t wp = drv->read<uintptr_t>(actor + PtrOffset);
    if (!FDataReader::IsValidPtr(wp)) return 0;
    return drv->read<int>(wp + IdOffset);
}

bool ReadWeaponAmmo(BaseRW* drv, uintptr_t actor, int& out_cur, int& out_max) {
    out_cur = 0;
    out_max = 0;
    if (!drv || !UE4::Offsets::Address::IsValid(actor)) {
        return false;
    }

    const uintptr_t weapon = drv->read<uintptr_t>(actor + UE4::Offsets::AWeapon::WeaponPtrPrimary);
    if (!UE4::Offsets::Address::IsValid(weapon)) {
        return false;
    }
    struct { int clip_base; int clip_used; } block{};
    static_assert(UE4::Offsets::AWeapon::ClipUsed == UE4::Offsets::AWeapon::ClipBase + sizeof(int),
                  "ClipBase/ClipUsed must be adjacent for batched readv");
    if (!drv->readv(weapon + UE4::Offsets::AWeapon::ClipBase, &block, sizeof(block))) {
        return false;
    }
    const int cur = block.clip_base - block.clip_used;
    if (block.clip_base >= 1 && block.clip_base <= 999 && block.clip_used >= 0 && cur >= 0 && cur <= block.clip_base) {
        out_cur = cur;
        out_max = block.clip_base;
        return true;
    }
    return false;
}

bool ReadSelfWeaponAmmo(BaseRW* drv, uintptr_t actor,
                        int& out_cur, int& out_max, int& out_reserve) {
    out_cur = 0;
    out_max = 0;
    out_reserve = 0;
    if (!drv || !UE4::Offsets::Address::IsValid(actor)) {
        return false;
    }

    const uintptr_t weapon = drv->read<uintptr_t>(actor + UE4::Offsets::AWeapon::WeaponPtrPrimary);
    if (!UE4::Offsets::Address::IsValid(weapon)) {
        return false;
    }
    struct { int reserve; int clip_base; int clip_used; } block{};
    static_assert(UE4::Offsets::AWeapon::ClipBase == UE4::Offsets::AWeapon::AmmoReserve + sizeof(int),
                  "AmmoReserve/ClipBase must be adjacent");
    static_assert(UE4::Offsets::AWeapon::ClipUsed == UE4::Offsets::AWeapon::ClipBase + sizeof(int),
                  "ClipBase/ClipUsed must be adjacent");
    if (!drv->readv(weapon + UE4::Offsets::AWeapon::AmmoReserve,
                    &block, sizeof(block))) {
        return false;
    }
    const int cur = block.clip_base - block.clip_used;
    if (block.reserve >= 0 && block.reserve <= 9999 &&
        block.clip_base >= 1 && block.clip_base <= 999 &&
        block.clip_used >= 0 && cur >= 0 && cur <= block.clip_base) {
        out_cur = cur;
        out_max = block.clip_base;
        out_reserve = block.reserve;
        return true;
    }
    return false;
}

int FDataReader::ReadWeaponId(BaseRW* drv, uintptr_t actor) {
    const int primary =
        ReadWeaponIdViaPtr(drv,
                           actor,
                           UE4::Offsets::AWeapon::WeaponPtrPrimary,
                           UE4::Offsets::AWeapon::WeaponId);
    // Some agent implementations publish the currently held objective item
    // through the shoot/melee cache instead of CachedCurWeapon. Probe both
    // reflected links as read-only fallbacks; status id remains authoritative.
    const int shoot =
        ReadWeaponIdViaPtr(drv,
                           actor,
                           UE4::Offsets::SGBaseCharacter::CachedCurShootWeapon,
                           UE4::Offsets::AWeapon::WeaponId);
    const int melee =
        ReadWeaponIdViaPtr(drv,
                           actor,
                           UE4::Offsets::SGBaseCharacter::CachedCurMeleeWeapon,
                           UE4::Offsets::AWeapon::WeaponId);
    const int status_id = drv->read<int>(actor + UE4::Offsets::AWeapon::CharacterStatusWeaponId);

    int ids[] = { status_id, primary, shoot, melee };
    return PickWeaponId(ids, 4);
}

namespace {

constexpr size_t kSelfWeaponLinksSize =
    UE4::Offsets::SGBaseCharacter::CachedWeaponState -
    UE4::Offsets::SGBaseCharacter::CachedCurWeapon + sizeof(uint32_t);
static_assert(kSelfWeaponLinksSize == 0x1C,
              "self weapon links must span exactly 0x1C bytes");
static_assert(UE4::Offsets::SGBaseCharacter::CachedCurShootWeapon -
                  UE4::Offsets::SGBaseCharacter::CachedCurWeapon == 0x08 &&
              UE4::Offsets::SGBaseCharacter::CachedCurMeleeWeapon -
                  UE4::Offsets::SGBaseCharacter::CachedCurWeapon == 0x10,
              "self weapon pointer layout changed");

} // namespace

struct FDataReader::SelfWeaponSnapshot {
    bool links_read = false;
    uintptr_t primary_weapon = 0;
    uintptr_t shoot_weapon = 0;
    uintptr_t melee_weapon = 0;
    // SDK 1.25: SGBaseCharacter::CachedWeaponState is EWeaponState (1 byte)
    // at +0x1540. Reading a uint32_t pulled adjacent padding into the enum.
    uint8_t firing_state = 0;

    bool status_recoil_read = false;
    uint8_t status_enabled = 0;
    int32_t status_weapon_id = 0;
    uint8_t status_weapon_valid = 0;
    uint8_t status_fired = 0;
    float recoil_base[13]{};

    int32_t aiming_state = 0;
    int32_t primary_weapon_id = 0;
};

namespace {
struct CameraPOVBatched {
    Vector3 location;       // +0x00 (12B)
    float   _prev_location[3]; // +0x0C PrevViewLocation, unused
    FRotator rotation;      // +0x18 (12B)
    float   fov;            // +0x24 (4B)
};
static_assert(sizeof(CameraPOVBatched) == 0x28,
              "FMinimalViewInfo batched layout must be exactly 0x28 bytes");
static_assert(offsetof(CameraPOVBatched, location) ==
                  UE4::Offsets::FMinimalViewInfo::Location,
              "Batched location offset must match UE4::Offsets layout");
static_assert(offsetof(CameraPOVBatched, rotation) ==
                  UE4::Offsets::FMinimalViewInfo::Rotation,
              "Batched rotation offset must match UE4::Offsets layout");
static_assert(offsetof(CameraPOVBatched, fov) ==
                  UE4::Offsets::FMinimalViewInfo::FOV,
              "Batched fov offset must match UE4::Offsets layout");

bool TryReadCameraPOV(BaseRW* drv, uintptr_t cam_mgr, uintptr_t cache_base,
                      CameraPOVBatched& out) {
    if (!UE4::Offsets::Address::IsValid(cam_mgr)) return false;
    const uintptr_t pov_addr = cam_mgr + cache_base + UE4::Offsets::FCameraCacheEntry::POV;
    return drv->readv(pov_addr, &out, sizeof(out));
}
} // namespace

bool FDataReader::ReadCameraView(BaseRW* drv, uintptr_t controller,
                                 uintptr_t camera_manager, FSelfData& out_self) {
    Vector3 camera_location{};
    FRotator camera_rotation{};
    float   camera_fov = 0.0f;
    bool got_location = false;
    bool got_rotation = false;
    bool got_fov = false;

    auto try_batched_pov = [&](uintptr_t cache_base) {
        CameraPOVBatched pov{};
        if (!TryReadCameraPOV(drv, camera_manager, cache_base, pov)) return;
        if (!got_location && IsSaneVector(pov.location)) {
            camera_location = pov.location;
            got_location = true;
        }
        if (!got_rotation && IsSaneRotator(pov.rotation)) {
            camera_rotation = pov.rotation;
            got_rotation = true;
        }
        // ZEN ReadGameDataPerFrame 0x4dc6cc: 5.0 < fov < 180.0。
        if (!got_fov && ::isfinite(pov.fov) && pov.fov > 5.0f && pov.fov < 180.0f) {
            camera_fov = pov.fov;
            got_fov = true;
        }
    };

    try_batched_pov(UE4::Offsets::APlayerCameraManager::CameraCachePrivate);
    if (!got_location || !got_rotation || !got_fov) {
        try_batched_pov(UE4::Offsets::APlayerCameraManager::CameraCache);
    }

    FRotator control_rotation{};
    bool control_rotation_valid = false;
    // ControlRotation is a fallback only; a valid POV rotation wins unchanged.
    if (!got_rotation && IsValidPtr(controller)) {
        FRotator ctrl_rot{};
        if (ReadRotator(drv, controller + UE4::Offsets::APlayerController::ControlRotation,
                        ctrl_rot)) {
            control_rotation = ctrl_rot;
            control_rotation_valid = true;
        } else if (ReadRotator(drv, controller + UE4::Offsets::APlayerController::TargetViewRotation,
                               ctrl_rot)) {
            control_rotation = ctrl_rot;
            control_rotation_valid = true;
        }
    }

    if (!got_rotation && control_rotation_valid) {
        camera_rotation = control_rotation;
        got_rotation = true;
    }

    if (!got_location || !got_rotation) {
        return false;
    }

    out_self.CameraLocation = camera_location;
    out_self.ViewOrigin = camera_location;
    out_self.CameraRotation = camera_rotation;
    out_self.CameraPitch = camera_rotation.Pitch;
    out_self.CameraYaw = camera_rotation.Yaw;
    out_self.bCameraValid = true;
    if (got_fov) {
        out_self.Fov = camera_fov;
    }
    return true;
}

bool FDataReader::ReadWeaponRecoil(BaseRW* drv, uintptr_t pawn, FSelfData& out_self,
                                   const SelfWeaponSnapshot& snapshot) {
    out_self.bRecoilCorrectionValid = false;
    out_self.RecoilBase0 = 0.f;
    out_self.RecoilBase1 = 0.f;
    out_self.RecoilAimingState = 0;
    out_self.RecoilWeaponId = 0;
    out_self.RecoilTablePitch = 0.f;
    out_self.RecoilTableYaw = 0.f;
    out_self.ShootWeaponAddress = 0;

    if (!drv || !IsValidPtr(pawn)) return false;
    const uint64_t now = GameState::NowMs();

    if (IsValidPtr(snapshot.shoot_weapon)) {
        out_self.ShootWeaponAddress = snapshot.shoot_weapon;
    }

    const bool melee = out_self.WeaponId == 10901 || out_self.WeaponId == 10902;

    auto apply_recoil_probe = [&](int weapon_hint) -> bool {
        if (!snapshot.status_recoil_read) {
            return false;
        }
        RecoilProbe probe{};
        if (!BuildRecoilProbe(snapshot.primary_weapon_id,
                              weapon_hint,
                              snapshot.aiming_state,
                              snapshot.recoil_base[0],
                              snapshot.recoil_base[1],
                              probe)) {
            return false;
        }

        out_self.bRecoilCorrectionValid = true;
        out_self.RecoilBase0 = probe.base0;
        out_self.RecoilBase1 = probe.base1;
        out_self.RecoilAimingState = probe.aiming_state;
        out_self.RecoilWeaponId = probe.weapon_id;
        out_self.RecoilTablePitch = probe.table_pitch;
        out_self.RecoilTableYaw = probe.table_yaw;

        LastRecoilMs = now;
        LastRecoilPawn = pawn;
        LastRecoilBase0 = probe.base0;
        LastRecoilBase1 = probe.base1;
        LastRecoilAimingState = probe.aiming_state;
        LastRecoilWeaponId = probe.weapon_id;
        LastRecoilTablePitch = probe.table_pitch;
        LastRecoilTableYaw = probe.table_yaw;
        return true;
    };

    apply_recoil_probe(out_self.WeaponId);

    auto apply_status = [&](uint8_t enabled,
                            int32_t cur_weapon_id,
                            uint8_t is_cur_weapon_valid,
                            uint8_t is_fired) -> bool {
        const bool self_id_known = IsKnownWeaponId(out_self.WeaponId);
        const bool candidate_id_known = IsKnownWeaponId(cur_weapon_id);
        const bool id_matches = out_self.WeaponId > 0 && cur_weapon_id == out_self.WeaponId;
        const bool id_plausible = self_id_known ? id_matches : candidate_id_known;
        const bool status_plausible = (enabled != 0 || is_cur_weapon_valid != 0 || is_fired != 0 || id_matches) &&
                                      id_plausible;
        if (!status_plausible) {
            return false;
        }

        if (is_fired != 0 && !melee) {
            out_self.bFiring = true;
        }
        if (candidate_id_known &&
            (!out_self.bRecoilCorrectionValid ||
             !IsKnownWeaponId(out_self.RecoilWeaponId))) {
            apply_recoil_probe(cur_weapon_id);
        }
        return true;
    };

    // self pawn 走 Character 分支 (SGBaseCharacter : SGAbilityCharacter : LuaCharacter :
    // Character : Pawn), CachedWeaponStatus 是内嵌的 FSGPawnWeaponAnimStatus 值类型,
    // 上面 snapshot 那次 kStatusRecoilSize 字节读已经覆盖。SGBasePawn 是 Pawn 的兄弟分支而非祖先,
    // 其 0x540 在 Character 布局里落进 Character::RepRootMotion(0x4F0+0x98) —— 按那个偏移
    // 回退等于拿根运动数据当武器状态, 已删。
    if (snapshot.status_recoil_read) {
        apply_status(snapshot.status_enabled,
                     snapshot.status_weapon_id,
                     snapshot.status_weapon_valid,
                     snapshot.status_fired);
    }

    constexpr uint64_t kRecoilCacheTtlMs = 300;
    if (!out_self.bRecoilCorrectionValid && out_self.bFiring && LastRecoilMs != 0 && LastRecoilPawn == pawn &&
        now >= LastRecoilMs && now - LastRecoilMs <= kRecoilCacheTtlMs) {
        out_self.bRecoilCorrectionValid = true;
        out_self.RecoilBase0 = LastRecoilBase0;
        out_self.RecoilBase1 = LastRecoilBase1;
        out_self.RecoilAimingState = LastRecoilAimingState;
        out_self.RecoilWeaponId = LastRecoilWeaponId;
        out_self.RecoilTablePitch = LastRecoilTablePitch;
        out_self.RecoilTableYaw = LastRecoilTableYaw;
    }
    return out_self.bRecoilCorrectionValid;
}

void FDataReader::ReadSelfData(BaseRW* drv, uintptr_t net_driver,
                               bool read_radar_status,
                               bool read_weapon_names) {
    FSelfData previous = std::move(SelfData);
    SelfData = {};
    auto restore_previous = [&]() {
        SelfData = std::move(previous);
        SelfData.bValid = false;
    };

    if (!IsValidPtr(net_driver)) {
        restore_previous();
        return;
    }

    const uintptr_t server_conn =
        drv->read<uintptr_t>(net_driver + UE4::Offsets::UNetDriver::ServerConnection);
    if (!IsValidPtr(server_conn)) {
        restore_previous();
        return;
    }

    const uintptr_t ctrl =
        drv->read<uintptr_t>(server_conn + UE4::Offsets::UNetConnection::PlayerController);
    if (!IsValidPtr(ctrl)) {
        restore_previous();
        return;
    }

    uintptr_t pawn = drv->read<uintptr_t>(ctrl + UE4::Offsets::APlayerController::AcknowledgedPawn);
    if (!IsValidPtr(pawn))
        pawn = drv->read<uintptr_t>(ctrl + UE4::Offsets::APlayerController::Pawn);
    if (!IsValidPtr(pawn)) {
        restore_previous();
        return;
    }

    Vector3 self_pos{};
    EPositionSource self_pos_source = EPositionSource::None;
    if (!ResolveCharacterPosition(drv, pawn, true, self_pos, self_pos_source)) {
        restore_previous();
        return;
    }
    (void)self_pos_source;

    SelfData.PawnAddress = pawn;
    SelfData.ControllerAddress = ctrl;
    SelfData.bValid = true;
    SelfData.Position = self_pos;
    const bool same_pawn = previous.PawnAddress == pawn;

    uintptr_t ps = drv->read<uintptr_t>(pawn + UE4::Offsets::ACharacter::PlayerState);
    if (IsValidPtr(ps)) {
        SelfData.TeamId = GetCachedTeamId(drv, ps);
        SelfData.HeroId = drv->read<int>(ps + UE4::Offsets::APlayerState::HeroId);
        SelfData.AvatarId = drv->read<int>(ps + UE4::Offsets::APlayerState::AvatarId);
        SelfData.Uid = drv->read<int64_t>(ps + UE4::Offsets::APlayerState::Uid);
        if (SelfData.Uid < 0) SelfData.Uid = 0;
    } else if (same_pawn) {
        SelfData.TeamId = previous.TeamId;
        SelfData.HeroId = previous.HeroId;
        SelfData.AvatarId = previous.AvatarId;
        SelfData.Uid = previous.Uid;
    }

    // 1.25 route signals are hero-specific. Do not apply the Jett/Neon byte
    // to every pawn: ordinary heroes can have unrelated data at the same slot.
    if (::codv::id_catalog::IsJettHeroId(SelfData.HeroId) ||
        ::codv::id_catalog::IsNeonHeroId(SelfData.HeroId)) {
        SelfData.bUltimateRouteSignal =
            drv->read<uint8_t>(pawn + UE4::Offsets::AShooterCharacter::JettNeonUltimateRouteSignal) != 0;
    } else {
        SelfData.bUltimateRouteSignal = false;
    }

    // The roster consumes local status even when the radar itself is disabled.
    if (read_radar_status || SelfData.bValid) {
        FCharacterData self_health{};
        if (same_pawn) {
            self_health.HealthComponentChain3 = previous.HealthComponentChain3;
        }
        const CharacterHealthStatus health_status =
            ReadCharacterHealthAndArmor(drv, pawn, self_health);
        SelfData.HealthComponentChain3 = self_health.HealthComponentChain3;
        if (health_status != CharacterHealthStatus::ReadFailed) {
            SelfData.CurrentHp = self_health.CurrentHp;
            SelfData.MaxHp = self_health.MaxHp;
            SelfData.Armor = self_health.Armor;
            SelfData.ArmorMax = self_health.ArmorMax;
        } else if (same_pawn) {
            SelfData.CurrentHp = previous.CurrentHp;
            SelfData.MaxHp = previous.MaxHp;
            SelfData.Armor = previous.Armor;
            SelfData.ArmorMax = previous.ArmorMax;
        }
    }
    const uintptr_t cam_mgr =
        drv->read<uintptr_t>(ctrl + UE4::Offsets::APlayerController::PlayerCameraManager);
    if (IsValidPtr(cam_mgr)) {
        SelfData.CameraManagerAddress = cam_mgr;
    }
    // POV blob 是唯一 FOV 来源(ZEN 同形)。读到的 FOV 不合理时沿用上一帧,
    // 不再额外读 CachePrivate/LastPrivate/Cache/pawn 四个偏移。
    SelfData.Fov = (same_pawn && previous.Fov > 5.0f && previous.Fov < 180.0f)
                       ? previous.Fov
                       : FSelfData{}.Fov;
    if (!ReadCameraView(drv, ctrl, cam_mgr, SelfData)) {
        // zenith_core sub_498984 updates qword_DC3D0C only after a valid POV
        // sample. A failed read leaves the previous camera intact; actor feet
        // are never promoted to a camera/LOS origin.
        if (same_pawn && previous.bCameraValid &&
            previous.CameraLocation.IsFinite() && !previous.CameraLocation.IsZero()) {
            SelfData.CameraLocation = previous.CameraLocation;
            SelfData.ViewOrigin = previous.ViewOrigin;
            SelfData.CameraRotation = previous.CameraRotation;
            SelfData.CameraPitch = previous.CameraPitch;
            SelfData.CameraYaw = previous.CameraYaw;
            SelfData.Fov = previous.Fov;
            SelfData.bCameraValid = true;
        } else {
            SelfData.CameraLocation = {};
            SelfData.ViewOrigin = {};
            SelfData.CameraRotation = {};
            SelfData.CameraPitch = 0.f;
            SelfData.CameraYaw = 0.f;
            SelfData.bCameraValid = false;
        }
    }
    SelfWeaponSnapshot weapon_snapshot{};
    uint8_t links[kSelfWeaponLinksSize]{};
    weapon_snapshot.links_read =
        drv->readv(pawn + UE4::Offsets::AWeapon::WeaponPtrPrimary,
                   links,
                   sizeof(links));
    if (weapon_snapshot.links_read) {
        std::memcpy(&weapon_snapshot.primary_weapon, links + 0x00,
                    sizeof(weapon_snapshot.primary_weapon));
        std::memcpy(&weapon_snapshot.shoot_weapon, links + 0x08,
                    sizeof(weapon_snapshot.shoot_weapon));
        std::memcpy(&weapon_snapshot.melee_weapon, links + 0x10,
                    sizeof(weapon_snapshot.melee_weapon));
        std::memcpy(&weapon_snapshot.firing_state, links + 0x18,
                    sizeof(weapon_snapshot.firing_state));
    }

    namespace WS = UE4::Offsets::SGPawnWeaponAnimStatus;
    constexpr size_t kRecoilOffset =
        kRecoilBaseDataOffset - kCharacterAnimStatusBaseOffset;
    constexpr size_t kStatusRecoilSize = kRecoilOffset + sizeof(weapon_snapshot.recoil_base);
    // 1.24.0: FSGPawnWeaponAnimStatus 里插了 ScopeTime, BoneRecoilAngle 由 0x1C 挪到
    // 0x24, 整块 readv 由 0x50 变 0x58。13 个 float 的窗口内容不变(BoneRecoilAngle 3 +
    // BoneRecoilTranslation 3 + 后面 7 个 Alpha/Scale), 只是整体平移。
    static_assert(kRecoilOffset == WS::BoneRecoilAngle,
                  "character weapon status and recoil layout changed");
    static_assert(kStatusRecoilSize == 0x58,
                  "character status/recoil snapshot must remain a 0x58-byte read");
    uint8_t status_recoil[kStatusRecoilSize]{};
    weapon_snapshot.status_recoil_read =
        drv->readv(pawn + kCharacterAnimStatusBaseOffset,
                   status_recoil,
                   sizeof(status_recoil));
    if (weapon_snapshot.status_recoil_read) {
        weapon_snapshot.status_enabled = status_recoil[WS::Enabled];
        std::memcpy(&weapon_snapshot.status_weapon_id,
                    status_recoil + WS::CurWeaponID,
                    sizeof(weapon_snapshot.status_weapon_id));
        weapon_snapshot.status_weapon_valid = status_recoil[WS::IsCurWeaponValid];
        weapon_snapshot.status_fired = status_recoil[WS::IsFired];
        std::memcpy(weapon_snapshot.recoil_base,
                    status_recoil + kRecoilOffset,
                    sizeof(weapon_snapshot.recoil_base));
    } else {
        // Some driver backends reject the 0x58-byte aggregate read even though
        // the 1.25 SDK layout is correct. Fall back to the same SDK fields as
        // independent reads so recoil and the aim-circle center do not silently
        // collapse to zero on that backend.
        weapon_snapshot.status_enabled =
            drv->read<uint8_t>(pawn + kCharacterAnimStatusBaseOffset + WS::Enabled);
        weapon_snapshot.status_weapon_id =
            drv->read<int32_t>(pawn + kCharacterAnimStatusBaseOffset + WS::CurWeaponID);
        weapon_snapshot.status_weapon_valid =
            drv->read<uint8_t>(pawn + kCharacterAnimStatusBaseOffset + WS::IsCurWeaponValid);
        weapon_snapshot.status_fired =
            drv->read<uint8_t>(pawn + kCharacterAnimStatusBaseOffset + WS::IsFired);
        const uintptr_t recoil_addr = pawn + kRecoilBaseDataOffset;
        weapon_snapshot.recoil_base[0] = drv->read<float>(recoil_addr + 0x00);
        weapon_snapshot.recoil_base[1] = drv->read<float>(recoil_addr + 0x04);
        weapon_snapshot.recoil_base[2] = drv->read<float>(recoil_addr + 0x08);
        weapon_snapshot.status_recoil_read =
            std::isfinite(weapon_snapshot.recoil_base[0]) &&
            std::isfinite(weapon_snapshot.recoil_base[1]) &&
            std::isfinite(weapon_snapshot.recoil_base[2]);
#if defined(__ANDROID__)
        static thread_local titan::codv::DriverDiagnosticLimiter fallback_diagnostic;
        if (fallback_diagnostic.Due()) {
            __android_log_print(ANDROID_LOG_WARN, "WBCSelfWeaponRaw",
                            "aggregate recoil read failed; fallback fields used pawn=%" PRIxPTR
                            " status_id=%d enabled=%u valid=%u fired=%u base=(%.4f,%.4f,%.4f)",
                            pawn, weapon_snapshot.status_weapon_id,
                            static_cast<unsigned>(weapon_snapshot.status_enabled),
                            static_cast<unsigned>(weapon_snapshot.status_weapon_valid),
                            static_cast<unsigned>(weapon_snapshot.status_fired),
                            weapon_snapshot.recoil_base[0], weapon_snapshot.recoil_base[1],
                            weapon_snapshot.recoil_base[2]);
        }
#endif
    }
    if (IsValidPtr(weapon_snapshot.primary_weapon)) {
        if (!drv->readv(weapon_snapshot.primary_weapon + kRecoilWeaponIdOffset,
                        &weapon_snapshot.primary_weapon_id,
                        sizeof(weapon_snapshot.primary_weapon_id))) {
            weapon_snapshot.primary_weapon_id = 0;
        }
    }
    SelfData.bConfirmedNoHeldWeapon =
        weapon_snapshot.links_read &&
        weapon_snapshot.status_recoil_read &&
        !IsValidPtr(weapon_snapshot.primary_weapon) &&
        !IsValidPtr(weapon_snapshot.shoot_weapon) &&
        !IsValidPtr(weapon_snapshot.melee_weapon) &&
        weapon_snapshot.status_enabled != 0 &&
        weapon_snapshot.status_weapon_id == 0 &&
        weapon_snapshot.status_weapon_valid == 0;

#if defined(__ANDROID__)
    // Raw dumps are diagnostic only; do not format or compare them every tick.
    static thread_local titan::codv::DriverDiagnosticLimiter weapon_diagnostic;
    if (weapon_diagnostic.Due()) {
        constexpr size_t kStatusDiagnosticSize = WS::IsFired + 1;
        static uintptr_t last_pawn = 0;
        static uintptr_t last_primary = 0;
        static uintptr_t last_shoot = 0;
        static uintptr_t last_melee = 0;
        static uint32_t last_firing_state = 0;
        static int32_t last_primary_id = 0;
        static uint8_t last_status[kStatusDiagnosticSize]{};
        static bool have_last_status = false;

        uint8_t diagnostic_status[kStatusDiagnosticSize]{};
        std::memcpy(diagnostic_status, status_recoil, kStatusDiagnosticSize);
        // CachedWeaponStatus[0x08..0x0f] is a per-frame counter/timestamp.
        // It is useful in the raw dump but must not trigger a log every frame.
        static_assert(kStatusDiagnosticSize > 0x10,
                      "weapon status diagnostic must cover the frame counter");
        std::memset(diagnostic_status + 0x08, 0, 0x08);

        const bool status_changed =
            !have_last_status || last_pawn != pawn ||
            std::memcmp(last_status, diagnostic_status,
                        kStatusDiagnosticSize) != 0;
        const bool links_changed =
            last_primary != weapon_snapshot.primary_weapon ||
            last_shoot != weapon_snapshot.shoot_weapon ||
            last_melee != weapon_snapshot.melee_weapon ||
            last_firing_state != weapon_snapshot.firing_state ||
            last_primary_id != weapon_snapshot.primary_weapon_id;
        if (status_changed || links_changed) {
            char status_hex[kStatusDiagnosticSize * 2 + 1]{};
            for (size_t i = 0; i < kStatusDiagnosticSize; ++i) {
                std::snprintf(status_hex + i * 2, 3, "%02x", status_recoil[i]);
            }
            __android_log_print(
                ANDROID_LOG_INFO, "WBCSelfWeaponRaw",
                "pawn=%" PRIxPTR " links=%d status=%d p=%" PRIxPTR
                " s=%" PRIxPTR " m=%" PRIxPTR " state=0x%x primary_id=%d"
                " enabled=%u status_id=%d valid=%u fired=%u head=%s",
                pawn, weapon_snapshot.links_read ? 1 : 0,
                weapon_snapshot.status_recoil_read ? 1 : 0,
                weapon_snapshot.primary_weapon, weapon_snapshot.shoot_weapon,
                weapon_snapshot.melee_weapon, weapon_snapshot.firing_state,
                weapon_snapshot.primary_weapon_id,
                static_cast<unsigned>(weapon_snapshot.status_enabled),
                weapon_snapshot.status_weapon_id,
                static_cast<unsigned>(weapon_snapshot.status_weapon_valid),
                static_cast<unsigned>(weapon_snapshot.status_fired), status_hex);
            last_pawn = pawn;
            last_primary = weapon_snapshot.primary_weapon;
            last_shoot = weapon_snapshot.shoot_weapon;
            last_melee = weapon_snapshot.melee_weapon;
            last_firing_state = weapon_snapshot.firing_state;
            last_primary_id = weapon_snapshot.primary_weapon_id;
            std::memcpy(last_status, diagnostic_status,
                        kStatusDiagnosticSize);
            have_last_status = true;
        }
    }
#endif

    // CurCameraStatus 是 FSGPlayerCameraState(Size 0x2), 后面紧跟 Pad_0x123A[0x6]。
    // 只读那 2 个字节, 免得把 padding 卷进比较里。
    uint16_t camera_status = 0;
    if (!drv->readv(pawn + kRecoilAimingStateOffset,
                    &camera_status,
                    sizeof(camera_status))) {
        camera_status = 0;
    }
    weapon_snapshot.aiming_state = static_cast<int>(camera_status);

    SelfData.bAiming =
        UE4::Offsets::AShooterCharacter::IsScopedCameraState(weapon_snapshot.aiming_state);
    SelfData.bIsCrouched = (drv->read<uint8_t>(pawn + UE4::Offsets::ACharacter::bIsCrouched) & 0x01) != 0;
    const bool status_id_matches_primary =
        weapon_snapshot.status_weapon_id > 0 &&
        weapon_snapshot.status_weapon_id == weapon_snapshot.primary_weapon_id;
    const bool status_id_known = IsKnownWeaponId(weapon_snapshot.status_weapon_id);
    const bool status_weapon_authoritative =
        weapon_snapshot.status_recoil_read &&
        (weapon_snapshot.status_enabled != 0 ||
         weapon_snapshot.status_weapon_valid != 0) &&
        (status_id_known || status_id_matches_primary);
    if (status_weapon_authoritative) {
        // CachedCurWeapon can remain the previous firearm while an ability is
        // equipped. The animation status explicitly describes the current
        // held object, including non-firearm skill ids, so it must win.
        SelfData.WeaponId = weapon_snapshot.status_weapon_id;
    } else {
        const int weapon_ids[] = {
            weapon_snapshot.primary_weapon_id,
            weapon_snapshot.status_weapon_id,
        };
        SelfData.WeaponId = PickWeaponId(weapon_ids, 2);
    }
    const bool weapon_changed = !same_pawn || previous.WeaponId != SelfData.WeaponId;

    // The local pawn uses the same ASGShootWeapon clip fields as character
    // actors. Keep this read on the published self snapshot so the status bar
    // can refresh after each shot without touching the UI/render thread memory.
    if (ClassifyHeldWeapon(SelfData.WeaponId).kind == EHeldWeaponKind::Gun) {
        int ammo_cur = 0;
        int ammo_max = 0;
        int ammo_reserve = 0;
        if (ReadSelfWeaponAmmo(drv, pawn, ammo_cur, ammo_max, ammo_reserve)) {
            SelfData.AmmoCur = ammo_cur;
            SelfData.AmmoMax = ammo_max;
            SelfData.AmmoReserve = ammo_reserve;
        } else if (same_pawn && !weapon_changed) {
            SelfData.AmmoCur = previous.AmmoCur;
            SelfData.AmmoMax = previous.AmmoMax;
            SelfData.AmmoReserve = previous.AmmoReserve;
        }
    } else if (weapon_changed) {
        SelfData.AmmoCur = 0;
        SelfData.AmmoMax = 0;
        SelfData.AmmoReserve = 0;
    }
    if (same_pawn && !weapon_changed) {
        SelfData.bHasSpike = previous.bHasSpike;
    }
    if (IsSpikeWeaponId(SelfData.WeaponId)) {
        SelfData.bHasSpike = true;
    } else if (weapon_changed || SpikeCarrierDueThisFrame) {
        SelfData.bHasSpike = HasSpikeCarrierFlag(drv, pawn);
    }

    const bool fire_state =
        UE4::Offsets::AShooterCharacter::IsWeaponStateFiring(weapon_snapshot.firing_state);
    const bool melee = SelfData.WeaponId == 10901 || SelfData.WeaponId == 10902;
    SelfData.bFiring = fire_state && !melee;

    ReadWeaponRecoil(drv, pawn, SelfData, weapon_snapshot);

    if (weapon_snapshot.links_read) {
        SelfData.WeaponProxyAddress = IsValidPtr(weapon_snapshot.primary_weapon)
            ? weapon_snapshot.primary_weapon : 0;
        SelfData.ShootWeaponAddress = IsValidPtr(weapon_snapshot.shoot_weapon)
            ? weapon_snapshot.shoot_weapon : 0;
        SelfData.MeleeWeaponAddress = IsValidPtr(weapon_snapshot.melee_weapon)
            ? weapon_snapshot.melee_weapon : 0;
    } else if (same_pawn) {
        SelfData.WeaponProxyAddress = previous.WeaponProxyAddress;
        SelfData.ShootWeaponAddress = previous.ShootWeaponAddress;
        SelfData.MeleeWeaponAddress = previous.MeleeWeaponAddress;
    }
    if (read_weapon_names) {
        // Ability actors can reuse the same weapon pointer. Re-read names while
        // the route signal is active so a cached firearm name cannot make an
        // ordinary skill look like a gun or hide an explicitly supported ult.
        const bool refresh_routed_weapon_names = SelfData.bUltimateRouteSignal;
        auto read_weapon_name = [&](uintptr_t actor,
                                    uintptr_t previous_actor,
                                    std::string& previous_actor_name,
                                    std::string& previous_class_name,
                                    std::string& actor_name,
                                    std::string& class_name) {
            if (!IsValidPtr(actor)) return;
            if (!refresh_routed_weapon_names && same_pawn && actor == previous_actor &&
                (!previous_actor_name.empty() || !previous_class_name.empty())) {
                actor_name = std::move(previous_actor_name);
                class_name = std::move(previous_class_name);
                return;
            }
            actor_name = ReadActorName(drv, actor);
            class_name = ReadClassNameByClassPtr(drv, ReadActorClassPtr(drv, actor));
        };
        read_weapon_name(SelfData.WeaponProxyAddress,
                         previous.WeaponProxyAddress,
                         previous.WeaponActorName,
                         previous.WeaponClassName,
                         SelfData.WeaponActorName,
                         SelfData.WeaponClassName);
        read_weapon_name(SelfData.ShootWeaponAddress,
                         previous.ShootWeaponAddress,
                         previous.ShootWeaponActorName,
                         previous.ShootWeaponClassName,
                         SelfData.ShootWeaponActorName,
                         SelfData.ShootWeaponClassName);
        read_weapon_name(SelfData.MeleeWeaponAddress,
                         previous.MeleeWeaponAddress,
                         previous.MeleeWeaponActorName,
                         previous.MeleeWeaponClassName,
                         SelfData.MeleeWeaponActorName,
                         SelfData.MeleeWeaponClassName);
    }
}

bool FDataReader::RefreshRenderCamera(BaseRW* drv, FSelfData& self_inout) {
    if (drv == nullptr) {
        return false;
    }
    if (!IsValidPtr(self_inout.CameraManagerAddress)) {
        return false;
    }
    FSelfData scratch{};
    scratch.Fov = self_inout.Fov;
    if (!ReadCameraView(drv, self_inout.ControllerAddress,
                        self_inout.CameraManagerAddress, scratch)) {
        return false;
    }
    self_inout.CameraLocation = scratch.CameraLocation;
    self_inout.ViewOrigin = scratch.ViewOrigin;
    self_inout.CameraRotation = scratch.CameraRotation;
    self_inout.CameraPitch = scratch.CameraPitch;
    self_inout.CameraYaw = scratch.CameraYaw;
    self_inout.Fov = scratch.Fov;
    self_inout.bCameraValid = true;
    return true;
}
