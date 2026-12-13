#pragma once

#include "../memory/base_rw.h"
#include "../state/cheat_state.h"
#include "../utils/game_math.h"
#include "recovered_coordinates.h"
#include "top_pro_coordinates.h"
#include "ue4/AkComponentDiscovery.h"
#include "ue4/UE4SDK.h"
#include "item_catalog.h"
#include "skill/skill_team.h"
#include "types.h"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// Reader thread and discovery both use this sampling range.
constexpr int kReaderSamplingMinHz = 30;
constexpr int kReaderSamplingMaxHz = 240;

bool ReadWeaponAmmo(BaseRW* drv, uintptr_t actor, int& out_cur, int& out_max);
bool ReadSelfWeaponAmmo(BaseRW* drv, uintptr_t actor,
                        int& out_cur, int& out_max, int& out_reserve);

struct FRenderCharacterData {
    uintptr_t Address = 0;
    std::string PlayerName;
    FBonePositions BonePositions;
    Vector3 Position;
    FRotator Rotation;
    EPositionSource PositionSource = EPositionSource::None;
    bool bRotationValid = false;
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
    int64_t Uid = 0;
    int WeaponId = 0;
    bool bHasSpike = false;
    bool bIsCrouched = false;
    bool bRecentlyRendered = false;

    bool HasValidPosition() const { return PositionSource != EPositionSource::None; }
};

struct FReaderSnapshot {
    std::vector<FRenderCharacterData> Characters;
    std::vector<FItemData> Items;
    FSelfData SelfData;
    FSpikeState SpikeState;
    uint64_t TimestampMs = 0;

    const std::vector<FRenderCharacterData>& GetCharacters() const { return Characters; }
    const std::vector<FItemData>& GetItems() const { return Items; }
    const FSelfData& GetSelfData() const { return SelfData; }
    const FSpikeState& GetSpikeState() const { return SpikeState; }
};

class FDataReader {
public:
    FDataReader();
    ~FDataReader() = default;

    void UpdateFrame(BaseRW* drv, uintptr_t world, const CheatConfig& cfg);
    void CaptureSnapshotInto(const CheatConfig& cfg, FReaderSnapshot& snap) const;

    const std::unordered_map<uintptr_t, FCharacterData>& GetCharacters() const { return KnownActors; }
    const std::unordered_map<uintptr_t, FItemData>& GetItems() const { return KnownItems; }
    const FSelfData& GetSelfData() const { return SelfData; }
    const FSpikeState& GetSpikeState() const { return SpikeState; }

    void ClearCaches();
    void ClearActorAndItemCaches();

    static bool RefreshRenderCamera(BaseRW* drv, FSelfData& self_inout);

private:
    struct SelfWeaponSnapshot;

    enum class ActorClassKind : uint8_t {
        Unknown = 0,
        Character,
        Item,
        Ignore,
    };

    enum class CharacterHealthStatus : uint8_t {
        ReadFailed = 0,
        Dead,
        Alive,
    };

    struct RealtimeReadGates {
        bool ammo = true;
        bool spike_carrier = true;
        bool crouched = true;
        bool weapon_id = true;
        bool recently_rendered = true;
        bool velocity = true;
        bool rotation = true;
        bool aim_target_state = false;
    };

    static bool IsValidPtr(uintptr_t p) { return UE4::Offsets::Address::IsValid(p); }
    static bool IsCharacterActorName(const std::string& name);
    static bool IsTrainingRobotName(const std::string& name);
    static uintptr_t ReadActorClassPtr(BaseRW* drv, uintptr_t actor);
    friend int ReadWeaponIdViaPtr(BaseRW* drv, uintptr_t actor, uintptr_t PtrOffset, uintptr_t IdOffset);
    friend bool ReadWeaponAmmo(BaseRW* drv, uintptr_t actor, int& out_cur, int& out_max);
    static bool IsSaneVector(const Vector3& v);
    static bool IsSaneVelocity(const Vector3& v);
    static bool IsSaneRotator(const FRotator& r);
    static bool ReadVector3(BaseRW* drv, uintptr_t addr, Vector3& out);
    static bool ReadVector3Raw(BaseRW* drv, uintptr_t addr, Vector3& out, float max_abs = 100000.f);
    static bool ReadRotator(BaseRW* drv, uintptr_t addr, FRotator& out);

