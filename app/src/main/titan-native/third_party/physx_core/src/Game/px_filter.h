#ifndef PUBGM_PX_FILTER_H
#define PUBGM_PX_FILTER_H

// =============================================================================
// px_filter.h — UE4 4.2x collision-FilterData decode layer for PhysX occlusion
// -----------------------------------------------------------------------------
// PURPOSE
//   Answer "does this PhysX shape block the game's line of sight?" the way the
//   *engine* answers it — by decoding the shape's collision FilterData — instead
//   of guessing from class names, vertex counts, or volume fingerprints.
//
//   This header is intentionally DEPENDENCY-FREE (pure uint32 math + named
//   constants) so it can be included anywhere and unit-reasoned in isolation.
//
// GROUND TRUTH (every constant below is cited, none invented):
//
//  [UE4-1] Word/channel bit layout — the query/shape FilterData words:
//     UE4 4.23 Engine/Public/Physics/PhysicsFiltering.h:50-63,120-137
//        QueryData: Word0=ActorID, Word1=BlockingBits, Word2=TouchingBits,
//                   Word3 = [MaskFilter:6 | ECollisionChannel:5 | Flags:21]
//     Engine/Classes/Engine/EngineTypes.h:653  enum{ NumExtraFilterBits = 6 }
//     PhysicsFiltering.h:34                     enum{ NumCollisionChannelBits = 5 }
//
//  [UE4-2] "shape blocks channel C"  <=>  (shape.QueryFilterData.Word1 & (1<<C)) != 0
//     UE4 4.23 Engine/Private/PhysicsEngine/CollisionQueryFilterCallback.cpp:63-82
//        (CalcQueryHitType: QuerierBit & ShapeFilter.Word1 => Block)
//     Engine/Public/CollisionQueryParams.h:11   #define ECC_TO_BITFIELD(x) (1<<(x))
//        => bit N in Word1/Word2 corresponds exactly to ECollisionChannel value N.
//
//  [UE4-3] A shape is only in the scene-query pruner (raycastable) if it has
//     PxShapeFlag::eSCENE_QUERY_SHAPE (0x2):
//     PhysX_3.4/.../NpShapeManager.cpp:50,223  (isSceneQuery gate on pruner insert)
//     PhysX_3.4/Include/PxShape.h:79-120        (flag bit values, see below)
//
//  [UE4-4] Secondary preFilter gate: the query's simple/complex-collision flag
//     (Word3 low bits) must intersect the shape's, else the hit is dropped:
//     CollisionQueryFilterCallback.cpp:145-153  (EPDF_SimpleCollision 0x1 /
//     EPDF_ComplexCollision 0x2). Trimeshes/heightfields are COMPLEX; box/sphere/
//     capsule are SIMPLE. Match whichever complexity the emulated trace uses.
//
//  [SDK-1] CodeV (Valorant CN, UE4 4.26) FCollisionResponseContainer is stock 1:1:
//     CppSDK/SDK/Engine_structs.hpp:8476-8511
//        WorldStatic@0x00 .. Destructible@0x07, EngineTraceChannel1-6@0x08-0x0D,
//        GameTraceChannel1@0x0E .. GameTraceChannel5@0x12 (=bit 18) .. @0x1F.
//     => bit18 == ECC_GameTraceChannel5 (triple-confirmed).
//
//  [SDK-2] The game itself treats a *set* of channels as blocking for its
//     server-side shot/LOS verification:
//     CppSDK/SDK/CodeV_classes.hpp:14106
//        ACVBaseMonsterCharacter::VerifyHitRegChannels : TArray<ECollisionChannel>
//     CppSDK/SDK/CodeV_classes.hpp:22127  UCVAbilityChkFunctionLibrary::
//        VerifyBulletPenetration / VerifyLocationPenetration (client-eye->target
//        rewind LOS trace). => a channel-SET occluder mask mirrors the game.
//
//  [DATA] Real CodeV wall FilterData captured from live memory (via the tested
//     CODEV reader header) decode as follows (Word1 = BlockingBits):
//        0xFD847EFF  (box occluder)     -> blocks 0,1,2,3,4,...,18  KEEP
//        0xFDDC7EFF  (small mesh)       -> blocks 0,1,2,3,4,...,18  KEEP
//        0xFD043E07  (small mesh)       -> blocks 0,1,2,   ...,18   KEEP (no 3/4!)
//        0xFD00BE00  (trigger volume)   -> blocks none of 0..7, no 18   SKIP
//     The ONLY bit set by all 3 keeps and clear in the skip that is also a
//     sight channel is bit18 (GameTraceChannel5); bits 3/4 (Visibility/Camera)
//     are set by the two solid occluders. => sight mask = {3,4,18}.
//     0xFD043E07 proves CodeV's cover trace uses GameTraceChannel5, NOT stock
//     ECC_Visibility — including bit18 is what makes small occluders survive.
//
//  [IDA] Reference cheats disagree, and neither is a channel *superset* filter:
//     anonx sub_48347C (static) : erases only the (516 verts,1024 tris,flags8)
//        viz-mesh fingerprint — no channel test, no size clamp.
//     CODEV Physx(1).h:1470     : skips Word1==0xFD00BE00 (channel test) — the
//        approach adopted here because it is the one aligned with [UE4-2].
// =============================================================================

#include <cstdint>

