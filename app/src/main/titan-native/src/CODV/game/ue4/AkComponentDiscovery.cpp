#include "AkComponentDiscovery.h"

#include "../game_state.h"

#include <cmath>

namespace {

template <typename MapT>
void ReleaseCache(MapT& map, size_t reserve_count)
{
    MapT empty;
    map.swap(empty);
    if (reserve_count > 0) {
        map.reserve(reserve_count);
    }
}

} // namespace

FAkComponentDiscovery::FAkComponentDiscovery()
{
    CoordCache.reserve(64);
    Jitter.reserve(64);
}

void FAkComponentDiscovery::Clear()
{
    ReleaseCache(CoordCache, 64);
    ReleaseCache(Jitter, 64);
}

void FAkComponentDiscovery::RemoveActor(uintptr_t actor)
{
    CoordCache.erase(actor);
    Jitter.erase(actor);
}

bool FAkComponentDiscovery::IsNonZeroVec(const Vector3& v)
{
    return std::fabs(v.x) >= 0.001f || std::fabs(v.y) >= 0.001f || std::fabs(v.z) >= 0.001f;
}

bool FAkComponentDiscovery::IsFiniteAudioVec(const Vector3& v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

float FAkComponentDiscovery::Distance2D(const Vector3& a, const Vector3& b)
{
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

uint32_t FAkComponentDiscovery::ReadSourceId(BaseRW* drv, uintptr_t actor)
{
    if (!drv || !IsValidPtr(actor) ||
        UE4::Offsets::AkAudioDevice::SourceIdOffset == 0) {
        return 0;
    }
    return drv->read<uint32_t>(actor + UE4::Offsets::AkAudioDevice::SourceIdOffset);
}

bool FAkComponentDiscovery::TryGetCachedPosition(uintptr_t actor,
                                                 uint64_t now_ms,
                                                 Vector3& out_pos,
                                                 bool* out_from_cache)
{
    auto cache_it = CoordCache.find(actor);
    if (cache_it == CoordCache.end()) {
        return false;
    }

    const uint64_t ts = cache_it->second.TimestampMs;
    if (now_ms >= ts && now_ms - ts <= CoordCacheTtlMs) {
        out_pos = cache_it->second.Pos;
        if (out_from_cache) {
            *out_from_cache = true;
        }
        return true;
    }

    CoordCache.erase(cache_it);
    return false;
}

FAkComponentDiscovery::RawAudioStatus
FAkComponentDiscovery::ReadRawAudioPositionForActor(BaseRW* drv,
                                                    uintptr_t actor,
                                                    uint32_t source_id,
                                                    Vector3& out_raw_pos)
{
    out_raw_pos = {};
    if (!drv || !IsValidPtr(actor) || source_id == 0) {
        return RawAudioStatus::NoSource;
    }

    const uintptr_t lib_ue4 = GameState::GetLibUE4();
    if (!IsValidPtr(lib_ue4) ||
        UE4::Offsets::AkAudioDevice::GlobalPtrOffset == 0) {
        return RawAudioStatus::NoSource;
    }

    uintptr_t p1 = drv->read<uintptr_t>(lib_ue4 + UE4::Offsets::AkAudioDevice::GlobalPtrOffset);
    if (!IsValidPtr(p1)) {
        return RawAudioStatus::NoSource;
    }
    uintptr_t p2 = drv->read<uintptr_t>(p1 + UE4::Offsets::AkAudioDevice::Chain0);
    if (!IsValidPtr(p2)) {
        return RawAudioStatus::NoSource;
    }
    uintptr_t p3 = drv->read<uintptr_t>(p2 + UE4::Offsets::AkAudioDevice::Chain1);
    if (!IsValidPtr(p3)) {
        return RawAudioStatus::NoSource;
    }
    uintptr_t container = drv->read<uintptr_t>(p3 + UE4::Offsets::AkAudioDevice::Chain2);
    if (!IsValidPtr(container)) {
        return RawAudioStatus::NoSource;
    }

    const uintptr_t array = drv->read<uintptr_t>(container + UE4::Offsets::AkAudioDevice::SourceArray);
    const uint32_t count = drv->read<uint32_t>(container + UE4::Offsets::AkAudioDevice::SourceCount);
    if (!IsValidPtr(array) || count == 0 || count > static_cast<uint32_t>(UE4::Offsets::AkAudioDevice::MaxSourceCount)) {
        return RawAudioStatus::NoSource;
    }

    for (uint32_t i = 0; i < count; ++i) {
        const uintptr_t source = drv->read<uintptr_t>(
            array + static_cast<uintptr_t>(i) * UE4::Offsets::AkAudioDevice::SourceEntryPtrStride);
        if (!IsValidPtr(source)) {
            continue;
        }

        const uint32_t owner_id = drv->read<uint32_t>(source + UE4::Offsets::AkAudioDevice::SourceOwnerId);
        if (owner_id != source_id) {
            continue;
        }

        float raw[3] = {};
        if (!drv->readv(source + UE4::Offsets::AkAudioDevice::SourcePosition, raw, sizeof(raw))) {
            return RawAudioStatus::MatchedInvalid;
        }

        const Vector3 pos{ raw[0], raw[1], raw[2] };
        if (!IsFiniteAudioVec(pos) || !IsNonZeroVec(pos)) {
            return RawAudioStatus::MatchedInvalid;
        }

        out_raw_pos = pos;
        return RawAudioStatus::Ok;
    }

    return RawAudioStatus::NoSource;
}

FAkComponentDiscovery::JitterResult FAkComponentDiscovery::FilterJitter(
    uintptr_t actor,
    const Vector3& raw_pos)
{
    JitterResult result{};
    auto& state = Jitter[actor];

    if (!state.Initialized) {
        state.Trusted = raw_pos;
        state.Candidate = raw_pos;
        state.StableCount = 0;
        state.Initialized = true;
        result.Pos = state.Trusted;
        result.Action = JitterAction::Init;
        result.AcceptedFresh = true;
        return result;
    }

    const float trusted_dist = Distance2D(raw_pos, state.Trusted);
    result.TrustedDistance = trusted_dist;
    if (trusted_dist < JitterAcceptRadius) {
        state.Trusted = raw_pos;
        state.StableCount = 0;
        result.Pos = state.Trusted;
        result.Action = JitterAction::AcceptNear;
        result.AcceptedFresh = true;
        return result;
    }

    const float candidate_dist = Distance2D(raw_pos, state.Candidate);
    result.CandidateDistance = candidate_dist;
    if (candidate_dist >= JitterAcceptRadius) {
        state.Candidate = raw_pos;
        state.StableCount = 1;
        result.Pos = state.Trusted;
        result.Action = JitterAction::HoldCandidate;
        result.StableCount = state.StableCount;
        result.AcceptedFresh = false;
        return result;
    }

    const uint8_t previous = state.StableCount;
    if (state.StableCount < 254) {
        state.StableCount = static_cast<uint8_t>(state.StableCount + 1);
    }
    if (previous >= 2) {
        state.Trusted = raw_pos;
        result.Pos = state.Trusted;
        result.Action = JitterAction::AcceptCandidate;
        result.StableCount = state.StableCount;
        result.AcceptedFresh = true;
        return result;
    }

    result.Pos = state.Trusted;
    result.Action = JitterAction::HoldCandidate;
    result.StableCount = state.StableCount;
    result.AcceptedFresh = false;
    return result;
}

bool FAkComponentDiscovery::ReadAkPositionForActor(BaseRW* drv, uintptr_t actor, Vector3& out_pos, bool* out_from_cache)
{
    out_pos = {};
    if (out_from_cache) {
        *out_from_cache = false;
    }
    if (!drv || !IsValidPtr(actor)) {
        return false;
    }

    const uint32_t current_source_id = ReadSourceId(drv, actor);
    const uint64_t now_ms = GameState::NowMs();

    Vector3 cached_pos{};
    bool has_cached_pos = false;
    bool cached_from_cache = false;
    has_cached_pos = TryGetCachedPosition(actor, now_ms, cached_pos, &cached_from_cache);

    Vector3 raw_pos{};
    const RawAudioStatus raw_status = ReadRawAudioPositionForActor(drv, actor, current_source_id, raw_pos);
    if (raw_status == RawAudioStatus::Ok) {
        JitterResult jitter = FilterJitter(actor, raw_pos);
        Vector3 trusted = jitter.Pos;
        trusted.z += UE4::Offsets::ACharacter::MeshRootZOffset;
        out_pos = trusted;
        CoordCache[actor] = { trusted, now_ms };
        return true;
    }

    if (has_cached_pos) {
        out_pos = cached_pos;
        if (out_from_cache) {
            *out_from_cache = cached_from_cache;
        }
        return true;
    }

    return false;
}
