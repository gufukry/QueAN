#ifndef PX_COLLECT_FILTER_H
#define PX_COLLECT_FILTER_H
// === Auto-split from PhysX.h (2026-07-18). Behavior-identical slice.
// === Include ONLY via PhysX.h (ordered umbrella); depends on prior modules.
// === CollectAll{Dynamic,Height,Static}RigidActorShapes + occluder predicates (uses px_filter).

std::vector<PrunerPayload> CollectAllDynamicRigidActorShapes() {
    // Faithful NpShapeManager multi-shape enumeration, identical to
    // CollectAllStaticRigidActorShapes but for dynamic rigid actors (type == 6).
    // 旧版只读 actor_view.shape_ptr 当成单一 m_single, 从不看 mShapes.mCount ——
    // 任何带 >1 个 shape 的动态 actor 会把 shape 表基址(mPtrs)当成 shape 压进去
    // (读出来是垃圾 → 指纹判定必失败), 而真正的 dome/烟 shape 全被丢掉。技能罩子
    // actor 只要携带一个以上 shape(罩体 mesh + 触发体/变体), 就永远进不了遮挡 BVH
    // → "部分圈有效、部分没效"(单 shape 罩子生效, 多 shape 罩子失效)。anonx 读
    // NpShapeManager 的 count 并遍历每个 shape。
    //   type  = u16 @ actor+0x8   -> 只留动态 actor (type == 6)
    //   count = u16 @ actor+0x30  (mShapes.mCount)
    //   table = u64 @ actor+0x28  (mShapes.mPtrs); count==1 → 内联 shape 指针,
    //                              count>1 → `count` 个 shape 指针数组(跳过空槽)
    std::vector<PrunerPayload> result;
    TArray<uint64_t> physx_scenes = read<TArray<uint64_t>>(GetPhysxInstancePtr() + 0x8);
    for (int i = 0; i < physx_scenes.count; i++) {
        const uint64_t scenes_ptr = read<uint64_t>(physx_scenes.base + static_cast<uint64_t>(i) * sizeof(uint64_t));
        if (scenes_ptr == 0) {
            continue;
        }
        TArray<uint64_t> actors = read<TArray<uint64_t>>(scenes_ptr + RigidActors);
        std::vector<uint64_t> actor_ptrs{};
        AddReadVecScatter<uint64_t>(actors.base, actors.count, &actor_ptrs);
        std::vector<PhysxActorScanView> actor_views{};
        BatchReadFixedObjects(actor_ptrs, &actor_views);
        for (size_t j = 0; j < actor_ptrs.size(); j++) {
            const uint64_t actor_ptr = actor_ptrs[j];
            const auto& actor_view = actor_views[j];
            if (actor_ptr == 0 || actor_view.actor_type != 6) {
                continue;
            }
            const uint16_t shape_count = actor_view.shape_count;
            if (shape_count == 0) {
                continue;
            }
            const uint64_t shape_table = actor_view.shape_ptr;  // mShapes.mPtrs
            if (shape_table == 0) {
                continue;
            }
            if (shape_count == 1) {
                // 单 shape actor: mPtrs 内联持有 shape 指针。
                result.push_back(PrunerPayload{.Shape = shape_table, .Actor = actor_ptr});
                continue;
            }
            // 多 shape actor: mPtrs 指向 shape_count 个 shape 指针。
            std::vector<uint64_t> shape_ptrs(shape_count, 0);
            GetAddress(shape_table, shape_ptrs.data(), shape_ptrs.size() * sizeof(uint64_t));
            for (const uint64_t shape_ptr : shape_ptrs) {
                if (shape_ptr == 0) {
                    continue;  // 跳过空槽, 继续扫描(与静态路一致)
                }
                result.push_back(PrunerPayload{.Shape = shape_ptr, .Actor = actor_ptr});
            }
        }
    }
    return result;
}