namespace px_filter {

// -----------------------------------------------------------------------------
// ECollisionChannel — stock UE4 ordinals [UE4-1] EngineTypes.h:688-726,
// re-confirmed against CodeV SDK FCollisionResponseContainer field order [SDK-1].
// The numeric value IS the bit index in Word1/Word2 [UE4-2].
// -----------------------------------------------------------------------------
enum ECollisionChannel : uint32_t {
    ECC_WorldStatic          = 0,
    ECC_WorldDynamic         = 1,
    ECC_Pawn                 = 2,
    ECC_Visibility           = 3,   // stock trace channel (TraceQuery)
    ECC_Camera               = 4,   // stock trace channel (TraceQuery)
    ECC_PhysicsBody          = 5,
    ECC_Vehicle              = 6,
    ECC_Destructible         = 7,
    ECC_EngineTraceChannel1  = 8,
    ECC_EngineTraceChannel6  = 13,
    ECC_GameTraceChannel1    = 14,
    ECC_GameTraceChannel5    = 18,  // [DATA]/[SDK-1] CodeV world-sight block channel
    ECC_GameTraceChannel18   = 31,
};

// PxShapeFlag bit values [UE4-3] PxShape.h:79-120 (PxU8-backed, PxShape.h:129).
enum PxShapeFlagBits : uint8_t {
    kShapeSimulation = 0x01,  // eSIMULATION_SHAPE   (1<<0)
    kShapeSceneQuery = 0x02,  // eSCENE_QUERY_SHAPE  (1<<1)  <- raycastable gate
    kShapeTrigger    = 0x04,  // eTRIGGER_SHAPE      (1<<2)
    kShapeVisualize  = 0x08,  // eVISUALIZATION      (1<<3)
};

// EPhysXFilterDataFlags — low bits of Word3 [UE4-4] PhysicsFiltering.h:21-27.
enum EPhysXFilterDataFlags : uint32_t {
    kPDF_SimpleCollision  = 0x0001,
    kPDF_ComplexCollision = 0x0002,
    kPDF_CCD              = 0x0004,
    kPDF_ContactNotify    = 0x0008,
    kPDF_StaticShape      = 0x0010,
    kPDF_ModifyContacts   = 0x0020,
};

// Word3 bit-field geometry [UE4-1].
constexpr uint32_t kNumExtraFilterBits      = 6;
constexpr uint32_t kNumCollisionChannelBits = 5;
constexpr uint32_t kNumFilterDataFlagBits   = 32 - kNumExtraFilterBits - kNumCollisionChannelBits; // 21

// -----------------------------------------------------------------------------
// THE occluder mask. A shape blocks line of sight iff it responds ECR_Block to
// any channel the game traces sight on. Derived from [DATA] (real wall Word1
// values) and mirrors the game's own channel SET [SDK-2]. Tunable: if IDA later
// pins additional CodeV sight channels, OR them in here — nothing else changes.
// -----------------------------------------------------------------------------
inline constexpr uint32_t ChannelBit(ECollisionChannel c) { return 1u << static_cast<uint32_t>(c); }

constexpr uint32_t kLosBlockMask =
      (1u << ECC_Visibility)         // 3  — stock sight trace
    | (1u << ECC_Camera)             // 4  — stock camera trace
    | (1u << ECC_GameTraceChannel5); // 18 — CodeV world-sight channel [DATA]

// -----------------------------------------------------------------------------
// Word3 decoders [UE4-1] PhysicsFiltering.h:120-131.
//   channel = (Word3 << NumExtraFilterBits) >> (32 - NumCollisionChannelBits)
// -----------------------------------------------------------------------------
inline uint32_t GetCollisionChannel(uint32_t word3) {
    return (word3 << kNumExtraFilterBits) >> (32 - kNumCollisionChannelBits);
}
inline uint32_t GetMaskFilter(uint32_t word3) {
    return word3 >> (32 - kNumExtraFilterBits);
}
inline uint32_t GetFilterFlags(uint32_t word3) {
    return word3 & ((1u << kNumFilterDataFlagBits) - 1u);
}

// -----------------------------------------------------------------------------
// Query predicates.
// -----------------------------------------------------------------------------

// [UE4-2] Does this shape's query FilterData block collision channel `c`?
inline bool BlocksChannel(uint32_t query_word1, ECollisionChannel c) {
    return (query_word1 & (1u << static_cast<uint32_t>(c))) != 0u;
}

// The engine-faithful "is this shape a line-of-sight occluder?" test.
// Excludes non-blocking trigger/overlap volumes (e.g. Word1==0xFD00BE00) that a
// scene-query bit alone would wrongly admit. [UE4-2]/[DATA]/[IDA CODEV:1470]
inline bool IsLineOfSightOccluder(uint32_t query_word1) {
    return (query_word1 & kLosBlockMask) != 0u;
}

// PxShapeFlag helpers [UE4-3].
inline bool IsSceneQueryShape(uint8_t shape_flags) { return (shape_flags & kShapeSceneQuery) != 0; }
inline bool IsTriggerShape(uint8_t shape_flags)    { return (shape_flags & kShapeTrigger)    != 0; }
inline bool IsSimulationShape(uint8_t shape_flags) { return (shape_flags & kShapeSimulation) != 0; }

// [UE4-4] Complexity-flag intersection with an emulated trace. `complex` = the
// bTraceComplex of the trace we imitate; a simple-only shape can't be hit by a
// complex trace and vice-versa. Provided for completeness; the static path emits
// trimesh/HF (complex) so callers emulating a complex sight-trace pass complex=true.
inline bool ComplexityMatches(uint32_t shape_word3, bool complex) {
    const uint32_t flags = GetFilterFlags(shape_word3);
    return complex ? (flags & kPDF_ComplexCollision) != 0
                   : (flags & kPDF_SimpleCollision)  != 0;
}

} // namespace px_filter

#endif // PUBGM_PX_FILTER_H
