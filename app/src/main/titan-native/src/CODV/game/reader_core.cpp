#include "reader.h"

#include "reader_detail.h"
#include "ue4/BoneResolver.h"
#include "visibility/dynamic_occluder.h"

#include <cmath>

using namespace codv::reader_detail;

namespace {
template <typename ContainerT>
void ReleaseAndReserve(ContainerT& container, size_t reserve_count) {
    ContainerT empty;
    container.swap(empty);
    if (reserve_count > 0) {
        container.reserve(reserve_count);
    }
}
} // namespace

FDataReader::FDataReader() {
    KnownActors.reserve(20);
    KnownItems.reserve(30);
    SeenThisCycle.reserve(50);
    PendingCharacters.reserve(20);
    EntryReadBuffer.reserve(
        static_cast<size_t>(UE4::Offsets::Limits::MaxActors) * sizeof(uintptr_t) * 2u);
    BoneReadBuffer.reserve(4096);
}

void FDataReader::ClearRecoilCache() {
    LastRecoilMs = 0;
    LastRecoilPawn = 0;
    LastRecoilBase0 = 0.f;
    LastRecoilBase1 = 0.f;
    LastRecoilAimingState = 0;
    LastRecoilWeaponId = 0;
    LastRecoilTablePitch = 0.f;
    LastRecoilTableYaw = 0.f;
}

// actor/道具枚举相关的全部状态。换 world、连续读失败、actor 数组搬家时清这些。
void FDataReader::ClearActorAndItemCaches() {
    RecoveredCoordinates.Reset();
    TopProCoordinates.Reset();
    ReleaseAndReserve(KnownActors, 20);
    ReleaseAndReserve(PendingCharacters, 20);
    ReleaseAndReserve(KnownItems, 30);
    SpikeState = {};
    ReleaseAndReserve(SeenThisCycle, 50);
    ReleaseAndReserve(ActorMissCount, 0);
    ReleaseAndReserve(ItemMissCount, 0);
    AkDiscovery.Clear();
    SkillTeams.Clear();
    ScanCursor = 0;
    ReadFailStreak = 0;
    SelfInvalidStreak = 0;
    LastActorArrayPtr = 0;
    LastActorEntryStride = 0;
    ClearRecoilCache();
    // 动态遮挡层的登记表是 actor 地址表, 跟 KnownItems 同一生命周期。不跟着清,
    // 换 world/换局后旧地址会被新对象复用, 直接造出一堵挡在空气里的墙。
    codv::visibility::DynamicOccluders::Instance().Clear();
}

// 换局/换进程的全清 = actor/道具全清 + 自身、spike、team、骨骼名表。
// 两者曾各自复制一份 15 行清理列表，任一处漏改就会残留跨局状态。
void FDataReader::ClearCaches() {
    ClearActorAndItemCaches();
    ReleaseAndReserve(s_team_id_cache, 0);
    BoneResolver::ClearCaches();
    SelfData = {};
    SpikeState = {};
}

bool FDataReader::IsSaneVector(const Vector3& v) {
    return v.IsFinite() && v.z > -50000.f &&
           (fabsf(v.x) > 0.01f || fabsf(v.y) > 0.01f || fabsf(v.z) > 0.01f) &&
           fabsf(v.x) < 1.0e7f && fabsf(v.y) < 1.0e7f && fabsf(v.z) < 1.0e7f;
}

bool FDataReader::IsSaneVelocity(const Vector3& v) {
    return v.IsFinite() &&
           fabsf(v.x) < 500000.f && fabsf(v.y) < 500000.f && fabsf(v.z) < 500000.f;
}

bool FDataReader::IsSaneRotator(const FRotator& r) {
    return r.IsFinite() &&
           fabsf(r.Pitch) < 100000.f &&
           fabsf(r.Yaw) < 100000.f &&
           fabsf(r.Roll) < 100000.f;
}

bool FDataReader::ReadVector3(BaseRW* drv, uintptr_t addr, Vector3& out) {
    Vector3 v{};
    if (!ReadVector3Raw(drv, addr, v, 1.0e7f)) return false;
    if (!IsSaneVector(v)) return false;
    out = v;
    return true;
}

bool FDataReader::ReadVector3Raw(BaseRW* drv, uintptr_t addr, Vector3& out, float max_abs) {
    float raw[3] = {};
    if (!drv->readv(addr, raw, sizeof(raw))) return false;
    Vector3 v{raw[0], raw[1], raw[2]};
    if (!v.IsFinite()) return false;
    if (fabsf(v.x) > max_abs || fabsf(v.y) > max_abs || fabsf(v.z) > max_abs) return false;
    out = v;
    return true;
}

bool FDataReader::ReadRotator(BaseRW* drv, uintptr_t addr, FRotator& out) {
    float raw[3] = {};
    if (!drv->readv(addr, raw, sizeof(raw))) return false;
    FRotator r{raw[0], raw[1], raw[2]};
    if (!IsSaneRotator(r)) return false;
    r.Pitch = NormalizeAngleDeg(r.Pitch);
    r.Yaw = NormalizeAngleDeg(r.Yaw);
    r.Roll = NormalizeAngleDeg(r.Roll);
    out = r;
    return true;
}
