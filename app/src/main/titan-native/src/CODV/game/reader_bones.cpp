#include "reader.h"

#include "reader_detail.h"
#include "ue4/BoneResolver.h"

#include <cmath>
#include <cstring>

using namespace codv::reader_detail;

namespace {

bool IsZenBackupWriteMode(const FBoneTransformRaw& root_raw)
{
    return root_raw.translation.x == 0.0f &&
           root_raw.translation.y == 0.0f &&
           root_raw.translation.z == 0.0f;
}

} // namespace

bool FDataReader::BuildBonePositions(BaseRW* drv, uintptr_t mesh,
                                        const FBoneData& bd, FBonePositions& out,
                                        FPlayerBoneTranslationCache& cache,
                                        uintptr_t actor_addr, const Vector3& actor_pos)
{
    out = {};
    if (!drv || !IsValidPtr(mesh) || !IsSaneVector(actor_pos)) {
        return false;
    }

    struct BoneSlot { int idx; Vector3* dst; int slot; };
    BoneSlot slots[] = {
        { bd.HeadIndex,          &out.Head,          0  },
        { bd.NeckIndex,          &out.Neck,          1  },
        { bd.PelvisIndex,        &out.Pelvis,        2  },
        { bd.LeftShoulderIndex,  &out.LeftShoulder,  3  },
        { bd.RightShoulderIndex, &out.RightShoulder, 4  },
        { bd.LeftElbowIndex,     &out.LeftElbow,     5  },
        { bd.RightElbowIndex,    &out.RightElbow,    6  },
        { bd.LeftHandIndex,      &out.LeftHand,      7  },
        { bd.RightHandIndex,     &out.RightHand,     8  },
        { bd.LeftHipIndex,       &out.LeftHip,       9  },
        { bd.RightHipIndex,      &out.RightHip,      10 },
        { bd.LeftKneeIndex,      &out.LeftKnee,      11 },
        { bd.RightKneeIndex,     &out.RightKnee,     12 },
        { bd.LeftFootIndex,      &out.LeftFoot,      13 },
        { bd.RightFootIndex,     &out.RightFoot,     14 },
    };

    // ComponentToWorld 走参考样本 fn_0018053f138 @0x180546E94 的取样契约:
    // 同一地址按页切分读两份, 两份平移互差 <=5 单位 (fn_001805ee794, FCMP 25.0)
    // 才算这一对没撕裂。
    //
    // 为什么要双读而不是"合理性带闸": C2W 的 rotation 是四元数, 撕裂读到的前后
    // 半帧混合值每个分量仍在 [-1,1] 内 → |q|^2 落在 [0,4], 任何模长带都拦不住;
    // 而 TransformBoneLocalToWorld 直接用未归一化的 q 建矩阵, |q|^2 != 1 时建出的
    // 不是旋转矩阵而是带缩放的矩阵 → 整具骨骼按 |q|^2 放大/塌缩一帧
    // (= "骨骼突然变大缩小/抽搐"), 且 C2W 扇出到全部 15 骨。
    //
    // **比对失败绝不作废这个 actor**: 样本 @0x180546ee8 是 TBZ W0,#0 →
    // loc_180546F0C(MOV W28,WZR 后继续走), 不是 return。两次跨进程 ioctl 之间线程
    // 随时可能被抢占, 而 C2W 平移随人移动 —— 抢占一次就轻松超 5 单位, 按失败作废
    // 就是随机漏人、越动漏得越狠。所以: 不一致就再采一次, 仍不一致就退回样本对
    // 单个 FTransform 的唯一判据 —— 有限性(fn_001805ee794 第一段)。
    // 只有全部采样都非有限才当读失败, 这与改动前 IsSaneComponentTransform 的
    // isfinite 分支同路, 不新增任何丢人路径。
    const uintptr_t component_addr =
        mesh + UE4::Offsets::USkinnedMeshComponent::ComponentToWorld;
    FBoneTransformRaw component{};
    FBoneTransformRaw component_prev{};
    bool component_finite = false;
    for (int attempt = 0; attempt < 3; ++attempt) {
        FBoneTransformRaw sample{};
        if (!ReadTransformPaged(drv, component_addr, sample)) {
            continue;
        }
        const bool sample_finite = IsTransformAllFinite(sample);
        if (sample_finite) {
            component = sample;
            component_finite = true;
        }
        if (attempt > 0 && AreTransformsConsistent(component_prev, sample)) {
            component = sample;
            component_finite = true;
            break;
        }
        component_prev = sample;
    }
    if (!component_finite) {
        return false;
    }

    uintptr_t bone_arr = drv->read<uintptr_t>(mesh + UE4::Offsets::USkinnedMeshComponent::BoneArray);
    if (!IsValidBoneArrayAddress(bone_arr)) {
        return false;
    }

    // ZEN sub_498E68 bone path: translation_base = actor position from
    // sub_48CA70, then += ReplicatedMovement * -0.011 (skipped in raw mode).
    // ComponentToWorld supplies rotation/scale only — do not substitute
    // C2W.translation for actor_pos (that diverges from ZEN).
    const Vector3 actor_origin_nudged = actor_pos;
    constexpr bool use_raw_bones = true;
    // root 读失败时结构体留在全零 —— 而全零恰好正是 IsZenBackupWriteMode 的判据。
    // 此前返回值被丢弃, 于是一次失败会同时干两件坏事: 把 15 根骨的 relative 减数
    // 静默换成 0(等于全部改按 absolute 解释), 并把这一帧误当成 backup 模式写进
    // backup bank。**修法不是作废 actor** —— 只是这一帧不走 relative 分支、不写
    // backup bank, 后面的 absolute / primary bank / 栈上 absolute 三级照常。
    FBoneTransformRaw root_raw{};
    // Raw bones never consume the relative root or backup bank.
    bool root_ok = false;
    if constexpr (!use_raw_bones) {
        root_ok = ReadTransformPaged(drv, bone_arr, root_raw);
    }
    const bool write_backup_bank = root_ok && !use_raw_bones && IsZenBackupWriteMode(root_raw);

    // ZEN's 0x580 bone cache is keyed by actor, not by the current mesh pointer.
    // Mesh/skel pointers can change transiently without invalidating the actor's
    // primary raw bank or +0x4C8 world-position bank.
    (void)PrepareBoneCacheContext(cache, actor_addr);

    int min_idx = INT32_MAX;
    int max_idx = -1;
    for (int i = 0; i < UE4::Offsets::Limits::BoneSlotCount; ++i) {
        const int idx = slots[i].idx;
        if (idx < 0) continue;
        if (idx < min_idx) min_idx = idx;
        if (idx > max_idx) max_idx = idx;
    }
    auto& bone_batch = BoneReadBuffer;
    int batch_base_idx = 0;
    bool batch_ok = false;
    if (max_idx >= 0 && max_idx >= min_idx) {
        const size_t span = static_cast<size_t>(max_idx - min_idx + 1) *
                            UE4::Offsets::USkinnedMeshComponent::BoneTransformStride;
        bone_batch.resize(span);
        const uintptr_t batch_addr = bone_arr +
            static_cast<uintptr_t>(min_idx) * UE4::Offsets::USkinnedMeshComponent::BoneTransformStride;
        // span 覆盖 min_idx..max_idx, 常跨多页。整段一发 readv 时后端可能只填了
        // 前几页却报成功 —— bone_batch 是跨 actor 复用的 BoneReadBuffer, 尾部会
        // 留着上一个敌人的骨骼 (= 单肢错位/抽搐)。按页切分后任一页失败即
        // batch_ok=false, 逐骨回退重读。
        batch_ok = drv->readv_physx(drv->GetPid(), batch_addr, bone_batch.data(), span);
        batch_base_idx = min_idx;
    }
    auto get_batched_raw = [&](int idx, FBoneTransformRaw& raw) -> bool {
        if (!batch_ok || idx < batch_base_idx) return false;
        const size_t off = static_cast<size_t>(idx - batch_base_idx) *
                           UE4::Offsets::USkinnedMeshComponent::BoneTransformStride;
        if (off + sizeof(FBoneTransformRaw) > bone_batch.size()) return false;
        std::memcpy(&raw, bone_batch.data() + off, sizeof(FBoneTransformRaw));
        return true;
    };
    auto read_bone_raw = [&](int idx, FBoneTransformRaw& raw) -> bool {
        if (get_batched_raw(idx, raw)) {
            return true;
        }
        const uintptr_t addr = bone_arr +
            static_cast<uintptr_t>(idx) * UE4::Offsets::USkinnedMeshComponent::BoneTransformStride;
        return ReadTransformPaged(drv, addr, raw);
    };

    bool wrote_primary_bank = false;
    bool wrote_backup_bank = false;

    for (int i = 0; i < UE4::Offsets::Limits::BoneSlotCount; i++) {
        if (slots[i].idx < 0 || slots[i].dst == nullptr) {
            continue;
        }

        FBoneTransformRaw raw{};
        // zenith_core 0x49EC2C..0x49EC3C: bone_arr + idx*0x30, read 0x28.
        const bool fresh_raw = read_bone_raw(slots[i].idx, raw);
        bool has_raw = false;

        // IDA sub_498E68 non-raw gate (0x49EC4C..0x49EDB8):
        //   1) relative = bone - root; if z∈[0,190] |x|≤55 |y|≤40 → cache relative
        //   2) else if absolute in same bounds → cache absolute (0x49ECF8)
        //   3) else if PrimaryValid@+0x57C → load primary bank
        //   4) else keep absolute on stack and still transform (0x49ED90→0x49EDC4)
        // Titan used to force relative-only + actor-origin on miss (anti-ZEN).
        if (fresh_raw) {
            if (use_raw_bones) {
                has_raw = true;
            } else {
                FBoneTransformRaw relative_raw = raw;
                relative_raw.translation =
                    relative_raw.translation - root_raw.translation;
                // root 没读到就跳过 relative(减数会是 0, 等于把 absolute 冒充成
                // relative 塞进 primary bank), 直接落到下面的 absolute 分支。
                if (root_ok && IsCacheableBoneRaw(relative_raw)) {
                    raw = relative_raw;
                    has_raw = true;
                    if (UpdateBoneRawCache(cache, slots[i].slot, raw, write_backup_bank)) {
                        wrote_primary_bank = true;
                        wrote_backup_bank = wrote_backup_bank || write_backup_bank;
                    }
                } else if (IsCacheableBoneRaw(raw)) {
                    // Absolute-in-bounds path @ 0x49ECF8..0x49ED0C.
                    has_raw = true;
                    if (UpdateBoneRawCache(cache, slots[i].slot, raw, write_backup_bank)) {
                        wrote_primary_bank = true;
                        wrote_backup_bank = wrote_backup_bank || write_backup_bank;
                    }
                } else {
                    FBoneTransformRaw primary_raw{};
                    if (TryLoadPrimaryBoneRaw(cache, slots[i].slot, primary_raw)) {
                        raw = primary_raw;
                        has_raw = true;
                    } else {
                        // !PrimaryValid: ZEN still transforms stack absolute.
                        has_raw = true;
                    }
                }
            }
        }

        if (!has_raw && !use_raw_bones) {
            FBoneTransformRaw primary_raw{};
            if (TryLoadPrimaryBoneRaw(cache, slots[i].slot, primary_raw)) {
                raw = primary_raw;
                has_raw = true;
            }
        }

        if (!has_raw) {
            // No fresh/primary local at all: emit actor only when smooth is cold.
            // ZEN loc_49EEF4 seeds smooth with actor only if !PrimaryValid.
            if (!use_raw_bones && IsSaneVector(actor_origin_nudged)) {
                Vector3 held{};
                if (TryLoadSmoothWorld(cache, slots[i].slot, held) && held.IsFinite()) {
                    *slots[i].dst = held;
                } else {
                    *slots[i].dst = actor_origin_nudged;
                    cache.SmoothWorld[slots[i].slot] = actor_origin_nudged;
                    cache.SmoothMask |= static_cast<uint16_t>(1u << slots[i].slot);
                }
                out.bSlotValid[slots[i].slot] = true;
                out.bHasAny = true;
            }
            continue;
        }

        Vector3 world = TransformBoneLocalToWorld(component, actor_origin_nudged, raw.translation);
        if (use_raw_bones) {
            // ZEN raw path only needs finite world (0x49EE1C Inf gate).
            if (!world.IsFinite()) {
                continue;
            }
            *slots[i].dst = world;
            out.bSlotValid[slots[i].slot] = true;
            out.bHasAny = true;
            continue;
        }

        // ZEN 0x49EE1C..0x49EF2C: finite-only world gate (not Titan IsSaneVector).
        // smooth if PrimaryValid && dist<1000 → 0.4*cur+0.6*prev;
        // dist>=1000 → store cur; invalid + PrimaryValid → prev; else actor.
        Vector3 final_world{};
        const bool world_valid = world.IsFinite();
        if (!ApplyBoneSmooth(cache, slots[i].slot, world, world_valid, final_world)) {
            if (!IsSaneVector(actor_origin_nudged)) {
                continue;
            }
            // Seed smooth only when bank was empty (matches 0x49EF24 TBNZ skip).
            final_world = actor_origin_nudged;
            cache.SmoothWorld[slots[i].slot] = final_world;
            cache.SmoothMask |= static_cast<uint16_t>(1u << slots[i].slot);
        }

        *slots[i].dst = final_world;
        out.bSlotValid[slots[i].slot] = true;
        out.bHasAny = true;
    }

    if (wrote_backup_bank) {
        cache.BackupValid = 1;
    }
    // ZEN 0x49EF48..0x49EF4C: non-raw always STRB #1 → PrimaryValid after 15 slots.
    // Gating on wrote_primary_bank delayed 0.4/0.6 and primary fallback.
    if (!use_raw_bones) {
        cache.PrimaryValid = 1;
        (void)wrote_primary_bank;
    }

    // During ability resurrection UE may publish the new pawn/HP before the
    // replacement skeletal mesh has produced a valid pose. A finite zero local
    // transform then puts every joint at actor origin, which used to be treated
    // as a valid head and collapsed both ESP box and aim point to the feet.
    // Keep the target usable but fail over the head to the same +180 world-unit
    // anchor used by the ESP two-point box when no head bone exists.
    constexpr float kMinHeadHeight = 40.0f;
    constexpr float kMaxHeadHeight = 260.0f;
    constexpr float kMaxHeadPlanarOffset = 160.0f;
    const Vector3* head = out.GetBonePtr(0);
    const float head_dx = head ? head->x - actor_pos.x : 0.0f;
    const float head_dy = head ? head->y - actor_pos.y : 0.0f;
    const float head_dz = head ? head->z - actor_pos.z : 0.0f;
    const float head_planar_sq = head_dx * head_dx + head_dy * head_dy;
    const bool plausible_head =
        out.IsValid(0) && head != nullptr && head->IsFinite() &&
        head_dz >= kMinHeadHeight && head_dz <= kMaxHeadHeight &&
        head_planar_sq <= kMaxHeadPlanarOffset * kMaxHeadPlanarOffset;
    if (!plausible_head && actor_pos.IsFinite()) {
        out.Head = actor_pos;
        out.Head.z += 180.0f;
        out.bSlotValid[0] = true;
        out.bHasAny = true;
        // Do not let the synthetic recovery point become the next frame's
        // smoothing source. Fresh skeletal data must replace it immediately.
        cache.SmoothMask &= static_cast<uint16_t>(~1u);
    }

    return out.bHasAny;
}