// IDA HeightField path sub_47BD70 @0x47bd98: MOV W0,#7 ; BL sub_472948
// — same actor_type==7 collect as SceneRange. Multi-shape NpShapeManager walk
// is required (count@+0x30 / table@+0x28); single-shape-only dropped HF on
// multi-shape terrain actors. Geometry type eHEIGHTFIELD is selected later in
// GetMeshData (IDA CMP W8,#6 @0x47c240).
std::vector<PrunerPayload> CollectAllHeightRigidActorShapes() {
    std::vector<PrunerPayload> result;
    TArray<uint64_t> physx_scenes = read<TArray<uint64_t>>(GetPhysxInstancePtr() + 0x8);
    for (int i = 0; i < physx_scenes.count; i++) {
        const uint64_t scenes_ptr = read<uint64_t>(physx_scenes.base + static_cast<uint64_t>(i) * sizeof(uint64_t));
        if (scenes_ptr == 0) {
            continue;
        }
        TArray<uint64_t> actors = read<TArray<uint64_t>>(scenes_ptr + RigidActors);
        std::vector<uint64_t> actor_ptrs{};
        AddReadVecScatter<uint64_t>(actors.base, actors.count, &actor_ptrs);
        std::vector<PhysxActorScanView> actor_views{};
        BatchReadFixedObjects(actor_ptrs, &actor_views);
        for (size_t j = 0; j < actor_ptrs.size(); j++) {
            const uint64_t actor_ptr = actor_ptrs[j];
            const auto& actor_view = actor_views[j];
            if (actor_ptr == 0 || actor_view.actor_type != 7) {
                continue;
            }
            const uint16_t shape_count = actor_view.shape_count;
            if (shape_count == 0) {
                continue;
            }
            const uint64_t shape_table = actor_view.shape_ptr;
            if (shape_table == 0) {
                continue;
            }
            if (shape_count == 1) {
                result.push_back(PrunerPayload{.Shape = shape_table, .Actor = actor_ptr});
                continue;
            }
            std::vector<uint64_t> shape_ptrs(shape_count, 0);
            GetAddress(shape_table, shape_ptrs.data(), shape_ptrs.size() * sizeof(uint64_t));
            for (const uint64_t shape_ptr : shape_ptrs) {
                if (shape_ptr == 0) {
                    continue;
                }
                result.push_back(PrunerPayload{.Shape = shape_ptr, .Actor = actor_ptr});
            }
        }
    }
    return result;
}

