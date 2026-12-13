#pragma once

#include "spike_state.h"
#include "../utils/game_math.h"

#include <cstdint>
#include <string>

inline constexpr int BoneSlotCount = 15;

// 骨骼 15 槽顺序:
//  0 head
//  1 Neck
//  2 Pelvis
//  3 l_shoulder
//  4 r_shoulder
//  5 L_Elbow
//  6 R_Elbow
//  7 L_Hand
//  8 R_Hand
//  9 L_Hip
// 10 R_Hip
// 11 L_Knee
// 12 R_Knee
// 13 L_Foot
// 14 R_Foot
struct FBonePositions {
    Vector3 Head;
    Vector3 Neck;
    Vector3 Pelvis;
    Vector3 LeftShoulder;
    Vector3 RightShoulder;
    Vector3 LeftElbow;
    Vector3 RightElbow;
    Vector3 LeftHand;
    Vector3 RightHand;
    Vector3 LeftHip;
    Vector3 RightHip;
    Vector3 LeftKnee;
    Vector3 RightKnee;
    Vector3 LeftFoot;
    Vector3 RightFoot;

    bool bSlotValid[BoneSlotCount] = {};
    bool bHasAny = false;

    bool IsEmpty() const { return !bHasAny; }
    bool IsValid(int idx) const { return idx >= 0 && idx < BoneSlotCount && bSlotValid[idx]; }

    Vector3* GetBonePtr(int idx)
    {
        Vector3* bones[] = {
            &Head,          &Neck,         &Pelvis,
            &LeftShoulder,  &RightShoulder,
            &LeftElbow,     &RightElbow,
            &LeftHand,      &RightHand,
            &LeftHip,       &RightHip,
            &LeftKnee,      &RightKnee,
            &LeftFoot,      &RightFoot,
        };
        return (idx >= 0 && idx < BoneSlotCount) ? bones[idx] : nullptr;
    }

    const Vector3* GetBonePtr(int idx) const
    {
        return const_cast<FBonePositions*>(this)->GetBonePtr(idx);
    }
};

struct FBoneData {
    int HeadIndex = -1;
    int NeckIndex = -1;
    int PelvisIndex = -1;
    int LeftShoulderIndex = -1;
    int RightShoulderIndex = -1;
    int LeftElbowIndex = -1;
    int RightElbowIndex = -1;
    int LeftHandIndex = -1;
    int RightHandIndex = -1;
    int LeftHipIndex = -1;
    int RightHipIndex = -1;
    int LeftKneeIndex = -1;
    int RightKneeIndex = -1;
    int LeftFootIndex = -1;
    int RightFootIndex = -1;
    bool bValid = false;
};

struct FBoneTransformRaw {
    Vector4 rotation{};
    Vector3 translation{};
    Vector3 scale{};
};

static_assert(sizeof(FBoneTransformRaw) == 0x28, "FBoneTransformRaw must be 0x28 bytes");

struct FPlayerBoneTranslationCache {
    // primary raw[15] / backup raw[15] / smooth world[15]。
    // PrimaryValid/BackupValid 对齐 ZEN 的 bank-level +0x57C/+0x57D。
    FBoneTransformRaw PrimaryRaw[BoneSlotCount]{};
    FBoneTransformRaw BackupRaw[BoneSlotCount]{};
    Vector3 SmoothWorld[BoneSlotCount]{};
    uint16_t SmoothMask = 0;
    uint8_t PrimaryValid = 0;
    uint8_t BackupValid = 0;

    // SmoothWorld 对齐 ZEN +0x4C8 bank: 保存上一帧骨骼世界坐标，
    // 本帧 world 与 previous world 距离 <1000 时做 0.4*cur + 0.6*prev。
    // PrimaryRaw/BackupRaw 分别对应参考 primary/secondary raw bank。
    uintptr_t ContextMesh = 0;
    uint8_t ContextValid = 0;
};

enum class EPositionSource : uint8_t {
    None = 0,
    SelfChain,
    Decrypt1Coordinate,
    Mesh1F0,
    AkFallback,
    Decrypt2Coordinate,
};

