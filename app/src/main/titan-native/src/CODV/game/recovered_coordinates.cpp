#include "recovered_coordinates.h"

// This translation unit requires -fno-fast-math -ffp-contract=off. Keep calls
// into the recovered floating-point implementation out of ordinary reader TUs.
namespace codv::recovered {
namespace {
namespace Acquisition = ::coordinate_recovery::acquisition;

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
           ::coordinate_recovery::acquisition::valid_pointer(context.module_base) &&
           ::coordinate_recovery::acquisition::valid_pointer(context.world) &&
           ::coordinate_recovery::acquisition::valid_pointer(context.self_actor);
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

bool SameMapping(const BoneMapping& left, const BoneMapping& right) {
    return left.skeletal_mesh == right.skeletal_mesh &&
           left.asset_name_index == right.asset_name_index &&
           left.indices == right.indices;
}

bool ReadMappedBones(const Acquisition::MemoryReader& memory,
                     const Acquisition::MeshDescriptor& descriptor,
                     const BoneMapping& mapping,
                     ::coordinate_recovery::Bones& output,
                     ::coordinate_recovery::Vec3& component_origin) {
    output.fill({});
    component_origin = {};
    if (!descriptor.bones_valid || !ValidMapping(mapping, descriptor)) return false;
    Acquisition::Transform40 component{};
    if (!Acquisition::read_transform(memory,
            descriptor.mesh + Acquisition::kMeshTransformOffset, component) ||
        !Acquisition::valid_component_transform(component) ||
        !::coordinate_recovery::valid_position(component.translation)) return false;
    ::coordinate_recovery::Bones temporary{};
    for (std::size_t i = 0; i < mapping.indices.size(); ++i) {
        Acquisition::Transform40 bone{};
        const auto address = descriptor.bone_data + Acquisition::kBoneStride *
            static_cast<Acquisition::Address>(mapping.indices[i]);
        if (!Acquisition::read_transform(memory, address, bone) ||
            !Acquisition::detail::finite(bone.translation)) return false;
        temporary[i] = Acquisition::transform_bone_translation(component, bone.translation);
        if (!Acquisition::detail::finite(temporary[i])) return false;
    }
    output = temporary;
    component_origin = component.translation;
    return true;
}
} // namespace

bool Sample::usable() const {
    if (entity.position_valid != 1 || entity.bones_valid != 1 ||
        !::coordinate_recovery::valid_position(entity.position) ||
        !render_position_valid ||
        !::coordinate_recovery::valid_position(render_position)) {
        return false;
    }
    for (const auto& bone : entity.bones) {
        if (!::coordinate_recovery::finite_binary32(bone.x) ||
            !::coordinate_recovery::finite_binary32(bone.y) ||
            !::coordinate_recovery::finite_binary32(bone.z)) {
            return false;
        }
    }
    // Upstream's cold-cache rejection can leave both validity bytes set.
    // Publication must recheck the final geometry after any history recovery.
    return !::coordinate_recovery::bones_are_suspicious(entity.bones, entity.position);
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
    const ::coordinate_recovery::acquisition::MemoryReader& memory,
    std::int64_t now_ns,
    const BoneMappingResolver& resolve_bones) {
    if (!ValidContext(context) || !memory || !resolve_bones) {
        Reset();
        return;
    }
    if (!has_context_ || !SameContext(context_, context)) {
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
            ::coordinate_recovery::acquisition::read_position_with_fallback(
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
    sample.mesh = Acquisition::select_mesh(memory_, mesh_cache_, actor, now_ns_);
    sample.bone_mapping = resolve_bones_(sample.mesh);
    const auto descriptor = Acquisition::inspect_mesh(memory_, sample.mesh);
    if (!ValidMapping(sample.bone_mapping, descriptor)) {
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
    sample.entity.position_valid =
        ::coordinate_recovery::acquisition::read_position_primary(
            memory_, actor, sample.entity.position) ? 1 : 0;
    ::coordinate_recovery::Vec3 component_origin{};
    const bool fresh_bones = ReadMappedBones(
        memory_, descriptor, sample.bone_mapping, sample.entity.bones,
        component_origin);
    sample.entity.bones_valid = fresh_bones ? 1 : 0;
    const auto acquired_bones = sample.entity.bones;
    const auto acquired_position = sample.entity.position;
    const bool acquired_position_valid = sample.entity.position_valid == 1 &&
        ::coordinate_recovery::valid_position(acquired_position);

    // Read failures are inputs to recovery, not reasons to skip it. The scalar
    // remains zero: its unproven business meaning does not affect coordinates.
    ::coordinate_recovery::filter_coordinates(
        coordinate_cache_, 1, &sample.entity, 1, context_.self_actor,
        local_position_, local_position_valid_, now_ns_);

    const auto accepted = coordinate_cache_.find(actor);
    if (accepted != coordinate_cache_.end() && accepted->second.initialized == 1) {
        auto& origin = bone_bindings_.at(actor);
        const auto& cached = accepted->second;
        // A missing primary position can be restored before fresh bones are
        // accepted. Compute this offset against that final accepted center.
        // Timestamp equality alone is insufficient if two frames share a
        // clock value: rejected raw bones must never replace the saved origin.
        const bool center_accepted = !acquired_position_valid ||
            (acquired_position.x == cached.position.x &&
             acquired_position.y == cached.position.y &&
             acquired_position.z == cached.position.z);
        const bool accepted_fresh = fresh_bones && center_accepted &&
            cached.timestamp_ns == now_ns_ &&
            !::coordinate_recovery::bones_are_suspicious(acquired_bones, cached.position);
        if (accepted_fresh) {
            origin.origin_offset = ::coordinate_recovery::subtract(component_origin, cached.position);
            origin.origin_timestamp_ns = cached.timestamp_ns;
            origin.origin_valid = Acquisition::detail::finite(origin.origin_offset);
        }
        if (origin.origin_valid && origin.origin_timestamp_ns == cached.timestamp_ns &&
            ::coordinate_recovery::elapsed_seconds(now_ns_, cached.timestamp_ns) <= 0.12f &&
            sample.entity.position_valid == 1 && sample.entity.bones_valid == 1) {
            sample.render_position = accepted_fresh ? component_origin :
                ::coordinate_recovery::add(sample.entity.position, origin.origin_offset);
            sample.render_position_valid = ::coordinate_recovery::valid_position(sample.render_position);
            sample.render_position_from_history = !accepted_fresh;
        }
    }
    return samples_.emplace(actor, sample).first->second;
}

} // namespace codv::recovered