std::vector<PrunerPayload> CollectAllStaticRigidActorShapes() {
    // Faithful port of PhysX::CollectRigidActorShapes(ActorType=7) (reference 0x49fc78,
    // called from LoadShapeByRange 0x4aedc0). The reference reads the NpShapeManager
    // with FIXED offsets and trusts the shape count verbatim -- no offset probing, no
    // geometry-type validation, no invalid-streak break:
    //   type  = u16 @ actor+0x8   -> keep only static actors (type == 7)
    //   count = u16 @ actor+0x30  (mShapes.mCount)
    //   table = u64 @ actor+0x28  (mShapes.mPtrs)
    //     count == 0 -> skip actor
    //     count == 1 -> actor+0x28 IS the single shape pointer
    //     count  > 1 -> actor+0x28 points to `count` shape pointers (null slots skipped)
    std::vector<PrunerPayload> result;
    TArray<uint64_t> physx_scenes = read<TArray<uint64_t>>(GetPhysxInstancePtr() + 0x8);

    uint32_t actor_count = 0;
    uint32_t multi_actor_count = 0;
    uint32_t shape_total = 0;

    for (int i = 0; i < physx_scenes.count; i++) {
        const uint64_t scenes_ptr = read<uint64_t>(physx_scenes.base + static_cast<uint64_t>(i) * sizeof(uint64_t));
        if (scenes_ptr == 0) {
            continue;
        }
        TArray<uint64_t> actors = read<TArray<uint64_t>>(scenes_ptr + RigidActors);
        std::vector<uint64_t> actor_ptrs{};
        AddReadVecScatter<uint64_t>(actors.base, actors.count, &actor_ptrs);
        std::vector<PhysxActorScanView> actor_views{};
        BatchReadFixedObjects(actor_ptrs, &actor_views);
        for (size_t j = 0; j < actor_ptrs.size(); j++) {
            const uint64_t actor_ptr = actor_ptrs[j];
            const auto& actor_view = actor_views[j];
            if (actor_ptr == 0 || actor_view.actor_type != 7) {
                continue;
            }
            const uint16_t shape_count = actor_view.shape_count;
            if (shape_count == 0) {
                continue;
            }
            const uint64_t shape_table = actor_view.shape_ptr;  // mShapes.mPtrs
            if (shape_table == 0) {
                continue;
            }
            actor_count++;
            if (shape_count == 1) {
                // Single-shape actor: mPtrs holds the shape pointer inline.
                result.push_back(PrunerPayload{.Shape = shape_table, .Actor = actor_ptr});
                shape_total++;
                continue;
            }

            // Multi-shape actor: mPtrs points to `shape_count` shape pointers.
            multi_actor_count++;
            std::vector<uint64_t> shape_ptrs(shape_count, 0);
            GetAddress(shape_table, shape_ptrs.data(), shape_ptrs.size() * sizeof(uint64_t));
            for (const uint64_t shape_ptr : shape_ptrs) {
                if (shape_ptr == 0) {
                    continue;  // reference skips null slots and keeps scanning
                }
                result.push_back(PrunerPayload{.Shape = shape_ptr, .Actor = actor_ptr});
                shape_total++;
            }
        }
    }

    static uint32_t static_collect_log_counter = 0;
    static_collect_log_counter++;
    if ((static_collect_log_counter % 24) == 0) {
        LOGI("[PhysX][StaticCollect] actors=%u shapes=%u multi=%u (ref CollectRigidActorShapes type=7)",
             actor_count,
             shape_total,
             multi_actor_count);
    }
    return result;
}

// ---- DynamicRigid occluder rules ----
// Source of truth: IDA MCP anonx_320000000.bin  sub_4734CC @ 0x4734CC (size 0x2874)
// Live re-verified 2026-07-18 on instance port 13338 (function re-defined, disasm dump).
//
// Three identical KEEP copies + one ERASE copy. All are conjunctions
// (type AND vert_size AND idx_size AND flags) — NEVER a flags-only OR set.
//
// ── KEEP (admit into embree DynamicRigid BVH) ────────────────────────────
// Site KEEP1 @0x474d34  (struct fields +0xA0 type, +0x20 verts, +0x38 idx, +0x50 flags)
// Site KEEP2 @0x4752dc  (struct fields +0x80 type, +0x00 verts, +0x18 idx, +0x30 flags)
// Site KEEP3 @0x47561c  (struct fields +0xA0 type, +0x20 verts, +0x38 idx, +0x50 flags)
//
//   type==3 box:
//     CMP #0x60 @0x474d50 / 0x4752f8 / 0x475638   vert_bytes
//     CMP #0x90 @0x474d60 / 0x475308 / 0x475648   idx_bytes
//     CMP #0xB  @0x474d6c / 0x475314 / 0x475654   flags
//     B.EQ keep
//
//   type==5 tri (W23=#0x1830 @0x474c28, W15=#0x6420 @0x474c2c):
//     vert_bytes==0x1830 → idx==#3,LSL#12 (0x3000) → flags==0xA   @0x474dcc..0x474de4
//     vert_bytes==0x6420 → idx==#0xA140              → flags==0xA   @0x474db4..0x474de4
//     vert_bytes==0x222C → idx==#0x3F60              → flags==0xA   @0x474d90..0x474de4
//     else reject (B loc_475040 / loc_4750CC / loc_475714)
//
// ── ERASE / blacklist (LABEL_562 force-remove, never admit) ──────────────
// Site ERASE @0x4750d8  (vert COUNT from float-buffer/3, idx +0x18, flags +0x30)
//   MOV W20,#0x9990 @0x47509c ; mul-inv-of-3 in X23 @0x475098/0x4750a8
//   n_verts = ((end-begin)>>2) * 0xAAAAAAAAAAAAAAAB   ; = float_count/3
//   n_verts==0x204 (516)  + idx==0x3000 + flags==8  → BL erase chain @0x475160
//   n_verts==0x2D9 (729)  + idx==0x3F60 + flags==8  → erase
//   n_verts==0x72D (1837) + idx==0x9990 + flags==0xB → erase
//
// ── index bytes = ALWAYS nb_tris*3*4 (post-widen) ───────────────────────
// IDA sub_483654 (live dump):
//   0x483f10  ADD W1, W8, W8,LSL#1     ; count = nb_tris * 3
//   0x483f14  TBNZ W22, #1, loc_483F58 ; Flags bit1 = 16-bit indices
//   0x484074  USHLL V0.4S, V0.4H, #0   ; vmovl_u16 → u32 (SIMD widen)
//   0x48409c  LDRH / STR W             ; scalar widen: 2B → 4B per index
//   0x48401c  ADD X10, X12, X10,LSL#2  ; dst_end = dst + count*4
// KEEP/ERASE then compare vector end-begin to 0x3000/0x3F60/0xA140/0x9990
// (@0x474dd4 CMP #3,LSL#12 etc). NEVER compare native 16-bit width (count*2).
//
// Static SceneRange has NO fingerprint gate (different path).

