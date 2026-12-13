#pragma once

#include <cstdint>
#include <cstddef>

namespace UE4::Offsets {


namespace Address {
constexpr uintptr_t UserMin = 0x10000;
constexpr uintptr_t UserMax = 0x7FFFFFFFFFFF;
constexpr uintptr_t WorldMin = 0x6000000000;
constexpr uintptr_t WorldMax = 0x8000000000;
constexpr uintptr_t CoordPtrMin = 0x10000001ULL;
constexpr uintptr_t CoordPtrMax = 0x10000000000ULL;

inline bool IsValid(uintptr_t Address)
{
    return Address > UserMin && Address < UserMax;
}

inline bool IsWorld(uintptr_t Address)
{
    return IsValid(Address) && Address >= WorldMin && Address <= WorldMax;
}

inline bool IsCoordPtr(uintptr_t Address)
{
    return Address >= CoordPtrMin && Address < CoordPtrMax;
}
} // namespace Address

namespace Limits {
// The current client exposes roughly 600 entries in UNetDriver::Actors during
// a live round. 500 was a stale guard from an older build and made a valid
// world fail IsWorldValidDeep(), disabling the reader and all ESP output.
// Keep a generous upper bound to reject corrupt pointers without rejecting
// normal lobby/round actor populations.
constexpr int MaxActors = 4096;
constexpr int BoneSlotCount = 15;
constexpr int ReadFailTolerance = 120;
constexpr uint64_t FiringEdgeWindowMs = 200;
constexpr uint64_t FiringHoldWindowMs = 3500;
} // namespace Limits

namespace CODV {
constexpr const char* PackageName = "com.tencent.tmgp.codev";
constexpr const char* LibUE4Name = "libUE4.so";
} // namespace CODV

// libUE4.so 模块内偏移。每次游戏大版本必改, 改这里的同时必须同步
// third_party/physx_core/src/Game/px_types.h 的 OffsetPhysxInstancePtr。
namespace Global {
// 1.25.0 supplied SDK/offset table. All four are module-relative roots.
constexpr uintptr_t GWorld = 0xB7BA1F0;
constexpr uintptr_t GNames = 0xB47A948;
constexpr uintptr_t PhysxInstance = 0xB85B468;
constexpr uintptr_t ViewProjectionRoot = 0xB7D6928; // ->+0x10 ->+8 ->+0x690
} // namespace Global

namespace PointerChain {
constexpr uintptr_t GWorld0 = 0x70;
constexpr uintptr_t GWorld1 = 0x70;
constexpr uintptr_t GNames0 = 0x8;
constexpr uintptr_t GNames1 = 0x10;
} // namespace PointerChain

namespace UWorld {
constexpr uintptr_t PersistentLevel = 0x30;
constexpr uintptr_t NetDriver = 0x38;
constexpr uintptr_t GameState = 0x1C0;
// 1.25 SDK data supplied by the user. These are kept separate from the
// decryption actor array used by ActorArrayResolver.
constexpr uintptr_t WorldActorsArray = 0x98;
constexpr uintptr_t WorldActorsCount = 0xA0;
constexpr uintptr_t PureCharacterArray = 0x2E0; // reached from World+0x198
} // namespace UWorld

namespace AGameStateBase {
constexpr uintptr_t ReplicatedWorldTimeSeconds = 0x2F4;
} // namespace AGameStateBase

namespace ASGBaseCharacter {
// 1.25 SDK: CurrentRoundPhase. The phase codes are the game's
// EWinGameRoundPhase (Ready=1, Fighting=2, Finished=3, C4Time=4).
constexpr uintptr_t CurrentRoundPhase = 0x1740;
} // namespace ASGBaseCharacter

namespace UNetDriver {
constexpr uintptr_t ServerConnection = 0x88;   //  FNetConnection*                               ServerConnection;
constexpr uintptr_t ActorsArray = 0x568;
constexpr uintptr_t ActorsCount = 0x570;
constexpr uintptr_t ActorEntryStride = 0x10;
constexpr uintptr_t ActorPtrOffset = 0x48;
} // namespace UNetDriver

namespace UNetConnection {
constexpr uintptr_t PlayerController = 0x30;
} // namespace UNetConnection

namespace ULevel {
constexpr uintptr_t LevelMapCodeNameHash = 0x498;    //FGuidLevelBuildDataId;   // 0x0498(0x0010) 获取地图关卡
} // namespace ULevel

namespace UObject {
constexpr uintptr_t ClassPrivate = 0x10;
constexpr uintptr_t NamePrivate = 0x18;
} // namespace UObject

namespace UClass {
constexpr uintptr_t NamePrivate = UObject::NamePrivate;
} // namespace UClass

namespace AActor {
constexpr uintptr_t ReplicatedMovement = 0x90;
constexpr uintptr_t bHidden = 0x61;  //   char   bHidden;   // 0x0061(0x0001)
constexpr uint8_t bHiddenMask = 0x01;
constexpr uintptr_t ActorFlags65 = 0x65;
// 1.24 SDK: AActor::bActorIsBeingDestroyed is bit 4 at 0x65 (Mask 0x10).
constexpr uint8_t bBeingDestroyedMask = 0x10;
constexpr uintptr_t Owner = 0x140;    //  AActor*                                       Owner;
constexpr uintptr_t Instigator = 0x180;
constexpr uintptr_t RootComponent = 0x198;
} // namespace AActor

// BP_AGT_IS_E_ShootBall_C keeps the visual ball allocated after impact. The
// blueprint consumes this byte immediately when the ball is spent; actor/root
// lifetime fields remain valid until the later array removal.
namespace IsoBallActor {
constexpr uintptr_t ConsumedSignal = 0x6D8;
constexpr uint8_t ConsumedMask = 0x01;
} // namespace IsoBallActor

// BP_AGT_FA_E_Haunt_C keeps the deployed red eye as a separate scene
// component.  The actor root is the ground placement; this pointer is the
// component whose world location follows the elevated red target.
namespace HauntActor {
constexpr uintptr_t AimComponent = 0x958;
} // namespace HauntActor

// GAA_AGT_RE_C_BulletActor_C clears this bit on impact while the actor and
// root component remain allocated for the destruction effect.
namespace BlindEyeActor {
constexpr uintptr_t ActiveSignal = 0x4A9;
constexpr uint8_t ActiveMask = 0x01;
} // namespace BlindEyeActor

// BP_AGT_RA_C_Robot_v2_C clears bit 3 immediately when the bot is destroyed.
// The UObject and actor-array entry remain readable during the destruction
// effect, so generic actor liveness alone leaves a stale aim point.
namespace BombCarActor {
constexpr uintptr_t ActiveSignal = AActor::ActorFlags65;
constexpr uint8_t ActiveMask = 0x08;
} // namespace BombCarActor

namespace SkillAimOffsets {
constexpr uintptr_t DamageAimObject = 0x628;  //爆能器
constexpr uintptr_t DamageAimPosition = 0xDC;
} // namespace SkillAimOffsets

namespace ACharacter {
constexpr uintptr_t Mesh = 0x328;
constexpr uintptr_t PlayerState = 0x2E8; //    ACVPlayerState*                               PlayerState;
constexpr uintptr_t bIsCrouched = 0x400;  //  char    bIsCrouched;   // 0x0400(0x0001)
constexpr uintptr_t CurrentCameraFov = 0x1710;   // float CurCameraFOV, 1.25 SDK
// 音频源 id 位于 SGBaseCharacter 的未反射补位中。1.25 SDK 只能确认
// TppViewModeTag=0x1394，不能证明补位里的具体字段位置，因此禁用旧值。
constexpr uintptr_t AudioSourceId = 0;
constexpr float MeshRootZOffset = -100.0f;
} // namespace ACharacter

// SGBasePawn(: Pawn) 是 Character 分支的兄弟类而非祖先, self pawn 不走它,
// 其 0x540 在 Character 布局里落进 Character::RepRootMotion(0x4F0+0x98)。namespace 已删。
namespace SGBaseCharacter {
// 1.25.0 SDK: CachedMotionStatus 前新增 0x10 字节，以下成员相对 1.24 整体 +0x10。
constexpr uintptr_t CurCameraStatus = 0x1248;
// = CachedWeaponStatus + FSGPawnWeaponAnimStatus::BoneRecoilAngle(0x24)。
// 1.23 时 BoneRecoilAngle 在 0x1C, 1.24 前面插了 ScopeTime 后挪到 0x24, 所以这里
// 不是简单的 +0x20 —— reader_self.cpp 的 kRecoilOffset static_assert 跟着一起改。
constexpr uintptr_t RecoilBaseData = 0x1004;
constexpr uintptr_t CachedWeaponStatus = 0x0FE0;
// 以下四个是 reader_self.cpp 那次 0x1C 字节 links 批量读的基址与布局依据:
// CachedCurWeapon 是基址(AWeapon::WeaponPtrPrimary), CachedWeaponState 决定读取长度,
// ShootWeapon/MeleeWeapon 由 static_assert 校验 +0x08/+0x10 布局。别当死常量删。
constexpr uintptr_t CachedCurWeapon = 0x1528;
constexpr uintptr_t CachedCurShootWeapon = 0x1530;
constexpr uintptr_t CachedCurMeleeWeapon = 0x1538;
constexpr uintptr_t CachedWeaponState = 0x1540;
} // namespace SGBaseCharacter

// ScriptStruct Gameplay.SGPawnWeaponAnimStatus。1.24.0 结构体 0xA0 -> 0xA8:
// IsScope(0x19) 之后插了 float ScopeTime(0x1C), 把 IsFired 从 0x1A 推到 0x20,
// BoneRecoilAngle 从 0x1C 推到 0x24。前面的 Enabled/CurWeaponID/IsCurWeaponValid 没动。
namespace SGPawnWeaponAnimStatus {
constexpr uintptr_t Enabled = 0x00;
constexpr uintptr_t CurWeaponID = 0x10;
constexpr uintptr_t IsCurWeaponValid = 0x18;
constexpr uintptr_t IsFired = 0x20;           // 1.23: 0x1A
constexpr uintptr_t BoneRecoilAngle = 0x24;   // 1.23: 0x1C
} // namespace SGPawnWeaponAnimStatus

namespace APlayerState {
// Engine.PlayerState
constexpr uintptr_t Score = 0x2C8;   // float — 局内战斗分，名单 ACS 优先展示
constexpr uintptr_t PlayerId = 0x2CC;  //int32_t     PlayerId;
constexpr uintptr_t Ping = 0x2D0;  // char      Ping;
constexpr uintptr_t BotFlags = 0x2D2;  //bIsABot;
constexpr uint8_t IsBotMask = 0x08;
constexpr uintptr_t PlayerNamePrivate = 0x3A0;
// SGBasePlayerState。1.24.0 在 Uid 之后插了 FString OpenID(0x4A0, 0x10 字节),
// 从 PlayerKey 起整体 +0x10; 且 TeamId 从 int32 变成 int64, 使 CampID 再 +0x4,
// AgentId/AvatarID 净位移 +0x14。类大小 0x718 -> 0x728。
constexpr uintptr_t Uid = 0x498;  //int64_t         Uid;   (未变)
constexpr uintptr_t PlayerKey = 0x4B0;  // 1.23: 0x4A0
constexpr uintptr_t TeamId = 0x4B8;     // int64_t(1.23 是 int32_t @0x4A8)
constexpr uintptr_t CampID = 0x4C0;     // 1.23: 0x4AC
constexpr uintptr_t AgentId = 0x4CC;    // 1.23: 0x4B8
constexpr uintptr_t HeroId = AgentId;
constexpr uintptr_t AvatarId = 0x4D0;   // 1.23: 0x4BC
constexpr uintptr_t PlayerDisplayNamePrivate = 0x818;  // ACVPlayerState, 1.23: 0x808
} // namespace APlayerState

// Gameplay.SGPickUpWrapperActor : ALuaActor (Class Size 0x668)
// 只保留 reader_items.cpp 掉落武器路径实读的两个字段。
namespace ASGPickUpWrapperActor {
constexpr uintptr_t ResID = 0x3C0;  // int32_t ResID  — 武器资源ID, 兼准入过滤
constexpr uintptr_t Count = 0x3C4;  // int32_t Count  — 堆叠数, <=0 为池中空壳
} // namespace ASGPickUpWrapperActor

namespace FSkeletalMeshComponent {
constexpr uintptr_t AnimScriptInstance = 0x780;
} // namespace FSkeletalMeshComponent

namespace CVSpikeWeaponAnimInstance {
constexpr uintptr_t bRotatingToDefuse = 0x2B8;
constexpr uintptr_t Progress = 0x2BC;
constexpr uintptr_t LifeProgress = 0x2C0;
constexpr uintptr_t CacheDefused = 0x2C8;
} // namespace CVSpikeWeaponAnimInstance

namespace SpikeActor {
// Fuzz 4.2: actor fields, not CVSpikeWeaponAnimInstance. GameState offsets
// also match UEDump3r; these private actor fields are verified in the sample.
constexpr uintptr_t SpawnTime = 0xF8;
constexpr uintptr_t PlantDuration = 0x790;
constexpr uintptr_t DefuseDuration = 0x794;
constexpr uintptr_t Defusing = 0x7A4;
constexpr uintptr_t DefuseStart = 0x7A8;
constexpr uintptr_t FuseStart = 0x7EC;
constexpr uintptr_t FuseEnd = 0x7F0;
constexpr uintptr_t Extension = 0x808;
constexpr uintptr_t Defused = 0x828;
constexpr uintptr_t Timer = 0x378;
constexpr uintptr_t TimerFinished = 0x34;
constexpr uintptr_t TimerStart = 0x38;
constexpr float DefaultTotalSeconds = 45.0f;
} // namespace SpikeActor

namespace USceneComponent {
constexpr uintptr_t WorldLocation = 0x118;
constexpr uintptr_t RelativeRotation = 0x140;
constexpr uintptr_t ComponentVelocity = 0x158;
} // namespace USceneComponent



//一些技能的时间  被闪的功能
namespace AntiFlashActor {
// ZEN init @0x410518234..0x41051827C: (0x5A3C7E0D + 0x6F) ^ 0x5A3C7E1D = 0x61。
// 解出来就是 AActor::bHidden —— ZEN 拿"鹰被隐藏"的上升沿当引爆时刻,
// 不是独立的激活字段。别写死 0x61/0x01, 跟着 AActor 走, 否则 bHidden 一挪位
// 这里会静默读到隔壁字节, 翻转沿永不到来 = 背闪对 Skye 完全不响应且无报错。
constexpr uintptr_t SkyeActivationSignal = AActor::bHidden;
constexpr uint8_t SkyeActivationMask = AActor::bHiddenMask;
constexpr float SkyeLaunchSpeed = 500.0f;
// Vyse FlowerActor 的 TArray<FName> 事件表: +0x700 = Data, +0x708 = Num。
// SDK dump 解析不出这块(蓝图动态属性), 靠运行时反查 FName 字符串确认。
constexpr uintptr_t VyseEventArray = 0x700;
constexpr uintptr_t VyseEventCount = 0x708;
constexpr int32_t VyseMaxEventCount = 499;
} // namespace AntiFlashActor

