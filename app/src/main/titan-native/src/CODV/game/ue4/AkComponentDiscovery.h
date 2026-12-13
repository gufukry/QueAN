#pragma once

#include "../../memory/base_rw.h"
#include "../types.h"
#include "UE4SDK.h"

#include <cstdint>
#include <cstddef>
#include <unordered_map>

// 注意：这里不扫 AK Component / GUObject。当前路径是已知 actor -> actor+AudioSourceId
// 取 audioActorId，再去 AkAudioDevice 活跃 source entries 里用 entry+0x0C 匹配。
class FAkComponentDiscovery {
public:
    FAkComponentDiscovery();

    void Clear();
    void RemoveActor(uintptr_t actor);

    // 返回的 out_pos 是音频源坐标并已应用 MeshRootZOffset(-100)。
    // 若实时源失败但短期 cache 命中,仍返回 true 并输出缓存坐标。
    bool ReadAkPositionForActor(BaseRW* drv, uintptr_t actor, Vector3& out_pos, bool* out_from_cache = nullptr);

private:
    enum class RawAudioStatus : uint8_t {
        NoSource = 0,
        MatchedInvalid,
        Ok,
    };

    enum class JitterAction : uint8_t {
        Init = 0,
        AcceptNear,
        HoldCandidate,
        AcceptCandidate,
    };

    struct AudioCoordCacheEntry {
        Vector3 Pos{};
        uint64_t TimestampMs = 0;
    };

    struct AudioCoordJitter {
        Vector3 Trusted{};
        Vector3 Candidate{};
        uint8_t StableCount = 0;
        bool Initialized = false;
    };

    struct JitterResult {
        Vector3 Pos{};
        JitterAction Action = JitterAction::Init;
        float TrustedDistance = 0.f;
        float CandidateDistance = 0.f;
        uint8_t StableCount = 0;
        bool AcceptedFresh = false;
    };

    static bool IsValidPtr(uintptr_t p)
    {
        return UE4::Offsets::Address::IsCoordPtr(p);
    }
    static bool IsNonZeroVec(const Vector3& v);
    static bool IsFiniteAudioVec(const Vector3& v);
    static float Distance2D(const Vector3& a, const Vector3& b);
    static uint32_t ReadSourceId(BaseRW* drv, uintptr_t actor);
    static const char* JitterActionName(JitterAction action);

    bool TryGetCachedPosition(uintptr_t actor,
                              uint64_t now_ms,
                              Vector3& out_pos,
                              bool* out_from_cache);
    RawAudioStatus ReadRawAudioPositionForActor(BaseRW* drv,
                                                uintptr_t actor,
                                                uint32_t source_id,
                                                Vector3& out_raw_pos);
    JitterResult FilterJitter(uintptr_t actor, const Vector3& raw_pos);

    std::unordered_map<uintptr_t, AudioCoordCacheEntry> CoordCache;
    std::unordered_map<uintptr_t, AudioCoordJitter> Jitter;

    // sub_48CA70: CMP X8,#0xBB8 (3000ms); FCMP vs 80.0 (0x42A00000)
    static constexpr uint64_t CoordCacheTtlMs =
        UE4::Offsets::AkAudioDevice::CacheTtlMs;
    static constexpr float JitterAcceptRadius =
        UE4::Offsets::AkAudioDevice::JitterRadius;
};