inline bool IsOccluderGeometryType(PxGeometryType type) {
    // Static SceneRange admission only — DynamicRigid uses fingerprint tables below.
    return type == PxGeometryType::eTRIANGLEMESH
        || type == PxGeometryType::eBOX
        || type == PxGeometryType::eCONVEXMESH;
}

// IDA KEEP measures expanded PxVec3 buffer bytes (end-begin), not raw counts.
inline constexpr uint64_t kZenVertBytesBox = 0x60ull;     // 8 * sizeof(PxVec3)
inline constexpr uint64_t kZenIdxBytesBox  = 0x90ull;     // 36 * sizeof(uint32_t)
inline constexpr uint8_t  kZenFlagsBoxKeep = 0x0Bu;

inline constexpr uint64_t kZenVertBytes516  = 0x1830ull;  // 516 * 12
inline constexpr uint64_t kZenVertBytes729  = 0x222Cull;  // 729 * 12
inline constexpr uint64_t kZenVertBytes2136 = 0x6420ull;  // 2136 * 12
inline constexpr uint64_t kZenIdxBytes516   = 0x3000ull;  // #3,LSL#12
inline constexpr uint64_t kZenIdxBytes729   = 0x3F60ull;
inline constexpr uint64_t kZenIdxBytes2136  = 0xA140ull;
inline constexpr uint8_t  kZenFlagsTriKeep  = 0x0Au;

inline constexpr uint32_t kZenVertsBlack516  = 0x204u;    // 516
inline constexpr uint32_t kZenVertsBlack729  = 0x2D9u;    // 729
inline constexpr uint32_t kZenVertsBlack1837 = 0x72Du;    // 1837
inline constexpr uint64_t kZenIdxBytes1837   = 0x9990ull;
inline constexpr uint8_t  kZenFlagsTriVis    = 0x08u;     // visualization only
inline constexpr uint8_t  kZenFlagsBlack1837 = 0x0Bu;