  //全图
namespace AkAudioDevice {
// 1.24 used libUE4+0x0B498F08, followed by +0x08/+0x48/+0x20.
// +0x0B498F00 was the owning object/count slot, not the pointer consumed there.
// 跨版本定位法(别再靠肉眼翻): 该 obj 的 xref 画像是唯一指纹 —— 恰好 44 处 STR / 0 处 LDR /
// 93 处取址, 由 ~44 个 0x98 字节的静态初始化桩重复写入; 配套消费者四件套大小固定为
// 0x38(init_array guard) / 0x0c(return &obj) / 0x4c(节点构造, 显式读 obj+8) / 0x54(节点析构)。
// 1.23 = 0x0B2C3C00 (obj 0x0B2C3BF8, 初始化桩 sub_96EC5C0, 消费者 sub_968D3B4)
// 1.25 dump does not expose this non-UPROPERTY global. Disable the stale 1.24
// address until its xref signature is relocated in the new libUE4.so.
constexpr uintptr_t GlobalPtrOffset = 0;
constexpr uintptr_t Chain0 = 0x08;
constexpr uintptr_t Chain1 = 0x48;
constexpr uintptr_t Chain2 = 0x20;
constexpr uintptr_t SourceArray = 0x1E0;
constexpr uintptr_t SourceCount = 0x1E8;
constexpr uintptr_t SourceEntryPtrStride = sizeof(uintptr_t);
constexpr uintptr_t SourceOwnerId = 0x0C;     // HIDWORD(read64(source+0x08))
constexpr uintptr_t SourcePosition = 0x58;    // FVector
constexpr int MaxSourceCount = 0x31;
constexpr uintptr_t SourceIdOffset = ACharacter::AudioSourceId; // 固定 actor+AudioSourceId, 不做候选探测
constexpr uint64_t CacheTtlMs = 3000;
constexpr float JitterRadius = 80.0f;
} // namespace AkAudioDevice


namespace USkinnedMeshComponent {
constexpr uintptr_t ComponentToWorld = 0x1E0;
constexpr uintptr_t DirectPosition = 0x1F0;
constexpr uintptr_t SkeletalMesh0 = 0x550;
constexpr uintptr_t BoneArray = 0x580;
// 0x6D7 是 8 个 bool 挤成的一个位域字节, 按 SDK 声明顺序 bit0..bit7:
//   0x01 bHideSkin / 0x02 bPerBoneMotionBlur / 0x04 bComponentUseFixedSkelBounds
//   0x08 bConsiderAllBodiesForBounds / 0x10 bSyncAttachParentLOD
//   0x20 bCanHighlightSelectedSections / 0x40 bRecentlyRendered
//   0x80 bCastCapsuleDirectShadow
// 我们要的是 bit6 = bRecentlyRendered。别按邻位改 mask: 同一个字节读错位不报错,
// 只会让可见性判定整体失效(bConsiderAllBodiesForBounds 近乎恒 0 = 所有人判成没渲染)。
constexpr uintptr_t RecentlyRenderedByte = 0x6D7;
constexpr uint8_t RecentlyRenderedMask = 0x40;     // bit6 bRecentlyRendered
constexpr uintptr_t BoneTransformStride = 48;
} // namespace USkinnedMeshComponent

namespace USkeletalMesh {
constexpr uintptr_t RefSkeletonBoneInfo = 0x1E0;
constexpr size_t RefBoneInfoStride = 0x0C;
constexpr int MaxScanBoneCount = 200;
constexpr uintptr_t SkelMeshOffsets[] = {
    USkinnedMeshComponent::SkeletalMesh0,
};
} // namespace USkeletalMesh

namespace APlayerController {
constexpr uintptr_t ControlRotation = 0x330;  //FRotator ControlRotation
constexpr uintptr_t Pawn = 0x2F8;  //APawn* Pawn
constexpr uintptr_t AcknowledgedPawn = 0x348;
constexpr uintptr_t PlayerCameraManager = 0x360;
constexpr uintptr_t TargetViewRotation = 0x374;
} // namespace APlayerController

namespace FCameraCacheEntry {
constexpr uintptr_t POV = 0x10;
} // namespace FCameraCacheEntry

namespace FMinimalViewInfo {
constexpr uintptr_t Location = 0x00;
constexpr uintptr_t Rotation = 0x18;
constexpr uintptr_t FOV = 0x24;
} // namespace FMinimalViewInfo

namespace APlayerCameraManager {
// reader_self.cpp 走一次 0x28 批量 readv 把 POV 整块捞回来(Location/Rotation/FOV
// 同在一个 FMinimalViewInfo 里), 所以这里只需要 cache 基址, 不需要逐字段绝对偏移。
// 曾经的 CacheLocation/LastPrivateFov 那 12 个组合常量已随批量读作废, 已删。
constexpr uintptr_t CameraCache = 0x0340;         // FCameraCacheEntry, 0x610
constexpr uintptr_t CameraCachePrivate = 0x1BD0;  // 同布局, 优先读这个
} // namespace APlayerCameraManager

namespace UMovementComponent {
constexpr uintptr_t Velocity = 0xDC;
} // namespace UMovementComponent

namespace UCharacterMovementComponent {
constexpr uintptr_t LastUpdateRotation = 0x260;
constexpr uintptr_t LastUpdateVelocity = 0x27C;
} // namespace UCharacterMovementComponent

namespace FRepMovement {
constexpr uintptr_t Base = AActor::ReplicatedMovement;
constexpr uintptr_t LinearVelocity = 0x00;
constexpr uintptr_t Location = 0x18;
constexpr uintptr_t Rotation = 0x24;
} // namespace FRepMovement

namespace AShooterCharacter {
// The 1.25 table assigns 0x450 to local Jett/Neon ultimate routing and 0x13B8
// to Yoru target exclusion. They are intentionally separate semantics.
// 1.25 hero-specific ultimate route signals supplied with the SDK data.
constexpr uintptr_t JettNeonUltimateRouteSignal = 0x450; // 1-byte flag
constexpr uintptr_t YoruUltimateRouteSignal = 0x13B8;     // 4-byte flag
// fuzz v4.2 target-state filter: 4-byte values 1/2 exclude aim candidates.
// This is independent of both hero-specific route signals above.
constexpr uintptr_t TargetAimExclusionState = 0x1328;
// Backward-compatible name for code that only needs the common Jett/Neon path.
constexpr uintptr_t ZenithUltimateRouteSignal = JettNeonUltimateRouteSignal;

// bAiming/bFiring 两个别名(转指 SGBaseCharacter::CurCameraStatus/CachedWeaponState)
// 与 WeaponCarrierProbe=0x498 全仓零引用, 已删。真正的读取走 reader_detail.h 的
// kRecoilAimingStateOffset, 直接指向 SGBaseCharacter, 从不经过别名。
//
// 开镜(ADS)判定。CurCameraStatus 不是标量枚举, 是 **2 字节结构体**:
//   1.24 SDK  ScriptStruct SGBase.SGPlayerCameraState  Size: 0x2
//     ESGCameraViewMode   CameraMode;  // 0x0  EFPPCamera=0 / ETPPCamera=1
//     ESGCameraScopeState ScopeState;  // 0x1  EScopeOut=0  / EScopeIn=1
//   紧跟其后是 Pad_0x123A[0x6]。
// 所以 16 位取值只有四种: 0x0000 一人称未开镜 / 0x0100 一人称开镜 /
// 0x0001 三人称未开镜 / 0x0101 三人称开镜 —— 开镜与否**只看高字节**。
// ZEN `CMP W0,#0x100` 只覆盖 0x0100 那一种, 且它把 4 字节全比进去(把 Pad 也算上);
// Titan 照抄成 `== 0x0100` 后, 三人称开镜与 Pad 非零两种情况都会判成"没开镜",
// 而 ads_active 一旦为假, ComputeRecoilAngleSetpoint 会丢掉 total_yaw 项 →
// 表现为"压枪没效果"。改成只测 ScopeState 字节, 对 Pad 免疫。
constexpr int32_t AimingStateScoped = 0x0100;
constexpr int32_t CameraScopeStateShift = 8;
constexpr int32_t CameraScopeStateIn = 1;  // ESGCameraScopeState::EScopeIn
inline bool IsScopedCameraState(int camera_status) {
    return ((camera_status >> CameraScopeStateShift) & 0xFF) == CameraScopeStateIn;
}
// EWeaponState 是枚举而非位集合。ZEN AimBot @0x4F96D8..0x4F96E4 使用
// `(state & ~2) == 4`，只把 Fire(4) 与 Bolt(6) 当作开火；若只测 bit 2，
// Reload(5) 与 Inspect(7) 也会被误判为开火。
inline bool IsWeaponStateFiring(uint32_t state) {
    return (state & ~2u) == 4u;
}
} // namespace AShooterCharacter

namespace AWeapon {
// 读不到武器指针时的第二来源: 动画状态块里的当前武器 id。与 WeaponId 一起喂
// reader_self.cpp ReadWeaponId 的 PickWeaponId 双来源仲裁。
constexpr uintptr_t CharacterStatusWeaponId =
    SGBaseCharacter::CachedWeaponStatus + SGPawnWeaponAnimStatus::CurWeaponID;
// 武器指针入口。reader_self.cpp:404 从这里起做 0x1C 字节批量读, shoot(+0x08)/
// melee(+0x10)/state(+0x18) 按字节切片, 布局由该处 static_assert 直接引用
// SGBaseCharacter::CachedCur* 原名校验 —— 所以这里不再重复定义 ShootWeapon/
// MeleeWeapon 别名(全仓零引用, 已删)。
constexpr uintptr_t WeaponPtrPrimary = SGBaseCharacter::CachedCurWeapon;
constexpr uintptr_t WeaponId = 0x424;  // ASGBaseWeapon::WeaponID, SDK 1.23 直接命中
// 弹匣: 0x7C4/0x7C8/0x7CC 三个连续 int 落在 ASGShootWeapon::pa_07C0[0x14] 补位 run
// 里(非 UPROPERTY, dumper 打不出名字, 同 ComponentToWorld 的情况)。只用后两个;
// 0x7C4(备弹/储备数)全仓零引用故不定义。相邻性由 ReadWeaponAmmo 的 static_assert
// 保证, 数值再过一道 1..999 合理性校验。
constexpr uintptr_t AmmoReserve = 0x7C4;
constexpr uintptr_t ClipBase = 0x7C8;
constexpr uintptr_t ClipUsed = 0x7CC;
// 已删的零引用常量(限定名 / 裸 token / 数值字面量三条全仓 grep 均无命中):
//   CurrentWeapon   = 0x1430  落在 SGBaseCharacter 的补位 run 内, 与现役
//                             CachedCurWeapon 不是同一个槽, 旧版本残留。
//   CurrentWeaponId = 0x3EC   落在 ASGBaseWeapon::pa_03E8[0x38] 内, 而真 WeaponID
//                             就在同一个类的 0x424; 同类两个 weapon id 只能有一个
//                             对, 取 SDK 直接命中的那个。
//   NoRecoilValue   = 0x688   CODV hpp 的无后座写入点(在 ASGShootWeapon::pa_0620
//                             [0xD0] 内)。Titan 只读不写游戏内存, 留着只会诱导
//                             后来者去写。
} // namespace AWeapon

namespace CameraWideAngle {
constexpr uintptr_t Owner = 0x2A8;
constexpr uintptr_t FirstPerson = 0x50;
constexpr uintptr_t Scoped = 0x08;
constexpr uintptr_t Value = 0x244;
} // namespace CameraWideAngle

// 爆能器(Spike)携带判定。链路全程走 PlayerState 下的未反射子对象, SDK dump 里
// 只是 pad, 逐字段核对不了, 只能取作者偏移表。该表 1.22/1.23/1.24 三版前缀恒定
// (PS+0x220 -> +0x10 -> +0x258), 只有末端字段每版都挪:
//   1.22 = 0x400, 1.23 = 0x500, 1.24 = 0x380; 读到的 int == 100001 即携带。
// 原先这里是一条无版本出处的六跳链 (0x230/0x30/0x270/0x230, Value 0xB0), 拿不到
// 1.24 佐证且末端同属这类每版必挪的槽, 1.24 起改用上面这条带版本戳的链。
namespace SpikeCarrier {
constexpr uintptr_t Chain0 = ACharacter::PlayerState;  // 0x2E8
constexpr uintptr_t Chain1 = 0x220;
constexpr uintptr_t Chain2 = 0x10;
constexpr uintptr_t Chain3 = 0x258;
// The terminal field moved across the 1.22/1.23/1.24 builds. Readers should
// try these documented candidates and accept only the known spike weapon id.
constexpr uintptr_t Value = 0x380;   // current 1.24
constexpr uintptr_t ValueLegacy123 = 0x500;
constexpr uintptr_t ValueLegacy122 = 0x400;
constexpr int SpikeWeaponId = 100001;
} // namespace SpikeCarrier

namespace UHealthComponent {
constexpr uintptr_t Chain0 = 0x6E8;
constexpr uintptr_t Chain1 = 0x158;
constexpr uintptr_t Chain2 = 0x0;
constexpr uintptr_t HpValue = 0xE8;
constexpr uintptr_t HpMax = 0xEC;
constexpr uintptr_t ShieldAttribute = 0x1A0;
constexpr uintptr_t ShieldBaseValue = ShieldAttribute + 0x10;     // 0x1B0, GAS BaseValue.
constexpr uintptr_t ShieldCurrentValue = ShieldAttribute + 0x14;  // 0x1B4, GAS CurrentValue.
constexpr uintptr_t ArmorPrimary = ShieldCurrentValue;            // 0x1B4, 对齐 ZEN。
} // namespace UHealthComponent

namespace FNamePoolLayout {
constexpr uintptr_t Pool = 0x40;
constexpr uintptr_t BlockStride = 8;
constexpr uint32_t EntryOffsetMask = 0x1FFFE;
constexpr uint32_t MaxIndexShift = 29;
constexpr uintptr_t XorKey = 0x10040;
constexpr uintptr_t HeaderSize = 2;
constexpr size_t MaxNameLength = 256;
} // namespace FNamePoolLayout

} // namespace UE4::Offsets
