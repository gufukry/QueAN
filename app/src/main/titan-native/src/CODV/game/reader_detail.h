#pragma once

#include "reader.h"
#include "aim/recoil_table.h"
#include "game_state.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <unordered_map>

namespace codv::reader_detail {

inline constexpr uint64_t TeamCacheTtlMs = 1000;
inline constexpr size_t TeamCacheMax = 256;
inline constexpr int SpikeWeaponId = 100001;

struct TeamCacheEntry {
    int TeamId = 0;
    uint64_t TimestampMs = 0;
};

inline std::unordered_map<uintptr_t, TeamCacheEntry> s_team_id_cache;

template <typename MapT>
inline void EvictCacheIfFull(MapT& map, size_t max_size) {
    if (max_size != 0 && map.size() >= max_size) {
        MapT empty;
        map.swap(empty);
    }
}

inline int GetCachedTeamId(BaseRW* drv, uintptr_t player_state)
{
    if (!drv || !UE4::Offsets::Address::IsValid(player_state)) {
        return 0;
    }

    // ZEN sub_4104FB64C reads CampID only; no TeamId fallback.
    int team = drv->read<int>(player_state + UE4::Offsets::APlayerState::CampID);
    if (team > 0) {
        const uint64_t now_ms = GameState::NowMs();
        EvictCacheIfFull(s_team_id_cache, TeamCacheMax);
        s_team_id_cache[player_state] = { team, now_ms };
        return team;
    }

    auto it = s_team_id_cache.find(player_state);
    if (it == s_team_id_cache.end()) {
        return 0;
    }

    const uint64_t now_ms = GameState::NowMs();
    if (now_ms >= it->second.TimestampMs && now_ms - it->second.TimestampMs <= TeamCacheTtlMs) {
        return it->second.TeamId;
    }
    return 0;
}

inline float SanitizeCurrentHp(float value)
{
    if (!::isfinite(value) || value <= 0.f) {
        return 0.f;
    }
    return value;
}

inline bool IsSaneHp(float value)
{
    return ::isfinite(value) && value > 0.f && value <= 500.f;
}

inline bool IsSaneHpMaxRelativeToCur(float hp_max, float hp_cur)
{
    if (!IsSaneHp(hp_max)) {
        return false;
    }
    if (hp_max >= 100.f && hp_max >= hp_cur + 0.5f) {
        return true;
    }
    if (hp_cur > 100.f && std::fabs(hp_max - hp_cur) < 0.5f && hp_max <= 200.f) {
        return true;
    }
    return false;
}

inline float DefaultMaxHpForCurrent(float current_hp, float previous_max_hp)
{
    if (::isfinite(previous_max_hp) && previous_max_hp >= current_hp && previous_max_hp > 0.f &&
        previous_max_hp <= 500.f) {
        return previous_max_hp;
    }
    if (current_hp > 100.f && current_hp <= 500.f) {
        return current_hp;
    }
    return 100.f;
}

inline bool IsSaneArmor(float value)
{
    return ::isfinite(value) && value >= 0.f && value <= 500.f;
}

inline float DefaultArmorMaxForCurrent(float armor)
{
    if (!IsSaneArmor(armor) || armor <= 0.1f) {
        return 0.f;
    }
    if (armor <= 25.f) {
        return 25.f;
    }
    if (armor <= 50.f) {
        return 50.f;
    }
    return armor;
}

inline bool IsKnownWeaponId(int id) {
    if (id == SpikeWeaponId) {
        return true;
    }
    switch (id) {
        case 10101: case 10102: case 10103: case 10104: case 10105: case 10107: case 10109:
        case 10201: case 10202:
        case 10301: case 10302:
        case 10401: case 10402: case 10403: case 10404:
        case 10501: case 10502: case 10504:
        case 10601: case 10602:
        case 10901: case 10902:
            return true;
        default:
            return false;
    }
}

inline bool IsSpikeWeaponId(int id) {
    return id == SpikeWeaponId;
}

inline int ReadSpikeCarrierValue(BaseRW* drv, uintptr_t actor) {
    if (!drv || !UE4::Offsets::Address::IsValid(actor)) {
        return 0;
    }

    struct ChainLayout {
        uintptr_t chain0;
        uintptr_t chain1;
        uintptr_t chain2;
        uintptr_t chain3;
        uintptr_t chain4;
        uintptr_t value;
    };
    // The current private PlayerState chain and the legacy chain both occur in
    // shipped game builds. Accept a result only when the terminal value is the
    // known spike id, so probing cannot turn an unrelated field into a marker.
    constexpr ChainLayout kLayouts[] = {
        {UE4::Offsets::SpikeCarrier::Chain0,
         UE4::Offsets::SpikeCarrier::Chain1,
         UE4::Offsets::SpikeCarrier::Chain2,
         UE4::Offsets::SpikeCarrier::Chain3,
         0,
         UE4::Offsets::SpikeCarrier::Value},
        {UE4::Offsets::SpikeCarrier::Chain0,
         UE4::Offsets::SpikeCarrier::Chain1,
         UE4::Offsets::SpikeCarrier::Chain2,
         UE4::Offsets::SpikeCarrier::Chain3,
         0,
         UE4::Offsets::SpikeCarrier::ValueLegacy123},
        {UE4::Offsets::SpikeCarrier::Chain0,
         UE4::Offsets::SpikeCarrier::Chain1,
         UE4::Offsets::SpikeCarrier::Chain2,
         UE4::Offsets::SpikeCarrier::Chain3,
         0,
         UE4::Offsets::SpikeCarrier::ValueLegacy122},
        // 1.22/early 1.23 fallback retained from the original offset notes.
        {UE4::Offsets::SpikeCarrier::Chain0,
         0x230,
         0x30,
         0x270,
         0x230,
         0xB0},
    };
    for (const ChainLayout& layout : kLayouts) {
        uintptr_t p0 = drv->read<uintptr_t>(actor + layout.chain0);
        if (!UE4::Offsets::Address::IsValid(p0)) continue;
        uintptr_t p1 = drv->read<uintptr_t>(p0 + layout.chain1);
        if (!UE4::Offsets::Address::IsValid(p1)) continue;
        uintptr_t p2 = drv->read<uintptr_t>(p1 + layout.chain2);
        if (!UE4::Offsets::Address::IsValid(p2)) continue;
        uintptr_t p3 = drv->read<uintptr_t>(p2 + layout.chain3);
        if (!UE4::Offsets::Address::IsValid(p3)) continue;
        uintptr_t terminal = p3;
        if (layout.chain4 != 0) {
            terminal = drv->read<uintptr_t>(p3 + layout.chain4);
            if (!UE4::Offsets::Address::IsValid(terminal)) continue;
        }
        const int value = drv->read<int>(terminal + layout.value);
        if (value == UE4::Offsets::SpikeCarrier::SpikeWeaponId) {
            return value;
        }
    }
    return 0;
}

inline bool HasSpikeCarrierFlag(BaseRW* drv, uintptr_t actor) {
    return ReadSpikeCarrierValue(drv, actor) == UE4::Offsets::SpikeCarrier::SpikeWeaponId;
}

// Spike 判定统一入口: GetSpikeStage(...)  != None。
// 若需要区分掉落/已种，直接读 GetSpikeStage 的返回值。
inline bool IsSpikeItem(const FItemData& item) {
    return IsSpike(item);
}

inline constexpr uintptr_t kCharacterAnimStatusBaseOffset = UE4::Offsets::SGBaseCharacter::CachedWeaponStatus;
inline constexpr uintptr_t kRecoilBaseDataOffset = UE4::Offsets::SGBaseCharacter::RecoilBaseData;
inline constexpr uintptr_t kRecoilWeaponIdOffset = UE4::Offsets::AWeapon::WeaponId;
inline constexpr uintptr_t kRecoilAimingStateOffset = UE4::Offsets::SGBaseCharacter::CurCameraStatus;

struct RecoilProbe {
    bool valid = false;
    float base0 = 0.f;
    float base1 = 0.f;
    int weapon_id = 0;
    int aiming_state = 0;
    float table_pitch = 0.f;
    float table_yaw = 0.f;
};

inline bool BuildRecoilProbe(int weapon_id,
                             int weapon_hint,
                             int aiming_state,
                             float base0,
                             float base1,
                             RecoilProbe& p) {
    p = {};
    p.weapon_id = weapon_id;
    if (!IsKnownWeaponId(p.weapon_id)) {
        p.weapon_id = weapon_hint;
    }

    const auto recoil_info = codv::aim::recoil::LookupWeaponRecoil(p.weapon_id);
    p.base0 = base0;
    p.base1 = base1;
    p.aiming_state = aiming_state;
    p.table_pitch = recoil_info.table_pitch;
    p.table_yaw = recoil_info.table_yaw;

    const float final_recoil_y =
        (p.table_yaw != 0.f &&
         UE4::Offsets::AShooterCharacter::IsScopedCameraState(p.aiming_state))
        ? p.table_yaw + p.base0
        : p.base0;
    const float corr_yaw = -(p.table_pitch * p.base1);
    const float corr_pitch = -(p.table_pitch * final_recoil_y);

    p.valid = ::isfinite(corr_yaw) && ::isfinite(corr_pitch) &&
              ::isfinite(p.base0) && ::isfinite(p.base1) &&
              fabsf(corr_yaw) < 45.f && fabsf(corr_pitch) < 45.f &&
              (fabsf(p.base0) > 0.0001f || fabsf(p.base1) > 0.0001f);
    return p.valid;
}


inline int PickWeaponId(const int* ids, int count) {
    for (int i = 0; i < count; ++i)
        if (IsKnownWeaponId(ids[i])) return ids[i];
    for (int i = 0; i < count; ++i)
        if (ids[i] > 0) return ids[i];
    return 0;
}

inline bool IsValidBoneArrayAddress(uintptr_t Address) { return UE4::Offsets::Address::IsValid(Address); }

// 参考样本 fn_0018053f138 @0x180546E94: 读 FTransform 不是一发 0x28,
// 而是按页边界切分 —— len = min(0x1000 - (addr & 0xFFF), 0x28 - progress),
// 循环到读满 0x28 为止; 任一段失败就把剩余字节 memset 0 (fn_00180d32c70) 并返回失败。
// base_rw.h:22 已记: 部分后端拒绝跨页请求, 一次跨页请求失败会连累整段。0x28 的
// FTransform 落在任意偏移上有约 1.5% 概率跨页, 这条路径此前一直走未切分的 readv。
// 分页读原语用 BaseRW::readv_physx —— 名字带 physx, 实现只是 pid 校验 + 按
// BaseRW::kPageSize 切分后逐段 readv, 与调用方无关; kPageSize 是全项目唯一的
// 分页常量, 不在这里造第二个。失败段留零 (out 已整体清零), 与样本的 memset 同效。
inline bool ReadTransformPaged(BaseRW* drv, uintptr_t address, FBoneTransformRaw& out)
{
    out = FBoneTransformRaw{};
    if (drv == nullptr || address == 0) {
        return false;
    }
    return drv->readv_physx(drv->GetPid(), address, &out, sizeof(FBoneTransformRaw));
}

// 参考样本 fn_001805ee794 的第一段: 逐字段有限性判据 (bits & 0x7FFFFFFF) <= 0x7F7FFFFF,
// 对 10 个 float 全查一遍。等价于 isfinite。
inline bool IsTransformAllFinite(const FBoneTransformRaw& t)
{
    return ::isfinite(t.rotation.x) && ::isfinite(t.rotation.y) &&
           ::isfinite(t.rotation.z) && ::isfinite(t.rotation.w) &&
           ::isfinite(t.translation.x) && ::isfinite(t.translation.y) &&
           ::isfinite(t.translation.z) &&
           ::isfinite(t.scale.x) && ::isfinite(t.scale.y) && ::isfinite(t.scale.z);
}

// 参考样本 fn_001805ee794 完整判据: 两份 FTransform 都全字段有限, 且平移量
// 平方距离 <= 25.0 (FCMP 25.0 → 5 单位)。调用点在 fn_001805edcc8 与
// fn_0018053f138 @0x180546ee4 —— 同一地址读两遍, 两遍对得上才采纳。
// 这是对方唯一的 FTransform 撕裂闸: 撕裂读出来的四元数各分量仍在 [-1,1] 内、
// scale 仍在正常量级, 任何"模长带/缩放带"闸都拦不住, 只有双读比对能发现。
inline bool AreTransformsConsistent(const FBoneTransformRaw& a, const FBoneTransformRaw& b)
{
    if (!IsTransformAllFinite(a) || !IsTransformAllFinite(b)) {
        return false;
    }
    const float dx = a.translation.x - b.translation.x;
    const float dy = a.translation.y - b.translation.y;
    const float dz = a.translation.z - b.translation.z;
    constexpr float kMaxTranslationDeltaSq = 25.0f;
    return (dy * dy + dx * dx + dz * dz) <= kMaxTranslationDeltaSq;
}

inline bool IsBoneLocalTranslationCacheable(const Vector3& value)
{
    return ::isfinite(value.x) && ::isfinite(value.y) && ::isfinite(value.z) &&
           fabsf(value.x) <= 55.0f &&
           fabsf(value.y) <= 40.0f &&
           value.z >= 0.0f &&
           value.z <= 190.0f;
}

inline bool IsCacheableBoneRaw(const FBoneTransformRaw& raw)
{
    return IsBoneLocalTranslationCacheable(raw.translation);
}

inline bool TryLoadPrimaryBoneRaw(const FPlayerBoneTranslationCache& cache,
                                  int slot_index,
                                  FBoneTransformRaw& out_raw)
{
    if (slot_index < 0 || slot_index >= BoneSlotCount) {
        return false;
    }
    if (cache.PrimaryValid == 0) {
        return false;
    }
    out_raw = cache.PrimaryRaw[slot_index];
    return true;
}

inline bool TryLoadBackupBoneRaw(const FPlayerBoneTranslationCache& cache,
                                 int slot_index,
                                 FBoneTransformRaw& out_raw)
{
    if (slot_index < 0 || slot_index >= BoneSlotCount) {
        return false;
    }
    if (cache.BackupValid == 0) {
        return false;
    }
    out_raw = cache.BackupRaw[slot_index];
    return true;
}

inline bool UpdateBoneRawCache(FPlayerBoneTranslationCache& cache,
                               int slot_index,
                               const FBoneTransformRaw& raw,
                               bool write_backup)
{
    if (slot_index < 0 || slot_index >= BoneSlotCount || !IsCacheableBoneRaw(raw)) {
        return false;
    }
    cache.PrimaryRaw[slot_index] = raw;
    if (write_backup) {
        cache.BackupRaw[slot_index] = raw;
    }
    return true;
}

inline bool TryLoadSmoothWorld(const FPlayerBoneTranslationCache& cache,
                               int slot_index,
                               Vector3& out_world)
{
    if (slot_index < 0 || slot_index >= BoneSlotCount) {
        return false;
    }
    const uint16_t bit = static_cast<uint16_t>(1u << slot_index);
    if ((cache.SmoothMask & bit) == 0 || !cache.SmoothWorld[slot_index].IsFinite()) {
        return false;
    }
    out_world = cache.SmoothWorld[slot_index];
    return true;
}

inline void ClearBoneWorldCache(FPlayerBoneTranslationCache& cache)
{
    cache.SmoothMask = 0;
    cache.PrimaryValid = 0;
    cache.BackupValid = 0;
    std::memset(cache.PrimaryRaw, 0, sizeof(cache.PrimaryRaw));
    std::memset(cache.BackupRaw, 0, sizeof(cache.BackupRaw));
    std::memset(cache.SmoothWorld, 0, sizeof(cache.SmoothWorld));
}

inline bool PrepareBoneCacheContext(FPlayerBoneTranslationCache& cache,
                                    uintptr_t mesh)
{
    if (cache.ContextValid == 0) {
        cache.ContextMesh = mesh;
        cache.ContextValid = 1;
        return false;
    }

    const bool reset_all = (cache.ContextMesh != mesh);
    if (reset_all) {
        ClearBoneWorldCache(cache);
    }
    cache.ContextMesh = mesh;
    cache.ContextValid = 1;
    return reset_all;
}

inline Vector3 TransformBoneLocalToWorld(const FBoneTransformRaw& component,
                                         const Vector3& translation_base,
                                         const Vector3& local)
{
    const Vector4& q = component.rotation;
    const Vector3& s = component.scale;

    const float x2 = q.x * 2.f;
    const float y2 = q.y * 2.f;
    const float z2 = q.z * 2.f;
    const float xx2 = q.x * x2;
    const float yy2 = q.y * y2;
    const float zz2 = q.z * z2;
    const float xy2 = q.x * y2;
    const float xz2 = q.x * z2;
    const float yz2 = q.y * z2;
    const float wx2 = q.w * x2;
    const float wy2 = q.w * y2;
    const float wz2 = q.w * z2;

    const float m00 = (1.f - (yy2 + zz2)) * s.x;
    const float m01 = (xy2 + wz2) * s.x;
    const float m02 = (xz2 - wy2) * s.x;
    const float m10 = (xy2 - wz2) * s.y;
    const float m11 = (1.f - (xx2 + zz2)) * s.y;
    const float m12 = (yz2 + wx2) * s.y;
    const float m20 = (xz2 + wy2) * s.z;
    const float m21 = (yz2 - wx2) * s.z;
    const float m22 = (1.f - (xx2 + yy2)) * s.z;

    return Vector3{
        translation_base.x + local.x * m00 + local.y * m10 + local.z * m20,
        translation_base.y + local.x * m01 + local.y * m11 + local.z * m21,
        translation_base.z + local.x * m02 + local.y * m12 + local.z * m22,
    };
}

// ZEN sub_498E68 bone world path @ 0x49EE1C..0x49EF2C:
//   valid world + PrimaryValid + dist < 1000 -> 0.4*cur + 0.6*prev
//   valid world otherwise -> store cur
//   invalid world + PrimaryValid -> reuse prev smooth
//   invalid world + !PrimaryValid -> fall back to actor position (caller)
inline bool ApplyBoneSmooth(FPlayerBoneTranslationCache& cache,
                            int slot_index,
                            const Vector3& world,
                            bool world_valid,
                            Vector3& out_world)
{
    if (slot_index < 0 || slot_index >= BoneSlotCount) {
        return false;
    }

    Vector3 previous_world{};
    const bool has_previous =
        cache.PrimaryValid != 0 && TryLoadSmoothWorld(cache, slot_index, previous_world);

    if (!world_valid || !world.IsFinite()) {
        if (has_previous) {
            out_world = previous_world;
            return true;
        }
        return false;
    }

    Vector3 final_world = world;
    if (has_previous) {
        const Vector3 delta = world - previous_world;
        // ZEN compares FSQRT(dx^2+dy^2+dz^2) against 1000 (0x447A0000).
        const float dist = sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
        constexpr float kSmoothDistance = 1000.0f;
        if (::isfinite(dist) && dist < kSmoothDistance) {
            final_world = world * 0.4f + previous_world * 0.6f;
        }
    }

    cache.SmoothWorld[slot_index] = final_world;
    cache.SmoothMask |= static_cast<uint16_t>(1u << slot_index);
    out_world = final_world;
    return true;
}

inline bool IsMainCoordValid(const Vector3& v) {
    // ZEN sub_48CA70 post-path gate (LABEL after pool/mesh write):
    // any |axis|<0.001 or |z+90000|<1 is invalid for pool/mesh results.
    // AK uses a looser gate in ResolveCharacterPosition.
    constexpr float kEps = 1.0e-3f;
    return v.IsFinite() &&
           fabsf(v.x) >= kEps &&
           fabsf(v.y) >= kEps &&
           fabsf(v.z) >= kEps &&
           fabsf(v.z + 90000.0f) >= 1.0f;
}

} // namespace codv::reader_detail