// Compile-time lock to IDA immediates (fail build if table drifts).
static_assert(kZenVertBytes516  == 516ull  * 12ull, "IDA MOV #0x1830");
static_assert(kZenVertBytes729  == 729ull  * 12ull, "IDA MOV #0x222C");
static_assert(kZenVertBytes2136 == 2136ull * 12ull, "IDA MOV #0x6420");
// idx_bytes = nb_tris * 3 * sizeof(uint32_t)  — post USHLL widen only.
static_assert(kZenIdxBytes516   == 1024ull * 3ull * 4ull, "IDA CMP #3,LSL#12 = 0x3000");
static_assert(kZenIdxBytes729   == 1352ull * 3ull * 4ull, "IDA MOV #0x3F60");
static_assert(kZenIdxBytes2136  == 3440ull * 3ull * 4ull, "IDA MOV #0xA140");
static_assert(kZenIdxBytes1837  == 3276ull * 3ull * 4ull, "IDA MOV #0x9990");
static_assert(kZenVertsBlack516  == 516u,  "IDA CMP #0x204");
static_assert(kZenVertsBlack729  == 729u,  "IDA CMP #0x2D9");
static_assert(kZenVertsBlack1837 == 1837u, "IDA CMP #0x72D");

// Fingerprint index size after sub_483654 16→32 widen. Never use count*2.
inline uint64_t ZenExpandedIndexBytes(uint32_t nb_tris) {
    return static_cast<uint64_t>(nb_tris) * 3ull * 4ull;
}

inline uint64_t ZenExpandedVertBytes(uint32_t nb_vertices) {
    return static_cast<uint64_t>(nb_vertices) * 12ull;  // sizeof(PxVec3)
}

// KEEP white-list — exact conjunctions from KEEP1/2/3.
// Compared on expanded buffer sizes (IDA: LDP end,begin; SUB).
inline bool IsZenDynamicRigidTrimeshPairedKeep(uint64_t vert_bytes,
                                              uint64_t index_bytes,
                                              uint8_t flags) {
    // CMP W8,#0xA  @0x474de0 / 0x475390 / 0x47570c — exact, not mask.
    if (flags != kZenFlagsTriKeep) {
        return false;
    }
    if (vert_bytes == kZenVertBytes516  && index_bytes == kZenIdxBytes516)  return true;
    if (vert_bytes == kZenVertBytes2136 && index_bytes == kZenIdxBytes2136) return true;
    if (vert_bytes == kZenVertBytes729  && index_bytes == kZenIdxBytes729)  return true;
    return false;
}

// ERASE blacklist — LABEL_562 @0x475160 chain. Must never remain in BVH.
// IDA compares vertex COUNT here (float_count/3), not vert_bytes.
inline bool IsZenDynamicRigidTrimeshBlacklisted(uint32_t nb_vertices,
                                                uint64_t index_bytes,
                                                uint8_t flags) {
    if (nb_vertices == kZenVertsBlack516  && index_bytes == kZenIdxBytes516  && flags == kZenFlagsTriVis)    return true;
    if (nb_vertices == kZenVertsBlack729  && index_bytes == kZenIdxBytes729  && flags == kZenFlagsTriVis)    return true;
    if (nb_vertices == kZenVertsBlack1837 && index_bytes == kZenIdxBytes1837 && flags == kZenFlagsBlack1837) return true;
    return false;
}

