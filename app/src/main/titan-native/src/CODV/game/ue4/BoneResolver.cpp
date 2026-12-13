#include "BoneResolver.h"

#include "FNamePool.h"
#include "../game_state.h"

#include <cstring>
#include <string>
#include <unordered_map>

namespace {

constexpr size_t kCacheMax = 256;
// ZEN GetBoneName 的重试窗 (0x4e2110 CMP X8,#0x3E7 / B.HI → 重扫)。
// 只作用于失败/部分命中；完整命中的结果永不过期。
constexpr uint64_t kPartialRetryMs = 1000;

struct BoneToken {
    const char* name;
};

const BoneToken kBoneTokens[15] = {
    { "head" },        // 0  Head
    { "Neck" },        // 1  Neck
    { "Pelvis" },      // 2  Pelvis
    { "l_shoulder" },  // 3  LeftShoulder
    { "r_shoulder" },  // 4  RightShoulder
    { "L_Elbow" },     // 5  LeftElbow
    { "R_Elbow" },     // 6  RightElbow
    { "L_Hand" },      // 7  LeftHand
    { "R_Hand" },      // 8  RightHand
    { "L_Hip" },       // 9  LeftHip
    { "R_Hip" },       // 10 RightHip
    { "L_Knee" },      // 11 LeftKnee
    { "R_Knee" },      // 12 RightKnee
    { "L_Foot" },      // 13 LeftFoot
    { "R_Foot" },      // 14 RightFoot
};

bool IsValidPtr(uintptr_t p)
{
    return UE4::Offsets::Address::IsValid(p);
}

bool MatchesBoneToken(int slot, const std::string& name)
{
    const char* primary = kBoneTokens[slot].name;
    return primary && primary[0] != '\0' && name == primary;
}

void BoneDataToArray(const FBoneData& d, int out[15])
{
    out[0]  = d.HeadIndex;         out[1]  = d.NeckIndex;         out[2]  = d.PelvisIndex;
    out[3]  = d.LeftShoulderIndex; out[4]  = d.RightShoulderIndex;
    out[5]  = d.LeftElbowIndex;    out[6]  = d.RightElbowIndex;
    out[7]  = d.LeftHandIndex;     out[8]  = d.RightHandIndex;
    out[9]  = d.LeftHipIndex;      out[10] = d.RightHipIndex;
    out[11] = d.LeftKneeIndex;     out[12] = d.RightKneeIndex;
    out[13] = d.LeftFootIndex;     out[14] = d.RightFootIndex;
}

FBoneData SelectZenBoneData(const int scanned[15], int fail_count)
{
    int matched = 0;
    bool all_present = true;
    for (int i = 0; i < 15; ++i) {
        if (scanned[i] >= 0) ++matched;
        else all_present = false;
    }

    if (matched == 0) return {};

    if (all_present && fail_count == 0) {
        return UE4::Skeleton::MakeBoneData(scanned);
    }

    int male_tbl[15];
    int female_tbl[15];
    BoneDataToArray(UE4::Skeleton::MakeMaleReaderFallback(), male_tbl);
    BoneDataToArray(UE4::Skeleton::MakeFemaleReaderFallback(), female_tbl);
    int male_score = 0;
    int female_score = 0;
    for (int i = 0; i < 15; ++i) {
        if (scanned[i] == male_tbl[i]) ++male_score;
        if (scanned[i] == female_tbl[i]) ++female_score;
    }

    if (male_score > 0 && male_score >= female_score) {
        return UE4::Skeleton::MakeMaleReaderFallback();
    }
    if (female_score > 0) {
        return UE4::Skeleton::MakeFemaleReaderFallback();
    }

    int table_c[15];
    for (int i = 0; i < 15; ++i) {
        table_c[i] = (scanned[i] >= 0) ? scanned[i] : i;
    }
    return UE4::Skeleton::MakeBoneData(table_c);
}

// ZEN 是两张同 key 的表: boneMap(int -> int[15], 值里没有时间戳) 与
// s_partialRetryMs(int -> steady_clock 时刻)。boneMap 命中后去查重试表:
// 表里没这个 key(0x4e2060 CBZ → loc_4E2118) = 完整命中的永久缓存, 直接用;
// 有 key 才比 999ms(0x4e20e8/0x4e2110) 决定要不要重扫。完整命中时 ZEN 会
// __erase_unique 掉重试表里的条目(0x4e1a44) —— 这里用 retry_at_ms==0 表达。
struct CacheEntry {
    FBoneData data{};
    // 0 = 完整命中, 永久有效不重扫; 非 0 = 失败/部分命中的重试时刻。
    uint64_t retry_at_ms = 0;
};

std::unordered_map<uint32_t, CacheEntry>& GetCacheMap()
{
    static std::unordered_map<uint32_t, CacheEntry> s_cache;
    return s_cache;
}

template <typename MapT>
void TrimCache(MapT& m)
{
    if (m.size() > kCacheMax) {
        MapT empty;
        m.swap(empty);
    }
}

uint32_t ReadSkelMeshFNameId(BaseRW* drv, uintptr_t skel_mesh)
{
    if (!IsValidPtr(skel_mesh)) return 0;
    int id = drv->read<int>(skel_mesh + UE4::Offsets::UObject::NamePrivate);
    return id > 0 ? static_cast<uint32_t>(id) : 0u;
}

uintptr_t ResolveSkelMesh(BaseRW* drv, uintptr_t mesh_component)
{
    for (uintptr_t off : UE4::Offsets::USkeletalMesh::SkelMeshOffsets) {
        uintptr_t candidate = drv->read<uintptr_t>(mesh_component + off);
        if (IsValidPtr(candidate)) return candidate;
    }
    return 0;
}

bool ScanRefSkeleton(BaseRW* drv, uintptr_t skel_mesh, int (&scanned)[15],
                     int& matched_count, int& fail_count,
                     int& decoded_name_count)
{
    for (int i = 0; i < 15; ++i) scanned[i] = -1;
    matched_count = 0;
    fail_count = 0;
    decoded_name_count = 0;

    uintptr_t ref_array = drv->read<uintptr_t>(skel_mesh + UE4::Offsets::USkeletalMesh::RefSkeletonBoneInfo);
    int       ref_count = drv->read<int>(skel_mesh + UE4::Offsets::USkeletalMesh::RefSkeletonBoneInfo + sizeof(uintptr_t));
    if (!IsValidPtr(ref_array) || ref_count <= 0) {
        return false;
    }

    if (ref_count > UE4::Offsets::USkeletalMesh::MaxScanBoneCount) {
        ref_count = UE4::Offsets::USkeletalMesh::MaxScanBoneCount;
    }

    for (int i = 0; i < ref_count; ++i) {
        uintptr_t entry = ref_array + static_cast<uintptr_t>(i) * UE4::Offsets::USkeletalMesh::RefBoneInfoStride;

        int name_id = drv->read<int>(entry);
        if (name_id <= 0) {
            ++fail_count;   // ZEN var_123C++: 该骨 FName 无法解析
            continue;
        }

        std::string name = FNamePool::get_name(drv, static_cast<uint32_t>(name_id));
        if (name.empty()) {
            ++fail_count;   // ZEN var_123C++: FName→string 返回空
            continue;
        }
        ++decoded_name_count;

        for (int slot = 0; slot < 15; ++slot) {
            if (MatchesBoneToken(slot, name)) {
                if (scanned[slot] < 0) ++matched_count;
                scanned[slot] = i;   // ZEN 逐槽 STR: 同名后命中覆盖 (与反汇编一致)
                break;
            }
        }
    }

    return true;
}

} // namespace

