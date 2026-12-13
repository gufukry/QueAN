#pragma once

#include "../../../third_party/coordinate_recovery/coordinate_reader.hpp"

#include <cstdint>
#include <unordered_map>

namespace codv::top_pro {

// Last 40-byte transform at slot 1023, with 48-byte array stride.
inline constexpr std::size_t kMaximumPoseReadSize = 1023 * 48 + 40;

// No history: use the same recovered mesh-origin space as render publication.
bool ReadFreshAnchor(const coordinate_recovery::acquisition::MemoryReader& memory,
                     std::uint64_t actor, coordinate_recovery::Vec3& position,
                     std::uint64_t& mesh);


struct Context {
    int pid = 0;
    std::uint64_t process_start = 0;
    std::uint64_t module_base = 0;
    std::uint64_t world = 0;
    std::uint64_t self_actor = 0;
};

struct ActorIdentity {
    std::uint64_t class_address = 0;
    std::uint64_t health_component = 0;
};

// The game adapter resolves these semantic slots on the selected mesh. The
// recovered sample's fixed table does not describe every current game rig.
struct BoneMapping {
    std::uint64_t skeletal_mesh = 0;
    std::uint32_t asset_name_index = 0;
    std::array<std::int32_t, coordinate_recovery::kBoneCount> indices{};
    bool valid = false;
};

using BoneMappingResolver = std::function<BoneMapping(std::uint64_t mesh)>;

struct Sample {
    coordinate_recovery::EntityRecord entity{};
    std::uint64_t mesh = 0;
    BoneMapping bone_mapping{};
    // Mesh origin from the same accepted component transform as the bones.
    // entity.position remains in actor-center space for the recovered filter.
    coordinate_recovery::Vec3 render_position{};
    bool render_position_valid = false;
    bool render_position_from_history = false;

    bool usable() const;
};

// Owned by one reader thread. Samples remain valid until the next BeginFrame,
// Forget, Reset, or identity change for that actor. No game/driver ABI lives here.
class CoordinateProvider {
public:
    void BeginFrame(const Context& context,
                    const coordinate_recovery::acquisition::MemoryReader& memory,
                    std::int64_t now_ns,
                    const BoneMappingResolver& resolve_bones);
    const Sample& Read(std::uint64_t actor, ActorIdentity identity);
    void Forget(std::uint64_t actor);
    void Reset();

private:
    Context context_{};
    bool has_context_ = false;
    coordinate_recovery::acquisition::MemoryReader memory_;
    BoneMappingResolver resolve_bones_;
    std::int64_t now_ns_ = 0;
    coordinate_recovery::Vec3 local_position_{};
    std::uint8_t local_position_valid_ = 0;
    coordinate_recovery::CoordinateCache coordinate_cache_;
    coordinate_recovery::acquisition::MeshSelectionCache mesh_cache_;
    std::unordered_map<std::uint64_t, ActorIdentity> identities_;
    struct BoneBinding {
        std::uint64_t mesh = 0;
        BoneMapping mapping{};
        coordinate_recovery::Vec3 origin_offset{};
        std::int64_t origin_timestamp_ns = 0;
        bool origin_valid = false;
        // Replication epoch reset (respawn/pool reuse), never a freshness TTL.
        std::uint32_t rep_tick = 0;
        bool rep_tick_valid = false;
        // A second independent complete pose can confirm a new movement epoch.
        coordinate_recovery::Vec3 pending_jump_position{};
        std::int64_t pending_jump_timestamp_ns = 0;
        bool pending_jump_valid = false;
    };
    std::unordered_map<std::uint64_t, BoneBinding> bone_bindings_;
    std::unordered_map<std::uint64_t, Sample> samples_;
    Sample rejected_{};
};

} // namespace codv::top_pro