    Vector3 ReadCharacterPosition(BaseRW* drv, uintptr_t actor);
    bool ReadCharacterVelocity(BaseRW* drv, uintptr_t actor, Vector3& out_velocity);
    bool ReadCharacterRotation(BaseRW* drv, uintptr_t actor, FRotator& out_rotation);
    static bool ReadCameraView(BaseRW* drv, uintptr_t controller,
                               uintptr_t camera_manager, FSelfData& out_self);
    bool ReadWeaponRecoil(BaseRW* drv, uintptr_t pawn, FSelfData& out_self,
                          const SelfWeaponSnapshot& snapshot);
    CharacterHealthStatus ReadCharacterHealthAndArmor(
        BaseRW* drv, uintptr_t actor, FCharacterData& out);
    bool ResolveCharacterPosition(
        BaseRW* drv,
        uintptr_t actor,
        bool is_self,
        Vector3& out_pos,
        EPositionSource& out_source,
        uintptr_t* out_player_state = nullptr,
        uintptr_t* inout_mesh_component = nullptr,
        FBonePositions* out_recovery_bones = nullptr,
        codv::recovered::ActorIdentity recovery_identity = {});

    // 鍗曚竴瑙掕壊璇诲簭鍒椼€俧irst_seen=true 鏃堕澶栬涓€娆¤韩浠藉瓧娈?闃熶紞/鑻遍泟/UID/鍚嶅瓧)
    // 骞惰烦杩囧懆鏈熻妭娴侊紱姝ゅ墠"鍙戠幇甯ц蛋 ReadCharacterData銆佷箣鍚庤蛋
    bool UpdateCharacterRealtime(
        BaseRW* drv,
        uintptr_t actor,
        FCharacterData& cd,
        const RealtimeReadGates& gates,
        bool first_seen = false,
        bool is_training_robot = false,
        bool* out_confirmed_drop = nullptr);
    // net_driver 鐢?UpdateFrame 姣忓抚瑙ｆ瀽涓€娆★紙world+NetDriver锛夛紝self 閾句笌 actor
    void ReadSelfData(BaseRW* drv, uintptr_t net_driver, bool read_radar_status,
                      bool read_weapon_names);
    bool InitializeItemData(
        BaseRW* drv,
        uintptr_t actor,
        FItemData& out,
        const std::string& actor_name_hint,
        const std::string& matched_name,
        const ItemClassMatch& item_match);
    // Rebind/validate a short-lived item against the live UNetDriver actor array.
    // Returns false only when absence is confirmed; transient driver reads are
    // treated as unknown so a valid object is not dropped spuriously.
    bool RefreshActorArrayEntryBinding(BaseRW* drv,
                                       uintptr_t net_driver,
                                       uintptr_t actor,
                                       FItemData& item,
                                       bool* out_confirmed_absent = nullptr);
    bool RefreshItemDynamicData(BaseRW* drv, uintptr_t actor, FItemData& out);
    bool RefreshFlashMotionData(BaseRW* drv, uintptr_t actor, FItemData& out);
    void RefreshFlashEventData(BaseRW* drv, uintptr_t actor, FItemData& out);
    int ReadWeaponId(BaseRW* drv, uintptr_t actor);
    void UpdateLineOfSight(BaseRW* drv, const CheatConfig& cfg);
    void UpdateSpikeState(BaseRW* drv, uintptr_t world, bool enabled);
    void ClearRecoilCache();