struct FCharacterData {
    uintptr_t Address = 0;
    // 地址可能被 UE 对象池复用。缓存期间用 UClass 指针确认该地址仍是原角色，
    // 避免技能墙/技能物复用同一地址后继续沿用角色 HP、队伍和骨骼缓存。
    uintptr_t ClassAddress = 0;
    std::string PlayerName;
    FBonePositions BonePositions;
    Vector3 Position;
    Vector3 Velocity;
    FRotator Rotation;
    bool bPositionValid = false;
    bool bVelocityValid = false;
    bool bRotationValid = false;
    EPositionSource PositionSource = EPositionSource::None;
    bool bIsBot = false;
    int TeamId = 0;
    float CurrentHp = 0.f;
    float MaxHp = 0.f;
    float Armor = 0.f;
    float ArmorMax = 0.f;
    int AmmoCur = 0;
    int AmmoMax = 0;
    int HeroId = 0;
    int AvatarId = 0;
    // 1.25 Yoru ultimate/untargetable signal. When set, aim selection must
    // skip this character; it is not the local held-ultimate route signal.
    bool bUltimateRouteSignal = false;
    // Control-only state; never hides this character from ESP or radar.
    bool bAimExcludedByState = false;
    int WeaponId = 0;
    int64_t Uid = 0;
    bool bHasSpike = false;
    bool bIsCrouched = false;
    bool bRecentlyRendered = false;
    // SkinnedMeshComponent 指针缓存。Mesh ptr 在 actor 生命周期内只在重生时变,
    // 缓存后只在首次入库 / Mesh 兜底链触发时刷新。
    uintptr_t MeshAddress = 0;
    // HP chain (UHealthComponent::Chain0/1/2) cache: rarely changes in an actor's
    // lifetime, so cache hp3 and re-resolve only on cache miss / respawn.
    uintptr_t HealthComponentChain3 = 0;
    bool bHealthReadValid = false;
    uint8_t HealthReadFailStreak = 0;
    uint64_t HealthLastSuccessMs = 0;
    uintptr_t CachedBoneKey = 0;

    FPlayerBoneTranslationCache BoneCache;

    bool HasValidPosition() const { return bPositionValid && PositionSource != EPositionSource::None; }
};

struct FItemData {
    uintptr_t Address = 0;
    // Current UNetDriver actor-array entry. This is a cheap liveness anchor for
    // short-lived skill actors whose UObject memory remains readable after removal.
    uintptr_t ActorArrayEntryAddress = 0;
    // 与 FCharacterData::ClassAddress 同理，防止 actor 地址复用后保留上一技能物的
    // SkillKind/DisplayName，导致 Utility（例如冰墙）沿用 Destroyable 分类。
    uintptr_t ClassAddress = 0;
    uintptr_t OwnerAddress = 0;
    uintptr_t Owner2Address = 0;
    uintptr_t InstigatorAddress = 0;
    // 敌我解析诊断: 实际命中的 Pawn/PlayerState 与 CampID。
    uintptr_t ResolvedTeamActorAddress = 0;
    uintptr_t ResolvedTeamPlayerStateAddress = 0;
    int ResolvedTeamId = 0;
    std::string ModelName;
    std::string ClassName;
    std::string DisplayName;
    Vector3 Position;
    Vector3 Velocity;
    Vector3 AimPosition;
    uintptr_t FlashRootComponent = 0;
    bool bFlashMotionValid = false;
    bool bVelocityValid = false;
    bool bAimPositionValid = false;
    uint32_t Color = 0xFFFFFFFF; // ABGR
    uint8_t SkillKind = 0; // 0=普通物资；1 destroyable；2 flash；3 damage；4 utility；5 smoke；6 iso；7 exp；8 pickup weapon
    // EItemNameCategory。DisplayName 的绘制分类, 入库/改名时算一次
    // (ClassifyItemName), 绘制侧 ShouldDrawWorldItem 只读它 —— 此前每 item 每帧
    // 要跑最多 57 次 strcmp。
    uint8_t NameCategory = 0;
    // SpikeStage。ClassName/ModelName/DisplayName 的纯字符串判定结果, 入库/改名时
    // 算一次 (ComputeSpikeStage)。之前 IsSpikeItem/GetSpikeStage 每次调用都要跑最多
    // 8 次 std::string::find —— reader 每 tick 在 6 个点上对每个 item 问一遍, 而这三个
    // 名字入库后就再不变。
    uint8_t SpikeStageCached = 0;
    // A pickup actor can keep a readable root/position after it is hidden.
    // Reader clears this on an inactive or unreadable pickup before publish.
    bool bSpikeVisible = true;
    // 表扫描给出的烟雾总寿命 (ClassName 命中项)。0 = 表里没有寿命项。
    float SmokeLifetimeFromClass = 0.f;
    int8_t TeamSide = -1; // 技能物队伍结果: -1 unknown, 0 same team, 1 enemy
    int WeaponId = 0; // 掉落武器: ASGPickUpWrapperActor::ResID
    uint64_t LastRefreshMs = 0;
    bool bSkyeSignalValid = false;
    bool bSkyeSignalActive = false;
    uint32_t FlashEventSequence = 0;
    uint64_t VyseActivationMs = 0;
    bool bSmokeLifetimeValid = false;
    uint64_t SmokeFirstSeenMs = 0;
    float SmokeRemainingTime = 0.f;
    float SmokeTotalTime = 0.f;