void FDataReader::ReadBones(BaseRW* drv, uintptr_t actor, FCharacterData& out) {
    auto clear_bones = [&]() { out.BonePositions = {}; };
    if (!drv || !UE4::Offsets::Address::IsValid(actor)) {
        clear_bones();
        return;
    }

    uintptr_t mesh = out.MeshAddress;
    if (!IsValidPtr(mesh)) {
        mesh = drv->read<uintptr_t>(actor + UE4::Offsets::ACharacter::Mesh);
        if (IsValidPtr(mesh)) {
            out.MeshAddress = mesh;
        }
    }
    if (!IsValidPtr(mesh)) {
        clear_bones();
        return;
    }

    uintptr_t skel_mesh = 0;
    for (uintptr_t off : UE4::Offsets::USkeletalMesh::SkelMeshOffsets) {
        uintptr_t ptr = drv->read<uintptr_t>(mesh + off);
        if (IsValidPtr(ptr)) { skel_mesh = ptr; break; }
    }
    if (!IsValidPtr(skel_mesh)) {
        clear_bones();
        return;
    }

    // ZEN 0x580 bank is actor-keyed (0x49E6CC..0x49E7A0 hit reuses banks).
    // Do NOT ClearBoneWorldCache on skel pointer churn — that wiped +0x4C8
    // smooth / primary and produced one-frame cold skeletons (box size flash).
    // Only refresh bone-index key; drop this frame's points until rebuild.
    if (out.CachedBoneKey != skel_mesh) {
        out.CachedBoneKey = skel_mesh;
        clear_bones();
    }

    FBoneData bd = BoneResolver::ResolveBones(drv, mesh);
    if (bd.bValid) {
        FBonePositions next_bones{};
        if (BuildBonePositions(drv, mesh, bd, next_bones, out.BoneCache,
                               actor, out.Position)) {
            out.BonePositions = next_bones;
        } else {
            clear_bones();
        }
    } else {
        clear_bones();
    }
}