// DynamicRigid keep predicate — sub_4734CC KEEP sites only.
// Anything not matching KEEP is rejected (default-deny). Blacklist is explicit
// defense-in-depth for the three ERASE rows that share size with KEEP but differ in flags.
//
// tm_pre != nullptr 时用调用方已经批量读好的 TriangleMeshT,不再自己发单读。
// 这个谓词在 LoadDynamicRigidShape 里对场景中**每一个**动态 shape 每周期都跑一遍
// (px_scene.h:322),原来每次命中三角网格就是一次阻塞单读 ioctl —— 一局里动态刚体
// (人/投掷物/可动道具)几百个,10Hz 就是每秒上千次串行单读,全压在 reader 用的同一条
// 驱动通道上。批量读版本把它们并成一次 batch。
inline bool IsZenDynamicRigidOccluder(const PhysX::ShapeDataT& shape_data,
                                      const PhysX::TriangleMeshT* tm_pre = nullptr) {
    if (shape_data.mType == PxGeometryType::eTRIANGLEMESH) {
        // CMP W8,#5 @0x474d38 / 0x4752e0 / 0x475620
        const uint8_t flags = shape_data.m_shape_flags;
        const auto* mesh_ptr =
            ((const PhysX::PxTriangleMeshGeometryT&)shape_data.Shape.GetGeometry()).mTriangleMesh;
        if (mesh_ptr == nullptr) {
            return false;
        }
        PhysX::TriangleMeshT tm_local{};
        if (tm_pre == nullptr) {
            tm_local = read<PhysX::TriangleMeshT>(reinterpret_cast<uintptr_t>(mesh_ptr));
            tm_pre = &tm_local;
        }
        const PhysX::TriangleMeshT& tm = *tm_pre;
        const uint32_t nb_verts = tm.mNbVertices;
        const uint32_t nb_tris = tm.mNbTriangles;
        if (nb_verts == 0 || nb_tris == 0 ||
            nb_verts > kPhysxMeshMaxElements ||
            nb_tris > kPhysxMeshMaxElements / 3) {
            return false;
        }
        const uint64_t vert_bytes = ZenExpandedVertBytes(nb_verts);
        const uint64_t index_bytes = ZenExpandedIndexBytes(nb_tris);
        // ERASE rows first (LABEL_562). 516/729@0x08 and 1837@0x0B never KEEP.
        if (IsZenDynamicRigidTrimeshBlacklisted(nb_verts, index_bytes, flags)) {
            return false;
        }
        return IsZenDynamicRigidTrimeshPairedKeep(vert_bytes, index_bytes, flags);
    }
    if (shape_data.mType == PxGeometryType::eBOX) {
        // CMP #3 / #0x60 / #0x90 / #0xB  @0x474d40..0x474d70
        // GetMeshData expands every eBOX to exactly 8 verts + 36 u32 indices,
        // so the size arms are identity; flags==0x0B is the live discriminator.
        // Still require flags exactly 0x0B (not a mask).
        return shape_data.m_shape_flags == kZenFlagsBoxKeep;
    }
    // type∉{3,5} → reject (plane/capsule/sphere/convex/hf never enter DynamicRigid BVH here)
    return false;
}

// 取该 shape 每周期重分类需要的 TriangleMesh* (非三角网格返回 0),供调用方批量预读。
inline uint64_t DynamicRigidTriangleMeshPtr(const PhysX::ShapeT& shape) {
    if (shape.ShapeCore.getGeometryType() != PxGeometryType::eTRIANGLEMESH) {
        return 0;
    }
    return reinterpret_cast<uint64_t>(
        ((const PhysX::PxTriangleMeshGeometryT&)shape.GetGeometry()).mTriangleMesh);
}

// Lightweight shape-only evaluate for per-tick reclassify (LoadDynamicRigidShape).
// tm_pre 由调用方批量读出的 TriangleMeshT (见 DynamicRigidTriangleMeshPtr)。
inline bool IsZenDynamicRigidOccluderShape(const PhysX::ShapeT& shape,
                                           const PhysX::TriangleMeshT* tm_pre = nullptr) {
    PhysX::ShapeDataT shape_data{};
    shape_data.Shape = shape;
    shape_data.m_shape_flags = shape.ShapeCore.mCore.mShapeFlags;
    shape_data.mType = shape.ShapeCore.getGeometryType();
    return IsZenDynamicRigidOccluder(shape_data, tm_pre);
}

// Type-aware geometry resource key for DynamicRigid ptrCache (sub_4734CC map).
// triangle → TriangleMesh* ; box → shape ptr (no standalone mesh resource).
// NEVER reinterpret non-triangle geometry as PxTriangleMeshGeometryT.
inline uint64_t DynamicRigidGeometryKey(const PhysX::ShapeT& shape, uint64_t shape_ptr) {
    const PxGeometryType type = shape.ShapeCore.getGeometryType();
    if (type == PxGeometryType::eTRIANGLEMESH) {
        const auto* mesh =
            ((const PhysX::PxTriangleMeshGeometryT&)shape.GetGeometry()).mTriangleMesh;
        return reinterpret_cast<uint64_t>(mesh);
    }
    if (type == PxGeometryType::eBOX) {
        return shape_ptr;
    }
    return 0;
}