namespace BoneResolver {

FBoneData ResolveBones(BaseRW* drv, uintptr_t mesh_component)
{
    if (!drv || !IsValidPtr(mesh_component)) return {};

    uintptr_t skel = ResolveSkelMesh(drv, mesh_component);
    if (!IsValidPtr(skel)) {
        return {};   // 无 SkelMesh 资产 → 无骨 (ZEN 不按 hero id 兜底)
    }

    uint32_t fname_id = ReadSkelMeshFNameId(drv, skel);
    auto& cache = GetCacheMap();
    const uint64_t now = GameState::NowMs();

    if (fname_id != 0) {
        const auto it = cache.find(fname_id);
        if (it != cache.end()) {
            // retry_at_ms == 0: 完整命中过一次, 这套骨架的名表永不再扫。
            if (it->second.retry_at_ms == 0 || now < it->second.retry_at_ms) {
                return it->second.data;
            }
        }
    }

    int scanned[15];
    int matched_count = 0;
    int fail_count = 0;
    int decoded_name_count = 0;
    const bool ref_ok = ScanRefSkeleton(
        drv, skel, scanned, matched_count, fail_count, decoded_name_count);

    auto cached = fname_id == 0 ? cache.end() : cache.find(fname_id);
    const bool has_previous = cached != cache.end() && cached->second.data.bValid;
    if (!ref_ok || decoded_name_count == 0) {
        if (has_previous) {
            cached->second.retry_at_ms = now + kPartialRetryMs;
            return cached->second.data;
        }
        if (fname_id != 0) {
            CacheEntry& entry = cache[fname_id];
            entry = {};
            entry.retry_at_ms = now + kPartialRetryMs;
        }
        return {};
    }

    // ZEN 0x4e1ad8 起的逐槽 CMN #1 计数 + CMP W8,#2: 命中过少视作这一遍没读稳,
    // 沿用上次结果并压一个重试窗, 不拿部分表污染缓存。
    if (has_previous && matched_count <= 2) {
        cached->second.retry_at_ms = now + kPartialRetryMs;
        return cached->second.data;
    }

    // ZEN 0x4e19f0-0x4e1a3c: 15 槽全非 -1 且 fail_count<=0 才走"擦掉重试戳 +
    // 写 boneMap"的完整命中路径(0x4e1a44 __erase_unique / 0x4e1a70 emplace)。
    const bool full_match = matched_count == 15 && fail_count == 0;
    FBoneData result = full_match
        ? UE4::Skeleton::MakeBoneData(scanned)
        : SelectZenBoneData(scanned, fail_count);

    if (fname_id != 0) {
        TrimCache(cache);
        CacheEntry ce;
        ce.data = result.bValid ? result : FBoneData{};
        // 完整命中 → 0 = 永久; 兜底表/无效 → 压 999ms 重试窗等骨架读稳。
        ce.retry_at_ms = (full_match && result.bValid) ? 0 : now + kPartialRetryMs;
        cache[fname_id] = ce;
    }

    return result.bValid ? result : FBoneData{};
}

void ClearCaches()
{
    auto& cache = GetCacheMap();
    std::unordered_map<uint32_t, CacheEntry> empty;
    cache.swap(empty);
}

} // namespace BoneResolver