    void ReadBones(BaseRW* drv, uintptr_t actor, FCharacterData& out);
    bool BuildBonePositions(
        BaseRW* drv,
        uintptr_t mesh,
        const FBoneData& bd,
        FBonePositions& out,
        FPlayerBoneTranslationCache& cache,
        uintptr_t actor_addr,
        const Vector3& actor_pos);

    std::string ReadClassNameByClassPtr(BaseRW* drv, uintptr_t cls);
    std::string ReadActorName(BaseRW* drv, uintptr_t actor);
    ActorClassKind GetActorClassKind(
        BaseRW* drv,
        uintptr_t actor,
        std::string* out_class_name = nullptr,
        uintptr_t* out_class_ptr = nullptr,
        std::string* out_actor_name = nullptr,
        ItemClassMatch* out_item_match = nullptr);

    std::unordered_map<uintptr_t, FCharacterData> KnownActors;
    std::unordered_map<uintptr_t, FItemData> KnownItems;
    std::unordered_set<uintptr_t> SeenThisCycle;
    std::unordered_map<uintptr_t, uint8_t> ActorMissCount;
    std::unordered_map<uintptr_t, uint8_t> ItemMissCount;

    FSelfData SelfData;
    FSpikeState SpikeState;
    FAkComponentDiscovery AkDiscovery;
    codv::skill::SkillTeamResolver SkillTeams;

    int ScanCursor = 0;
    uint32_t ReadFailStreak = 0;
    uint32_t SelfInvalidStreak = 0;
    uintptr_t LastActorArrayPtr = 0;
    std::size_t LastActorEntryStride = 0;
    uintptr_t LastWorld = 0;
    uintptr_t LastPawn = 0;
    bool bAkFallbackEnabled = true;
    int CoordinateDecryptMode = 1;

    // Character actors that fail their first complete admission read are retried.
    struct FPendingCharacter {
        uintptr_t ClassAddress = 0;
        bool bTrainingRobot = false;
        uint64_t NextRetryMs = 0;
    };
    std::unordered_map<uintptr_t, FPendingCharacter> PendingCharacters;
    static constexpr uint64_t kPendingDeadRetryMs = 250;

    // 姝﹀櫒 ID / 寮硅嵂 / spike 鎼哄甫浣嶇殑鑺傛祦銆傛鍓嶆槸 FrameTick % {10,12,10} 鍙栨ā 鈥斺€?    // reader_hz 鍦?30..240 鍙彉, 鍚屼竴涓父閲忓湪 30 Hz 鏄?333ms銆?40 Hz 鏄?42ms,
    // 瀹為檯闂撮殧婕傜Щ 8 鍊嶃€傛敼鎴愪笌 actor 鍙戠幇鍚屼竴濂楃粷瀵?deadline
    static constexpr uint64_t WeaponIdReadIntervalMs = 83;
    static constexpr uint64_t AmmoReadIntervalMs = 100;
    static constexpr uint64_t SpikeCarrierReadIntervalMs = 83;
    uint64_t NextWeaponIdReadNs = 0;
    uint64_t NextAmmoReadNs = 0;
    uint64_t NextSpikeCarrierReadNs = 0;
    // The three cadence decisions are shared by self and actor reads in the current frame.
    bool WeaponIdDueThisFrame = true;
    bool AmmoDueThisFrame = true;
    bool SpikeCarrierDueThisFrame = true;
    uint64_t LastRecoilMs = 0;
    uintptr_t LastRecoilPawn = 0;
    float LastRecoilBase0 = 0.f;
    float LastRecoilBase1 = 0.f;
    int LastRecoilAimingState = 0;
    int LastRecoilWeaponId = 0;
    float LastRecoilTablePitch = 0.f;
    float LastRecoilTableYaw = 0.f;
    std::vector<uint8_t> EntryReadBuffer;
    std::vector<uint8_t> BoneReadBuffer;
    codv::recovered::CoordinateProvider RecoveredCoordinates;
    codv::top_pro::CoordinateProvider TopProCoordinates;
};