enum class StaticOccluderRejectReason : uint8_t {
    Keep = 0,
    Geometry = 1,
    Blacklist = 2,        // sub_48347C SceneRange erase fingerprint / non-scene-query
    NonSightBlocker = 3,  // UE4 Word1 blocks no sight channel (px_filter): trigger/overlap volume
};

// SceneRange non-query gate (IDA erase intent + engine scene-query semantics).
// IDA sub_48347C hard-erases type5/516/1024/flags==8 (pure eVISUALIZATION).
// eSCENE_QUERY_SHAPE = bit1 (0x2). Any static triangle without that bit cannot
// affect engine LOS but would false-block our Embree rays at fixed map spots.
// Require (flags & 0x2) != 0 for all static triangle occluders.
inline bool IsSceneRangeNonQueryTrimesh(const PhysX::ShapeDataT& shape_data) {
    if (shape_data.mType != PxGeometryType::eTRIANGLEMESH) {
        return false;
    }
    return (shape_data.m_shape_flags & 0x2u) == 0;
}

inline StaticOccluderRejectReason EvaluateStaticWorldOccluder(const PhysX::ShapeDataT& shape_data) {
    if (!IsOccluderGeometryType(shape_data.mType)) {
        return StaticOccluderRejectReason::Geometry;
    }
    if (shape_data.mType == PxGeometryType::eHEIGHTFIELD) {
        return StaticOccluderRejectReason::Geometry;
    }
    // eSCENE_QUERY_SHAPE (0x2) gate — a shape without it is not even in the
    // engine's raycast pruner [UE4-3 NpShapeManager.cpp:50,223]; keeping it also
    // subsumes anonx sub_48347C's (516v,1024t,flags8) viz-mesh erase (flags8 has
    // no 0x2 bit), so no per-mesh fingerprint is needed on the static path.
    if (IsSceneRangeNonQueryTrimesh(shape_data)) {
        return StaticOccluderRejectReason::Blacklist;
    }
    // Line-of-sight occluder gate — the shape must actually BLOCK a sight channel.
    // Engine rule: shape blocks channel C  <=>  QueryFilterData.Word1 & (1<<C)
    // [UE4-2 CollisionQueryFilterCallback.cpp:63-82]. This is what separates real
    // walls/cover from scene-query-enabled-but-non-blocking trigger/overlap volumes
    // (e.g. Word1==0xFD00BE00) that the 0x2 gate alone would wrongly admit
    // [IDA CODEV Physx(1).h:1470 / DATA wall constants]. Catches ALL custom walls
    // by response, with no class-name or vertex-count matching.
    if (!px_filter::IsLineOfSightOccluder(shape_data.Shape.ShapeCore.QueryFilterData.word1)) {
        return StaticOccluderRejectReason::NonSightBlocker;
    }
    return StaticOccluderRejectReason::Keep;
}

inline uint64_t GetGeometryStableKey(const PhysX::ShapeDataT& shape_data) {
    if (shape_data.mType == PxGeometryType::eTRIANGLEMESH) {
        return reinterpret_cast<uint64_t>(((const PhysX::PxTriangleMeshGeometryT&)shape_data.Shape.GetGeometry()).mTriangleMesh);
    }
    if (shape_data.mType == PxGeometryType::eCONVEXMESH) {
        return reinterpret_cast<uint64_t>(((const PhysX::PxConvexMeshGeometryT&)shape_data.Shape.GetGeometry()).ConvexMesh);
    }
    if (shape_data.mType == PxGeometryType::eHEIGHTFIELD) {
        return reinterpret_cast<uint64_t>(((const PhysX::PxHeightFieldGeometryT&)shape_data.Shape.GetGeometry()).mHeightField);
    }
    // Primitive colliders have no standalone mesh pointer; use shape ptr.
    return shape_data.UniqueKey.Shape;
}


#endif // PX_COLLECT_FILTER_H
