#include "reader.h"
#include "game_state.h"

#include "reader_detail.h"
#include <cmath>
#include <cstring>

using namespace codv::reader_detail;

namespace {

bool ReadZenMeshDirectPosition(BaseRW* drv, uintptr_t mesh, Vector3& out)
{
    out = {};
    if (!drv || !UE4::Offsets::Address::IsCoordPtr(mesh)) {
        return false;
    }

    float raw[3] = {};
    if (!drv->readv(mesh + UE4::Offsets::USkinnedMeshComponent::DirectPosition,
                    raw,
                    sizeof(raw))) {
        return false;
    }

    // ZEN sub_48CA70 mesh path: mesh+0x1F0 verbatim. The -100 Z adjustment
    // belongs only to the position-pool and AK branches.
    Vector3 pos{raw[0], raw[1], raw[2]};
    if (!pos.IsFinite()) {
        return false;
    }
    out = pos;
    return true;
}

} // namespace

Vector3 FDataReader::ReadCharacterPosition(BaseRW* drv, uintptr_t actor) {
    // ZEN self position (sub_4104989E0 @0x410498c48): RootComponent(0x198) ->
    // WorldLocation(0x118), a single 12-byte FVector — no z-100, no multi-level
    // chain. Decoded XOR consts: 1513914245^0x5A3C7E1D=0x198, 1513914117^key=0x118.
    const uintptr_t root = drv->read<uintptr_t>(actor + UE4::Offsets::AActor::RootComponent);
    if (!IsValidPtr(root)) return {};
    Vector3 pos{};
    if (!ReadVector3(drv, root + UE4::Offsets::USceneComponent::WorldLocation, pos)) {
        return {};
    }
    return pos;
}

bool FDataReader::ReadCharacterVelocity(BaseRW* drv, uintptr_t actor, Vector3& out_velocity) {
    out_velocity = {};

    // ZEN velocity (sub_410498CF0 @0x4104aa444): single source
    // RootComponent(0x198) -> ComponentVelocity(0x158). No CharacterMovement,
    // no RepMovement, no position-delta derivation. Decoded 1513914181^key=0x158.
    const uintptr_t root = drv->read<uintptr_t>(actor + UE4::Offsets::AActor::RootComponent);
    if (!IsValidPtr(root)) {
        return false;
    }

    Vector3 velocity{};
    if (ReadVector3Raw(drv, root + UE4::Offsets::USceneComponent::ComponentVelocity,
                       velocity, 500000.f) &&
        IsSaneVelocity(velocity)) {
        out_velocity = velocity;
        return true;
    }

    return false;
}

bool FDataReader::ReadCharacterRotation(BaseRW* drv, uintptr_t actor, FRotator& out_rotation) {
    out_rotation = {};

    // ZEN reads rotation only from RepMovement (actor+0x90+0x24); it has no
    // CharacterMovement(0x260) or RootComponent(0x140) rotation fallback.
    FRotator rep_rotation{};
    if (ReadRotator(drv,
                    actor + UE4::Offsets::FRepMovement::Base +
                        UE4::Offsets::FRepMovement::Rotation,
                    rep_rotation)) {
        out_rotation = rep_rotation;
        return true;
    }

    return false;
}

