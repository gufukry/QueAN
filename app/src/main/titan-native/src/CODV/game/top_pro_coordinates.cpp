#include "top_pro_coordinates.h"
#include "top_pro_diagnostics.h"

#include <algorithm>

// This translation unit requires -fno-fast-math -ffp-contract=off. Keep calls
// into the recovered floating-point implementation out of ordinary reader TUs.
namespace codv::top_pro {
namespace {
namespace Acquisition = coordinate_recovery::acquisition;

// Runtime GetBoneTransform (1.25.0, RVA 0x89E7AC8) selects one of two
// component-space arrays. FlipEditableSpaceBases (0x89D9250) publishes the
// read bank at +0x5C4 and increments +0x5C8; the revision detects index ABA.
constexpr Acquisition::Address kBoneReadStateOffset = 0x5C4;
constexpr Acquisition::Address kBoneArrayHeaderStride = 0x10;
struct ActiveMeshDescriptor : Acquisition::MeshDescriptor {
    std::int32_t read_index = -1;
    std::uint32_t revision = 0;
    bool state_read = false;
};

ActiveMeshDescriptor InspectActiveMesh(const Acquisition::MemoryReader& memory,
                                       Acquisition::Address mesh) {
    ActiveMeshDescriptor result;
    result.mesh = Acquisition::normalize_pointer(mesh);
    result.pointer_valid = Acquisition::valid_pointer(result.mesh);
    if (!result.pointer_valid) return result;
    std::array<std::uint8_t, 8> state{};
    if (!Acquisition::detail::read(memory, result.mesh + kBoneReadStateOffset,
                                   state.data(), state.size())) return result;
    result.state_read = true;
    result.read_index = Acquisition::detail::load_i32_le(state.data());
    result.revision = Acquisition::detail::load_u32_le(state.data() + 4);
    if (result.read_index < 0 || result.read_index > 1) return result;
    std::array<std::uint8_t, 16> header{};
    if (!Acquisition::detail::read(memory,
            result.mesh + Acquisition::kBoneArrayOffset +
                kBoneArrayHeaderStride * static_cast<Acquisition::Address>(result.read_index),
            header.data(), header.size())) return result;
    result.bone_data = Acquisition::normalize_pointer(Acquisition::detail::load_u64_le(header.data()));
    result.count = Acquisition::detail::load_i32_le(header.data() + 8);
    result.capacity = Acquisition::detail::load_i32_le(header.data() + 12);
    result.bones_valid = Acquisition::valid_pointer(result.bone_data) &&
        result.count >= 75 && result.count <= 1024 &&
        result.capacity >= result.count && result.capacity <= 2048;
    return result;
}

Acquisition::Address SelectActiveMesh(const Acquisition::MemoryReader& memory,
                                     Acquisition::MeshSelectionCache& cache,
                                     Acquisition::Address actor, std::int64_t now_ns) {
    // Preserve the existing selection order/121 ms hysteresis, but validate
    // the published read bank instead of always checking inactive bank zero.
    std::array<ActiveMeshDescriptor, 3> candidates{};
    Acquisition::Address first_pointer = 0, first_good = 0;
    for (std::size_t i = 0; i < Acquisition::kMeshOffsets.size(); ++i) {
        Acquisition::Address pointer = 0;
        if (!Acquisition::detail::read_address(memory, actor + Acquisition::kMeshOffsets[i], pointer) ||
            !Acquisition::valid_pointer(pointer)) continue;
        candidates[i] = InspectActiveMesh(memory, pointer);
        if (!first_pointer && candidates[i].pointer_valid) first_pointer = pointer;
        if (!first_good && candidates[i].bones_valid) first_good = pointer;
    }
    auto& entry = cache.entries[actor];
    bool present = false, good = false;
    for (const auto& candidate : candidates) {
        if (entry.selected_mesh && candidate.mesh == entry.selected_mesh && candidate.pointer_valid) {
            present = true;
            good = candidate.bones_valid;
            break;
        }
    }
    if (good) {
        entry.last_good_nanoseconds = now_ns;
        entry.has_good_timestamp = true;
    }
    const bool hold = entry.has_good_timestamp &&
        Acquisition::detail::signed_wrapping_delta(now_ns, entry.last_good_nanoseconds) <
            Acquisition::kMeshHoldNanoseconds;
    if (!present) {
        entry.selected_mesh = first_good ? first_good : first_pointer;
        entry.has_good_timestamp = first_good != 0;
        if (first_good) entry.last_good_nanoseconds = now_ns;
    } else if (!good && !hold && first_good) {
        entry.selected_mesh = first_good;
        entry.has_good_timestamp = true;
        entry.last_good_nanoseconds = now_ns;
    }
    const auto result = entry.selected_mesh;
    if ((result | first_pointer) == 0) cache.entries.erase(actor);
    return result;
}

bool SameContext(const Context& left, const Context& right) {
    return left.pid == right.pid && left.process_start == right.process_start &&
           left.module_base == right.module_base && left.world == right.world &&
           left.self_actor == right.self_actor;
}

bool SameIdentity(const ActorIdentity& left, const ActorIdentity& right) {
    return left.class_address == right.class_address &&
           left.health_component == right.health_component;
}

bool ValidContext(const Context& context) {
    return context.pid > 0 &&
           coordinate_recovery::acquisition::valid_pointer(context.module_base) &&
           coordinate_recovery::acquisition::valid_pointer(context.world) &&
           coordinate_recovery::acquisition::valid_pointer(context.self_actor);
}

bool ValidMapping(const BoneMapping& mapping,
                  const Acquisition::MeshDescriptor& descriptor) {
    if (!mapping.valid || !Acquisition::valid_pointer(mapping.skeletal_mesh) ||
        mapping.asset_name_index == 0) return false;
    for (std::size_t i = 0; i < mapping.indices.size(); ++i) {
        const auto index = mapping.indices[i];
        if (index < 0 || index >= 1024 ||
            (descriptor.bones_valid && index >= descriptor.count)) return false;
        for (std::size_t j = 0; j < i; ++j) {
            if (mapping.indices[j] == index) return false;
        }
    }
    return true;
}

bool ExceedsMovementBound(const coordinate_recovery::Vec3& position,
                          const coordinate_recovery::Vec3& previous, float age) {
    if (!(age > 0.0f && age <= 1.0f)) return false;
    const float moved = std::hypot(position.x - previous.x, position.y - previous.y);
    // Match the reference filter's movement bound exactly, including rounding.
    return moved * 0.01f > std::fma(age, 12.0f, 0.35f);
}

bool SameMapping(const BoneMapping& left, const BoneMapping& right) {
    return left.skeletal_mesh == right.skeletal_mesh &&
           left.asset_name_index == right.asset_name_index &&
           left.indices == right.indices;
}

bool IsUnsetPosition(const coordinate_recovery::Vec3& position) {
    return position.x == 0.0f && position.y == 0.0f && position.z == 0.0f;
}

// Inputs which participate in the game's common coordinate shift. Neither a
// valid-looking primary position nor fresh bones alone form a usable epoch.
struct RawPoseInputs {
    std::array<Acquisition::Address, 3> actor_meshes{};
    Acquisition::Address primary_component = 0;
    std::array<std::uint8_t, 8> master_pose{};
    std::uint32_t rep_tick = 0;
    coordinate_recovery::Vec3 rep{};
    coordinate_recovery::Vec3 primary{};
    coordinate_recovery::Vec3 root{};
    Acquisition::Transform40 component{};
};
struct BoneReadDiagnostic {
    coordinate_recovery::Vec3 component{}, head{}, raw_rep{}, primary{}, mask_root{}, recovered_center{};
    bool component_read = false;
    bool head_read = false;
    std::uint32_t rep_tick = 0;
    unsigned attempts = 0;
    bool index_changed = false, header_changed = false, revision_changed = false;
    bool component_changed = false;
    const char* detail = "descriptor_invalid";
};

template <typename T>
bool SameBits(const T& left, const T& right) {
    return std::memcmp(&left, &right, sizeof(T)) == 0;
}

bool ReadPoseInputs(const Acquisition::MemoryReader& memory, Acquisition::Address actor,
                    const ActiveMeshDescriptor& descriptor, RawPoseInputs& raw,
                    BoneReadDiagnostic& diagnostic) {
    bool found_mesh = false;
    diagnostic.detail = "actor_mesh_read_failed";
    for (std::size_t i = 0; i < raw.actor_meshes.size(); ++i) {
        if (!Acquisition::detail::read_address(memory, actor + Acquisition::kMeshOffsets[i],
                                               raw.actor_meshes[i])) return false;
        found_mesh |= raw.actor_meshes[i] == descriptor.mesh;
    }
    diagnostic.detail = "actor_mesh_detached";
    if (!found_mesh) return false;
    diagnostic.detail = "primary_read_failed";
    if (!Acquisition::detail::read_address(memory, actor + Acquisition::kPrimaryComponentOffset,
                                           raw.primary_component) ||
        !Acquisition::valid_pointer(raw.primary_component) ||
        !Acquisition::detail::read_vec3(memory, raw.primary_component + Acquisition::kPrimaryPositionOffset,
                                        raw.primary)) return false;
    diagnostic.primary = raw.primary;
    diagnostic.detail = "rep_read_failed";
    std::array<std::uint8_t, 4> rep_tick{};
    if (!Acquisition::detail::read_vec3(memory, actor + 0xA8, raw.rep) ||
        !Acquisition::detail::read(memory, actor + 0xCC, rep_tick.data(), rep_tick.size())) return false;
    raw.rep_tick = Acquisition::detail::load_u32_le(rep_tick.data());
    diagnostic.rep_tick = raw.rep_tick;
    diagnostic.raw_rep = raw.rep;
    diagnostic.detail = "master_pose_read_failed";
    if (!Acquisition::detail::read(memory, descriptor.mesh + 0x558,
                                   raw.master_pose.data(), raw.master_pose.size())) return false;
    const auto master_index = Acquisition::detail::load_i32_le(raw.master_pose.data());
    const auto master_serial = Acquisition::detail::load_i32_le(raw.master_pose.data() + 4);
    diagnostic.detail = "master_pose_unsupported";
    // Invalid weak references have no parent pose. Do not guess the mapping of
    // a potentially valid parent: that path requires its own weak-object lookup.
    if (master_index != -1 && master_serial != 0) return false;
    diagnostic.detail = "component_read_failed";
    if (!Acquisition::read_transform(memory, descriptor.mesh + Acquisition::kMeshTransformOffset,
                                    raw.component)) return false;
    diagnostic.component = raw.component.translation;
    diagnostic.component_read = true;
    diagnostic.detail = "mask_root_read_failed";
    if (!Acquisition::detail::read_vec3(memory, descriptor.bone_data + 0x10, raw.root)) return false;
    diagnostic.mask_root = raw.root;
    diagnostic.detail = "raw_nonfinite";
    if (!Acquisition::detail::finite(raw.primary) || !Acquisition::detail::finite(raw.rep) ||
        !Acquisition::detail::finite(raw.root) ||
        !Acquisition::valid_component_transform(raw.component)) return false;
    return true;
}

bool ReadStableCorrectedPose(const Acquisition::MemoryReader& memory, Acquisition::Address actor,
                             ActiveMeshDescriptor& descriptor, const BoneMapping& mapping,
                             coordinate_recovery::Vec3& center, coordinate_recovery::Bones& output,
                             coordinate_recovery::Vec3& component_origin,
                             BoneReadDiagnostic& diagnostic) {
    center = Acquisition::invalid_position();
    output.fill({});
    component_origin = {};
    bool index_changed = false, header_changed = false;
    bool revision_changed = false, component_changed = false;
    for (unsigned attempt = 0; attempt < 2; ++attempt) {
        if (attempt != 0) descriptor = InspectActiveMesh(memory, descriptor.mesh);
        diagnostic = {};
        diagnostic.attempts = attempt + 1;
        diagnostic.index_changed = index_changed;
        diagnostic.header_changed = header_changed;
        diagnostic.revision_changed = revision_changed;
        diagnostic.component_changed = component_changed;
        if (!descriptor.bones_valid || !ValidMapping(mapping, descriptor)) return false;
        RawPoseInputs before{}, after{};
        if (!ReadPoseInputs(memory, actor, descriptor, before, diagnostic)) continue;
        // One contiguous read reduces the interval in which an in-place
        // common shift could split the root and semantic bones. The state
        // counter is a publication counter, not a seqlock; root is checked too.
        const auto max_index = *std::max_element(mapping.indices.begin(), mapping.indices.end());
        const auto span = Acquisition::kBoneStride * static_cast<std::size_t>(max_index) +
            Acquisition::kTransformReadSize;
        std::array<std::uint8_t, kMaximumPoseReadSize> bone_bytes;
        diagnostic.detail = "bone_read_failed";
        if (!Acquisition::detail::read(memory, descriptor.bone_data, bone_bytes.data(), span)) continue;
        const auto buffered_root = Acquisition::detail::load_vec3_le(bone_bytes.data() + 0x10);
        diagnostic.detail = "mask_root_changed";
        if (!SameBits(before.root, buffered_root)) continue;
        coordinate_recovery::Bones local_bones{};
        bool bones_read = true;
        for (std::size_t i = 0; i < mapping.indices.size(); ++i) {
            local_bones[i] = Acquisition::detail::load_vec3_le(bone_bytes.data() +
                Acquisition::kBoneStride * static_cast<std::size_t>(mapping.indices[i]) + 0x10);
            diagnostic.detail = "bone_local_nonfinite";
            if (!Acquisition::detail::finite(local_bones[i])) { bones_read = false; break; }
        }
        if (!bones_read) continue;
        BoneReadDiagnostic after_diagnostic;
        if (!ReadPoseInputs(memory, actor, descriptor, after, after_diagnostic)) {
            diagnostic.detail = after_diagnostic.detail;
            continue;
        }
        const auto after_descriptor = InspectActiveMesh(memory, descriptor.mesh);
        const bool this_index_changed = descriptor.read_index != after_descriptor.read_index;
        const bool this_header_changed = descriptor.bone_data != after_descriptor.bone_data ||
            descriptor.count != after_descriptor.count || descriptor.capacity != after_descriptor.capacity ||
            descriptor.bones_valid != after_descriptor.bones_valid;
        const bool this_revision_changed = descriptor.revision != after_descriptor.revision;
        const bool this_component_changed = !SameBits(before.component, after.component);
        index_changed |= this_index_changed;
        header_changed |= this_header_changed;
        revision_changed |= this_revision_changed;
        component_changed |= this_component_changed;
        diagnostic.index_changed = index_changed;
        diagnostic.header_changed = header_changed;
        diagnostic.revision_changed = revision_changed;
        diagnostic.component_changed = component_changed;
        const char* changed = !after_descriptor.state_read ? "state_recheck_failed" :
            this_index_changed ? "index_changed" : this_header_changed ? "header_changed" :
            this_revision_changed ? "revision_changed" :
            !SameBits(before.actor_meshes, after.actor_meshes) ? "actor_mesh_changed" :
            before.primary_component != after.primary_component ? "primary_pointer_changed" :
            !SameBits(before.master_pose, after.master_pose) ? "master_pose_changed" :
            before.rep_tick != after.rep_tick ? "rep_tick_changed" :
            !SameBits(before.rep, after.rep) ? "rep_changed" :
            !SameBits(before.primary, after.primary) ? "primary_changed" :
            !SameBits(before.root, after.root) ? "mask_root_changed" :
            this_component_changed ? "component_changed" : nullptr;
        if (changed) { diagnostic.detail = changed; continue; }

        const auto recovered_center = coordinate_recovery::subtract(before.rep, before.root);
        const auto recovered_origin = coordinate_recovery::add(recovered_center,
            coordinate_recovery::subtract(before.component.translation, before.primary));
        diagnostic.recovered_center = recovered_center;
        // Newly created/reused actors can publish a complete pose around the
        // zero initialization value before their first world location arrives.
        diagnostic.detail = "recovered_position_unset";
        if (IsUnsetPosition(recovered_center)) return false;
        diagnostic.detail = "recovered_position_invalid";
        if (!coordinate_recovery::valid_position(recovered_center) ||
            !coordinate_recovery::valid_position(recovered_origin)) return false;
        auto corrected_transform = before.component;
        corrected_transform.translation = recovered_origin;
        coordinate_recovery::Bones corrected{};
        for (std::size_t i = 0; i < corrected.size(); ++i) {
            corrected[i] = Acquisition::transform_bone_translation(corrected_transform,
                coordinate_recovery::subtract(local_bones[i], before.root));
            if (!Acquisition::detail::finite(corrected[i])) {
                diagnostic.detail = "bone_world_nonfinite";
                return false;
            }
        }
        diagnostic.head = corrected[0];
        diagnostic.head_read = true;
        diagnostic.detail = "geometry_rejected";
        if (coordinate_recovery::bones_are_suspicious(corrected, recovered_center)) return false;
        // Publish all outputs together only after every input passed the same
        // epoch check. Failure enters history with BOTH freshness flags clear.
        center = recovered_center;
        component_origin = recovered_origin;
        output = corrected;
        diagnostic.detail = "ok";
        return true;
    }
    return false;
}
} // namespace

bool ReadFreshAnchor(const Acquisition::MemoryReader& memory, std::uint64_t actor,
                     coordinate_recovery::Vec3& position, std::uint64_t& mesh) {
    position = {};
    mesh = 0;
    if (!memory || !Acquisition::valid_pointer(actor)) return false;
    Acquisition::MeshSelectionCache temporary;
    const auto selected = SelectActiveMesh(memory, temporary, actor, 0);
    for (unsigned attempt = 0; attempt < 2; ++attempt) {
        const auto descriptor = InspectActiveMesh(memory, selected);
        if (!descriptor.bones_valid) return false;
        RawPoseInputs before{}, after{};
        BoneReadDiagnostic diagnostic;
        if (!ReadPoseInputs(memory, actor, descriptor, before, diagnostic) ||
            !ReadPoseInputs(memory, actor, descriptor, after, diagnostic)) continue;
        const auto ending = InspectActiveMesh(memory, selected);
        if (!ending.bones_valid || descriptor.read_index != ending.read_index ||
            descriptor.revision != ending.revision || descriptor.bone_data != ending.bone_data ||
            descriptor.count != ending.count || descriptor.capacity != ending.capacity ||
            !SameBits(before.actor_meshes, after.actor_meshes) ||
            before.primary_component != after.primary_component ||
            !SameBits(before.master_pose, after.master_pose) || before.rep_tick != after.rep_tick ||
            !SameBits(before.rep, after.rep) || !SameBits(before.primary, after.primary) ||
            !SameBits(before.root, after.root) || !SameBits(before.component, after.component)) continue;
        const auto center = coordinate_recovery::subtract(before.rep, before.root);
        const auto origin = coordinate_recovery::add(center,
            coordinate_recovery::subtract(before.component.translation, before.primary));
        if (IsUnsetPosition(center) || !coordinate_recovery::valid_position(center) ||
            !coordinate_recovery::valid_position(origin)) return false;
        position = origin;
        mesh = selected;
        return true;
    }
    return false;
}

bool Sample::usable() const {
    if (entity.position_valid != 1 || entity.bones_valid != 1 ||
        !coordinate_recovery::valid_position(entity.position) ||
        !render_position_valid ||
        !coordinate_recovery::valid_position(render_position)) {
        return false;
    }
    for (const auto& bone : entity.bones) {
        if (!coordinate_recovery::finite_binary32(bone.x) ||
            !coordinate_recovery::finite_binary32(bone.y) ||
            !coordinate_recovery::finite_binary32(bone.z)) {
            return false;
        }
    }
    // Upstream's cold-cache rejection can leave both validity bytes set.
    // Publication must recheck the final geometry after any history recovery.
    return !coordinate_recovery::bones_are_suspicious(entity.bones, entity.position);
}

void CoordinateProvider::Reset() {
    coordinate_cache_.clear();
    mesh_cache_.clear();
    identities_.clear();
    bone_bindings_.clear();
    samples_.clear();
    context_ = {};
    has_context_ = false;
    memory_ = {};
    resolve_bones_ = {};
    now_ns_ = 0;
    local_position_ = {};
    local_position_valid_ = 0;
    rejected_ = {};
}

void CoordinateProvider::Forget(std::uint64_t actor) {
    coordinate_cache_.erase(actor);
    mesh_cache_.erase(actor);
    identities_.erase(actor);
    bone_bindings_.erase(actor);
    samples_.erase(actor);
}

void CoordinateProvider::BeginFrame(
    const Context& context,
    const coordinate_recovery::acquisition::MemoryReader& memory,
    std::int64_t now_ns,
    const BoneMappingResolver& resolve_bones) {
    if (!ValidContext(context) || !memory || !resolve_bones) {
        if (has_context_) {
            render_diagnostics::Record(0, "coordinate_context", "unavailable",
                "pid=%d world=0x%llx self=0x%llx",
                context.pid, static_cast<unsigned long long>(context.world),
                static_cast<unsigned long long>(context.self_actor));
        }
        Reset();
        return;
    }
    if (!has_context_ || !SameContext(context_, context)) {
        render_diagnostics::Record(0, "coordinate_context", has_context_ ? "changed" : "ready",
            "pid=%d world=0x%llx self=0x%llx previousWorld=0x%llx previousSelf=0x%llx",
            context.pid, static_cast<unsigned long long>(context.world),
            static_cast<unsigned long long>(context.self_actor),
            static_cast<unsigned long long>(context_.world),
            static_cast<unsigned long long>(context_.self_actor));
        Reset();
    } else {
        // samples_ is the set visited in the completed frame. An actor absent
        // for that entire frame cannot recover from an older incarnation later.
        for (auto entry = identities_.begin(); entry != identities_.end();) {
            if (samples_.find(entry->first) == samples_.end()) {
                coordinate_cache_.erase(entry->first);
                mesh_cache_.erase(entry->first);
                bone_bindings_.erase(entry->first);
                entry = identities_.erase(entry);
            } else {
                ++entry;
            }
        }
    }
    samples_.clear();
    context_ = context;
    has_context_ = true;
    memory_ = memory;
    resolve_bones_ = resolve_bones;
    now_ns_ = now_ns;
    local_position_ = {};
    local_position_valid_ = 0;
    if (context_.self_actor != 0) {
        local_position_valid_ =
            coordinate_recovery::acquisition::read_position_with_fallback(
                memory_, context_.self_actor, local_position_) ? 1 : 0;
    }
}

const Sample& CoordinateProvider::Read(std::uint64_t actor, ActorIdentity identity) {
    if (!has_context_ || actor == 0 || actor == context_.self_actor) {
        rejected_ = {};
        rejected_.entity.id = actor;
        return rejected_;
    }
    const auto existing_identity = identities_.find(actor);
    if (existing_identity != identities_.end() &&
        !SameIdentity(existing_identity->second, identity)) {
        // A changed lifetime must not reuse even this frame's memoized result.
        Forget(actor);
    }
    identities_[actor] = identity;

    Sample sample;
    sample.entity.id = actor;
    sample.entity.active_tag = 1;
    sample.mesh = SelectActiveMesh(memory_, mesh_cache_, actor, now_ns_);
    sample.bone_mapping = resolve_bones_(sample.mesh);
    auto descriptor = InspectActiveMesh(memory_, sample.mesh);
    if (!ValidMapping(sample.bone_mapping, descriptor)) {
        const auto previous = coordinate_cache_.find(actor);
        const float cache_age_ms = previous != coordinate_cache_.end() &&
            previous->second.initialized == 1 ?
            coordinate_recovery::elapsed_seconds(now_ns_, previous->second.timestamp_ns) *
                1000.0f : -1.0f;
        render_diagnostics::Record(actor, "acquisition", "mapping_bad",
            "mesh=0x%llx meshValid=%d bonesValid=%d boneData=0x%llx boneCount=%d readIndex=%d revision=%u "
            "mappingValid=%d skeletalMesh=0x%llx assetIndex=%u cacheAgeMs=%.3f sample=unusable",
            static_cast<unsigned long long>(sample.mesh), descriptor.pointer_valid,
            descriptor.bones_valid, static_cast<unsigned long long>(descriptor.bone_data),
            descriptor.count, descriptor.read_index, descriptor.revision, sample.bone_mapping.valid,
            static_cast<unsigned long long>(sample.bone_mapping.skeletal_mesh),
            sample.bone_mapping.asset_name_index, cache_age_ms);
        // Unknown identity or invalid semantic slots must not recover bones
        // from a possibly different rig, or fall back to the fixed table.
        coordinate_cache_.erase(actor);
        bone_bindings_.erase(actor);
        samples_.erase(actor);
        sample.entity.position = Acquisition::invalid_position();
        return samples_.emplace(actor, sample).first->second;
    }
    const auto binding = bone_bindings_.find(actor);
    if (binding == bone_bindings_.end() || binding->second.mesh != sample.mesh ||
        !SameMapping(binding->second.mapping, sample.bone_mapping)) {
        coordinate_cache_.erase(actor);
        samples_.erase(actor);
        bone_bindings_[actor] = {sample.mesh, sample.bone_mapping};
    }
    // Resolve identity before memoization: an actor may change its asset even
    // within a frame while retaining its class and health component.
    const auto existing_sample = samples_.find(actor);
    if (existing_sample != samples_.end()) return existing_sample->second;
    coordinate_recovery::Vec3 component_origin{};
    BoneReadDiagnostic bone_diagnostic;
    bool fresh_bones = ReadStableCorrectedPose(
        memory_, actor, descriptor, sample.bone_mapping, sample.entity.position,
        sample.entity.bones, component_origin, bone_diagnostic);
    if (fresh_bones) {
        const auto after_mapping = resolve_bones_(sample.mesh);
        if (!ValidMapping(after_mapping, descriptor) || !SameMapping(sample.bone_mapping, after_mapping)) {
            coordinate_cache_.erase(actor);
            bone_bindings_.erase(actor);
            sample.entity.position = Acquisition::invalid_position();
            sample.entity.bones.fill({});
            component_origin = {};
            fresh_bones = false;
            bone_diagnostic.detail = "mapping_changed";
        } else {
            auto& bound = bone_bindings_.at(actor);
            if (bound.rep_tick_valid && bone_diagnostic.rep_tick < bound.rep_tick) {
                render_diagnostics::Record(actor, "coordinate_epoch", "rep_tick_rollback",
                    "previous=%u current=%u", bound.rep_tick, bone_diagnostic.rep_tick);
                coordinate_cache_.erase(actor);
                bound.origin_valid = false;
                bound.pending_jump_valid = false;
            }
            bound.rep_tick = bone_diagnostic.rep_tick;
            bound.rep_tick_valid = true;
        }
    }
    if (!fresh_bones) {
        // A respawn can roll RepMovement back before its first complete pose
        // becomes readable. Confirm the new counter independently so history
        // from the preceding lifetime cannot be shown during that interval.
        const auto bound = bone_bindings_.find(actor);
        if (bound != bone_bindings_.end()) bound->second.pending_jump_valid = false;
        if (bound != bone_bindings_.end() && bound->second.rep_tick_valid) {
            std::array<std::uint8_t, 4> first{}, second{};
            if (Acquisition::detail::read(memory_, actor + 0xCC, first.data(), first.size()) &&
                Acquisition::detail::read(memory_, actor + 0xCC, second.data(), second.size()) &&
                first == second) {
                const auto tick = Acquisition::detail::load_u32_le(first.data());
                if (tick < bound->second.rep_tick) {
                    coordinate_cache_.erase(actor);
                    bound->second.origin_valid = false;
                    bound->second.rep_tick = tick;
                    bone_diagnostic.detail = "rep_tick_rollback_incomplete";
                }
            }
        }
    }
    sample.entity.position_valid = fresh_bones ? 1 : 0;
    sample.entity.bones_valid = fresh_bones ? 1 : 0;
    if (std::strcmp(bone_diagnostic.detail, "master_pose_unsupported") == 0 ||
        std::strcmp(bone_diagnostic.detail, "recovered_position_unset") == 0 ||
        std::strcmp(bone_diagnostic.detail, "master_pose_changed") == 0 ||
        std::strcmp(bone_diagnostic.detail, "actor_mesh_changed") == 0 ||
        std::strcmp(bone_diagnostic.detail, "actor_mesh_detached") == 0) {
        coordinate_cache_.erase(actor);
    }
    const auto acquired_bones = sample.entity.bones;
    const auto acquired_position = sample.entity.position;
    const bool acquired_position_valid = sample.entity.position_valid == 1 &&
        coordinate_recovery::valid_position(acquired_position);
    const bool acquired_geometry_valid = fresh_bones && acquired_position_valid &&
        !coordinate_recovery::bones_are_suspicious(acquired_bones, acquired_position);
    const auto previous = coordinate_cache_.find(actor);
    const float previous_age_ms = previous != coordinate_cache_.end() &&
        previous->second.initialized == 1 ?
        coordinate_recovery::elapsed_seconds(now_ns_, previous->second.timestamp_ns) *
            1000.0f : -1.0f;
    render_diagnostics::Record(actor, "acquisition", fresh_bones ? "accepted_fresh" : "recovery_rejected",
        "mesh=0x%llx readIndex=%d boneData=0x%llx revision=%u repTick=%u attempts=%u detail=%s "
        "index_changed=%d header_changed=%d revision_changed=%d component_changed=%d cacheAgeMs=%.3f",
        static_cast<unsigned long long>(sample.mesh), descriptor.read_index,
        static_cast<unsigned long long>(descriptor.bone_data), descriptor.revision, bone_diagnostic.rep_tick,
        bone_diagnostic.attempts, bone_diagnostic.detail, bone_diagnostic.index_changed,
        bone_diagnostic.header_changed, bone_diagnostic.revision_changed,
        bone_diagnostic.component_changed, previous_age_ms);
    render_diagnostics::Record(actor, "coordinate_shift", fresh_bones ? "recovered" : bone_diagnostic.detail,
        "rawRep=(%.3f,%.3f,%.3f) primary=(%.3f,%.3f,%.3f) maskRoot=(%.3f,%.3f,%.3f) "
        "component=(%.3f,%.3f,%.3f) recoveredCenter=(%.3f,%.3f,%.3f) origin=(%.3f,%.3f,%.3f)",
        bone_diagnostic.raw_rep.x, bone_diagnostic.raw_rep.y, bone_diagnostic.raw_rep.z,
        bone_diagnostic.primary.x, bone_diagnostic.primary.y, bone_diagnostic.primary.z,
        bone_diagnostic.mask_root.x, bone_diagnostic.mask_root.y, bone_diagnostic.mask_root.z,
        bone_diagnostic.component.x, bone_diagnostic.component.y, bone_diagnostic.component.z,
        bone_diagnostic.recovered_center.x, bone_diagnostic.recovered_center.y, bone_diagnostic.recovered_center.z,
        component_origin.x, component_origin.y, component_origin.z);

    if (acquired_geometry_valid) {
        auto& bound = bone_bindings_.at(actor);
        const bool speed_jump = previous != coordinate_cache_.end() &&
            previous->second.initialized == 1 &&
            ExceedsMovementBound(acquired_position, previous->second.position,
                coordinate_recovery::elapsed_seconds(now_ns_, previous->second.timestamp_ns));
        if (speed_jump) {
            const float pending_age = bound.pending_jump_valid ?
                coordinate_recovery::elapsed_seconds(now_ns_, bound.pending_jump_timestamp_ns) : -1.0f;
            if (bound.pending_jump_valid && pending_age > 0.0f && pending_age <= 0.12f &&
                !ExceedsMovementBound(acquired_position, bound.pending_jump_position, pending_age)) {
                // Two consecutive, complete corrected acquisitions agree at
                // the new location. Drop only the old movement epoch; normal
                // geometry/filter checks still decide the new publication.
                coordinate_cache_.erase(actor);
                bound.origin_valid = false;
                bound.pending_jump_valid = false;
                render_diagnostics::Record(actor, "coordinate_epoch", "jump_reacquired",
                    "confirmationAgeMs=%.3f oldCacheAgeMs=%.3f", pending_age * 1000.0f, previous_age_ms);
            } else {
                // An isolated jump can only use the original short history.
                // Updating this candidate never updates the accepted cache age.
                bound.pending_jump_position = acquired_position;
                bound.pending_jump_timestamp_ns = now_ns_;
                bound.pending_jump_valid = true;
                render_diagnostics::Record(actor, "coordinate_epoch", "jump_pending",
                    "oldCacheAgeMs=%.3f center=(%.3f,%.3f,%.3f)", previous_age_ms,
                    acquired_position.x, acquired_position.y, acquired_position.z);
            }
        } else {
            bound.pending_jump_valid = false;
        }
    }

    // Read failures are inputs to recovery, not reasons to skip it. The scalar
    // remains zero: its unproven business meaning does not affect coordinates.
    coordinate_recovery::filter_coordinates(
        coordinate_cache_, 1, &sample.entity, 1, context_.self_actor,
        local_position_, local_position_valid_, now_ns_);

    const auto accepted = coordinate_cache_.find(actor);
    bool accepted_fresh = false;
    float cache_age_ms = -1.0f;
    if (accepted != coordinate_cache_.end() && accepted->second.initialized == 1) {
        auto& origin = bone_bindings_.at(actor);
        const auto& cached = accepted->second;
        cache_age_ms = coordinate_recovery::elapsed_seconds(now_ns_, cached.timestamp_ns) *
            1000.0f;
        // A rejected atomic pose can only reuse a complete previous pose.
        // Keep its origin associated with exactly that cached center.
        // Timestamp equality alone is insufficient if two frames share a
        // clock value: rejected raw bones must never replace the saved origin.
        const bool center_accepted = !acquired_position_valid ||
            (acquired_position.x == cached.position.x &&
             acquired_position.y == cached.position.y &&
             acquired_position.z == cached.position.z);
        accepted_fresh = fresh_bones && center_accepted &&
            cached.timestamp_ns == now_ns_ &&
            !coordinate_recovery::bones_are_suspicious(acquired_bones, cached.position);
        if (accepted_fresh) {
            origin.origin_offset = coordinate_recovery::subtract(component_origin, cached.position);
            origin.origin_timestamp_ns = cached.timestamp_ns;
            origin.origin_valid = Acquisition::detail::finite(origin.origin_offset);
        }
        if (origin.origin_valid && origin.origin_timestamp_ns == cached.timestamp_ns &&
            coordinate_recovery::elapsed_seconds(now_ns_, cached.timestamp_ns) <= 0.12f &&
            sample.entity.position_valid == 1 && sample.entity.bones_valid == 1) {
            sample.render_position = accepted_fresh ? component_origin :
                coordinate_recovery::add(sample.entity.position, origin.origin_offset);
            sample.render_position_valid = coordinate_recovery::valid_position(sample.render_position);
            sample.render_position_from_history = !accepted_fresh;
        }
    }
    const bool sample_usable = sample.usable();
    if (!sample_usable) {
        // The reference filter may set position_valid on a cold sentinel.
        // Publish failure consistently and never expose residual partial bones.
        sample.entity.position_valid = 0;
        sample.entity.bones_valid = 0;
        sample.entity.bones.fill({});
        sample.render_position = {};
        sample.render_position_valid = false;
        sample.render_position_from_history = false;
    }
    const char* sample_reason = sample_usable ?
        (accepted_fresh ? "accepted_fresh" : "accepted_history") :
        cache_age_ms > 120.0f ? "cache_expired" :
        !acquired_position_valid ? "center_invalid" :
        !fresh_bones ? "bones_read_failed" :
        !acquired_geometry_valid ? "geometry_rejected" : "sample_rejected";
    render_diagnostics::Record(actor, "sample", sample_reason,
        "mesh=0x%llx acquiredCenter=(%.3f,%.3f,%.3f) component=(%.3f,%.3f,%.3f) "
        "head=(%.3f,%.3f,%.3f) filtered=(%.3f,%.3f,%.3f) render=(%.3f,%.3f,%.3f) "
        "positionValid=%u bonesValid=%u renderValid=%d sample=%s history=%d cacheAgeMs=%.3f",
        static_cast<unsigned long long>(sample.mesh),
        acquired_position.x, acquired_position.y, acquired_position.z,
        bone_diagnostic.component.x, bone_diagnostic.component.y, bone_diagnostic.component.z,
        bone_diagnostic.head.x, bone_diagnostic.head.y, bone_diagnostic.head.z,
        sample.entity.position.x, sample.entity.position.y, sample.entity.position.z,
        sample.render_position.x, sample.render_position.y, sample.render_position.z,
        static_cast<unsigned>(sample.entity.position_valid),
        static_cast<unsigned>(sample.entity.bones_valid), sample.render_position_valid,
        sample_usable ? "usable" : "unusable", sample.render_position_from_history,
        cache_age_ms);
    return samples_.emplace(actor, sample).first->second;
}

} // namespace codv::top_pro