    // Reader-owned clock; removed automatically with this actor entry.
    codv::spike::ClockState SpikeClock;
};

struct FSpikeState {
    bool bActive = false;
    bool bCanDefuse = false;
    bool bDefusing = false;
    bool bDefused = false;
    bool bStateValid = false;
    bool bHalfDefuse = false;
    bool bPositionValid = false;
    bool bTimerValid = false;
    bool bDefuseProgressValid = false;
    float RemainingTime = 0.f;
    float TotalTime = 45.f;
    float Progress = 0.f;
    float DefuseProgress = 0.f;
    float DefuseRemainingTime = 7.f;
    uint8_t Site = 0; // 0 unknown, 1 A, 2 B, 3 C
    Vector3 Position;
    uintptr_t ActorAddress = 0;
    uint64_t FirstSeenMs = 0;
    uint64_t LastSeenMs = 0;
};

struct FSelfData {
    uintptr_t PawnAddress = 0;
    uintptr_t ControllerAddress = 0;
    Vector3 Position;
    Vector3 CameraLocation;
    Vector3 ViewOrigin;
    // 视觉相机旋转, 来源: APlayerCameraManager::CameraCachePrivate.POV.Rotation
    // 用途: WorldToScreen / 自瞄基准。含呼吸/ADS/视觉后坐力位移，
    FRotator CameraRotation;
    // 它会在陀螺/触摸输出阶段叠进 yaw_error/pitch_error；不要再接 SDK BoneRecoilAngle。
    // Keep signed pitch/yaw; do not use SDK BoneRecoilAngle or abs-style one-way pulling.
    bool bRecoilCorrectionValid = false;
    float RecoilBase0 = 0.f;
    float RecoilBase1 = 0.f;
    int RecoilAimingState = 0;
    int RecoilWeaponId = 0;
    float RecoilTablePitch = 0.f;
    float RecoilTableYaw = 0.f;
    float CameraYaw = 0.f;
    float CameraPitch = 0.f;
    int TeamId = 0;
    int HeroId = 0;
    int AvatarId = 0;
    int64_t Uid = 0;
    float CurrentHp = 0.f;
    float MaxHp = 0.f;
    float Armor = 0.f;
    float ArmorMax = 0.f;
    uintptr_t HealthComponentChain3 = 0;
    bool bAiming = false;
    bool bFiring = false;
    // Both current-weapon sources were read successfully and explicitly
    // reported no held weapon. This is distinct from a driver read failure.
    bool bConfirmedNoHeldWeapon = false;
    // Zenith 1.23 AimBot reads pawn+0x450 as a non-zero ultimate-route hint.
    // This is deliberately separate from physical weapon firing state.
    bool bUltimateRouteSignal = false;
    bool bIsCrouched = false;
    bool bValid = false;
    bool bCameraValid = false;
    int WeaponId = 0;
    int AmmoCur = 0;
    int AmmoMax = 0;
    int AmmoReserve = 0;
    bool bHasSpike = false;
    uintptr_t CameraManagerAddress = 0;
    uintptr_t ShootWeaponAddress = 0;
    uintptr_t WeaponProxyAddress = 0;
    uintptr_t MeleeWeaponAddress = 0;
    std::string WeaponActorName;
    std::string WeaponClassName;
    std::string ShootWeaponActorName;
    std::string ShootWeaponClassName;
    std::string MeleeWeaponActorName;
    std::string MeleeWeaponClassName;
    float Fov = 103.f;
};