bool FDataReader::ResolveCharacterPosition(BaseRW* drv, uintptr_t actor, bool is_self,
                                            Vector3& out_pos, EPositionSource& out_source,
                                            uintptr_t* out_player_state,
                                            uintptr_t* inout_mesh_component,
                                            FBonePositions* out_recovery_bones,
                                             codv::recovered::ActorIdentity recovery_identity) {
    out_pos = {};
    out_source = EPositionSource::None;
    if (out_player_state) {
        *out_player_state = 0;
    }
    if (out_recovery_bones) {
        *out_recovery_bones = {};
    }

    // Mesh 指针按需解析：池命中路径根本不读 mesh，无条件读 = 每敌每帧一次白跑的 ioctl。
    uintptr_t mesh = inout_mesh_component ? *inout_mesh_component : 0;
    const auto resolve_mesh = [&]() -> uintptr_t {
        if (!IsValidPtr(mesh)) {
            mesh = drv->read<uintptr_t>(actor + UE4::Offsets::ACharacter::Mesh);
            if (inout_mesh_component) {
                *inout_mesh_component = mesh;
            }
        }
        return mesh;
    };

    if (is_self) {
        Vector3 pos = ReadCharacterPosition(drv, actor);
        if (IsMainCoordValid(pos)) {
            out_pos = pos;
            out_source = EPositionSource::SelfChain;
            return true;
        }
        (void)ReadZenMeshDirectPosition(drv, resolve_mesh(), pos);
        if (IsMainCoordValid(pos)) {
            out_pos = pos;
            out_source = EPositionSource::SelfChain;
            return true;
        }
        return false;
    }

    // PlayerState is only needed for identity fields populated on first_seen.
    if (out_player_state) {
        *out_player_state =
            drv->read<uintptr_t>(actor + UE4::Offsets::ACharacter::PlayerState);
    }

    if (CoordinateDecryptMode != 0) {
        const auto publish_sample = [&](const auto& sample, EPositionSource source) {
            if (inout_mesh_component) {
                *inout_mesh_component = static_cast<uintptr_t>(sample.mesh);
            }
            if (!sample.usable()) return false;
            // Both providers publish the mesh origin and bones from one sample.
            out_pos = {sample.render_position.x, sample.render_position.y,
                       sample.render_position.z};
            out_source = source;
            if (out_recovery_bones) {
                *out_recovery_bones = {};
                static_assert(BoneSlotCount == ::coordinate_recovery::kBoneCount,
                              "Recovery and renderer bone slots must match");
                for (int slot = 0; slot < BoneSlotCount; ++slot) {
                    Vector3* destination = out_recovery_bones->GetBonePtr(slot);
                    if (destination == nullptr) continue;
                    const auto& bone = sample.entity.bones[static_cast<size_t>(slot)];
                    *destination = {bone.x, bone.y, bone.z};
                    out_recovery_bones->bSlotValid[slot] = true;
                }
                out_recovery_bones->bHasAny = sample.entity.bones_valid == 1;
            }
            return true;
        };
        if (CoordinateDecryptMode == 1) {
            return publish_sample(RecoveredCoordinates.Read(actor, recovery_identity),
                                  EPositionSource::Decrypt1Coordinate);
        }
        if (!drv || GameState::GetWorld() != LastWorld ||
            SelfData.PawnAddress != LastPawn) {
            TopProCoordinates.Reset();
            return false;
        }
        const auto& sample = TopProCoordinates.Read(
            actor, {recovery_identity.class_address,
                    recovery_identity.health_component});
        if (GameState::GetWorld() != LastWorld ||
            SelfData.PawnAddress != LastPawn) {
            TopProCoordinates.Reset();
            return false;
        }
        return publish_sample(sample, EPositionSource::Decrypt2Coordinate);
    }

    bool resolved = false;
    Vector3 mesh_pos{};
    (void)ReadZenMeshDirectPosition(drv, resolve_mesh(), mesh_pos);
    if (IsMainCoordValid(mesh_pos)) {
        out_pos = mesh_pos;
        out_source = EPositionSource::Mesh1F0;
        resolved = true;
    }

    if (!resolved && bAkFallbackEnabled) {
        Vector3 ak_pos{};
        if (AkDiscovery.ReadAkPositionForActor(drv, actor, ak_pos)) {
            out_pos = ak_pos;
            out_source = EPositionSource::AkFallback;
            resolved = true;
        }
    }
    if (!resolved) {
        return false;
    }
    // AK uses a looser finite/non-zero gate than the direct mesh coordinate.
    if (out_source == EPositionSource::AkFallback) {
        return out_pos.IsFinite() &&
               (fabsf(out_pos.x) >= 1.0e-3f ||
                fabsf(out_pos.y) >= 1.0e-3f ||
                fabsf(out_pos.z) >= 1.0e-3f);
    }
    return IsMainCoordValid(out_pos);
}
