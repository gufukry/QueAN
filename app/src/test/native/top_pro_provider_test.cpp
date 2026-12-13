#include "top_pro_coordinates.h"

#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <limits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {
using codv::top_pro::ActorIdentity;
using codv::top_pro::BoneMapping;
using codv::top_pro::Context;
using codv::top_pro::CoordinateProvider;
using codv::top_pro::Sample;
using coordinate_recovery::Vec3;
using Address = std::uint64_t;

constexpr Address kActor = 0x20000000;
constexpr Address kSelf = 0x21000000;
constexpr Address kComponent = 0x30000000;
constexpr Address kSelfComponent = 0x31000000;
constexpr Address kFallback = 0x32000000;
constexpr Address kMesh = 0x40000000;
constexpr Address kBones = 0x50000000;
constexpr Address kSkeletalMesh = 0x52000000;
constexpr std::array<std::int32_t, 15> kFemaleIndices{
    8, 7, 65, 21, 44, 22, 45, 23, 46, 68, 72, 69, 73, 70, 74};
constexpr std::array<std::int32_t, 15> kMaleIndices{
    52, 51, 64, 8, 30, 9, 31, 10, 32, 67, 71, 68, 72, 69, 73};
constexpr std::int64_t kStart = 1000000000;
constexpr ActorIdentity kIdentity{0x70000000, 0x71000000};
constexpr Vec3 kPosition{1000.0F, 2000.0F, 300.0F};

bool Near(float left, float right) { return std::fabs(left - right) < 0.0001F; }
void Expect(const Vec3& actual, Vec3 expected) {
    assert(Near(actual.x, expected.x));
    assert(Near(actual.y, expected.y));
    assert(Near(actual.z, expected.z));
}

struct Memory {
    std::unordered_map<Address, std::uint8_t> bytes;
    std::unordered_set<Address> denied;
    std::vector<std::pair<Address, std::size_t>> reads;
    std::function<void(Address)> after_read;

    template <typename T>
    void Put(Address address, const T& value) {
        std::array<std::uint8_t, sizeof(T)> raw{};
        std::memcpy(raw.data(), &value, sizeof(value));
        for (std::size_t i = 0; i < raw.size(); ++i) bytes[address + i] = raw[i];
    }

    bool Read(Address address, void* destination, std::size_t size) {
        reads.emplace_back(address, size);
        for (const auto blocked : denied)
            if (blocked >= address && blocked - address < size) return false;
        for (std::size_t i = 0; i < size; ++i) {
            if (bytes.count(address + i) == 0) return false;
        }
        auto* output = static_cast<std::uint8_t*>(destination);
        for (std::size_t i = 0; i < size; ++i) output[i] = bytes.at(address + i);
        if (after_read) after_read(address);
        return true;
    }

    std::size_t Count(Address address, std::size_t size) const {
        std::size_t count = 0;
        for (const auto& request : reads) {
            if (request.first == address && request.second == size) ++count;
        }
        return count;
    }
};

struct Fixture {
    Memory memory;
    CoordinateProvider provider;
    Context context{123, 456, 0x60000000, 0x61000000, kSelf};
    BoneMapping mapping{kSkeletalMesh, 1234, kFemaleIndices, true};
    Address resolved_mesh = 0;

    explicit Fixture(const std::array<std::int32_t, 15>& indices = kFemaleIndices) {
        mapping.indices = indices;
        memory.Put(kSelf + 0x338, kSelfComponent);
        memory.Put(kSelfComponent + 0x1F0, Vec3{100.0F, 100.0F, 0.0F});
        memory.Put(kSelf + 0x198, kFallback);
        memory.Put(kFallback + 0x134, Vec3{100.0F, 100.0F, 0.0F});
        memory.Put(kActor + 0x338, kComponent);
        memory.Put(kComponent + 0x1F0, kPosition);
        memory.Put(kActor + 0xA8, kPosition);
        memory.Put(kActor + 0xCC, std::uint32_t{100});
        memory.Put(kMesh + 0x558, std::array<std::int32_t, 2>{-1, 0});
        memory.Put(kActor + 0xE30, kMesh);
        memory.Put(kActor + 0xE20, Address{0});
        memory.Put(kActor + 0x328, Address{0});
        memory.Put(kMesh + 0x580, kBones);
        memory.Put(kMesh + 0x588, std::int32_t{80});
        memory.Put(kMesh + 0x58C, std::int32_t{80});
        memory.Put(kMesh + 0x5C4, std::array<std::int32_t, 2>{0, 0});
        Transform(kMesh + 0x1E0, kPosition, {2.0F, 3.0F, 4.0F});
        // Other bones deliberately have plausible, different translations.
        // A fixed upstream table would silently put Jaw/Spine/Elbow in the
        // semantic head/neck/pelvis slots instead of failing a memory read.
        for (int i = 0; i < 80; ++i)
            Transform(kBones + 48 * i, {40.0F, 30.0F, 5.0F}, {1.0F, 1.0F, 1.0F});
        Transform(kBones, {}, {1, 1, 1});
        for (std::size_t i = 0; i < indices.size(); ++i) {
            const float index = static_cast<float>(i);
            Transform(kBones + 48 * indices[i],
                      {index + 1.0F, index * 2.0F + 1.0F, 25.0F - index},
                      {91.0F, 92.0F, 93.0F});
        }
    }

    void Transform(Address address, Vec3 translation, Vec3 scale) {
        const std::array<float, 4> rotation{0.0F, 0.0F, 0.0F, 1.0F};
        memory.Put(address, rotation);
        memory.Put(address + 16, translation);
        // Deliberately packed at +28; a normal aligned FTransform is different.
        memory.Put(address + 28, scale);
        memory.Put(address + 40, std::uint64_t{0});
    }

    void Begin(std::int64_t elapsed_ms = 0) {
        provider.BeginFrame(context,
            [this](Address address, void* output, std::size_t size) {
                return memory.Read(address, output, size);
            }, kStart + elapsed_ms * 1000000,
            [this](Address mesh) {
                resolved_mesh = mesh;
                return mapping;
            });
    }

    void Missing() {
        memory.denied.insert(kComponent + 0x1F0);
        memory.denied.insert(kMesh + 0x1E0);
    }
};

void TestLayoutAndMemoization() {
    Fixture fixture;
    fixture.Begin();
    const auto& sample = fixture.provider.Read(kActor, kIdentity);
    assert(sample.usable());
    assert(sample.mesh == kMesh);
    assert(fixture.resolved_mesh == sample.mesh);
    assert(sample.bone_mapping.skeletal_mesh == kSkeletalMesh);
    Expect(sample.entity.position, kPosition);
    assert(sample.entity.cached_scalar == 0);
    for (std::size_t i = 0; i < sample.entity.bones.size(); ++i) {
        const float index = static_cast<float>(i);
        Expect(sample.entity.bones[i],
               {1000.0F + 2.0F * (index + 1.0F),
                2000.0F + 3.0F * (index * 2.0F + 1.0F),
                300.0F + 4.0F * (25.0F - index)});
    }
    fixture.memory.Put(kComponent + 0x1F0, Vec3{5000.0F, 6000.0F, 7000.0F});
    assert(&fixture.provider.Read(kActor, kIdentity) == &sample);
    // Asset/mesh identity is refreshed even for an existing per-frame sample;
    // coordinate and bone acquisition itself is still memoized.
    assert(fixture.memory.Count(kComponent + 0x1F0, 12) == 2);
    Expect(sample.entity.position, kPosition);
    assert(fixture.memory.Count(kSelf + 0x338, 8) == 1);
    assert(fixture.memory.Count(kSelfComponent + 0x1F0, 12) == 1);
    assert(fixture.memory.Count(kMesh + 0x1E0, 40) == 2);
    assert(fixture.memory.Count(kBones, 74 * 48 + 40) == 1);
    const auto read_count = fixture.memory.reads.size();
    assert(!fixture.provider.Read(kSelf, kIdentity).usable());
    assert(!fixture.provider.Read(0, kIdentity).usable());
    assert(fixture.memory.reads.size() == read_count);
}

void TestRecoveryWindowAndColdFailure() {
    Fixture fixture;
    fixture.Begin();
    const Sample good = fixture.provider.Read(kActor, kIdentity);
    assert(good.usable());
    fixture.Missing();
    fixture.Begin(100);
    const auto recovered = fixture.provider.Read(kActor, kIdentity);
    assert(recovered.usable());
    Expect(recovered.entity.position, good.entity.position);
    for (std::size_t i = 0; i < good.entity.bones.size(); ++i)
        Expect(recovered.entity.bones[i], good.entity.bones[i]);
    fixture.Begin(130);
    assert(!fixture.provider.Read(kActor, kIdentity).usable());

    Fixture cold;
    cold.Missing();
    cold.Begin();
    const auto& failure = cold.provider.Read(kActor, kIdentity);
    assert(!failure.usable());
    Expect(failure.entity.position, {0.0F, 0.0F, -90000.0F});
}

void TestFreshBonesCannotRefreshAnIncompletePose() {
    Fixture fixture;
    fixture.Begin();
    assert(fixture.provider.Read(kActor, kIdentity).usable());
    fixture.memory.denied.insert(kComponent + 0x1F0);
    fixture.Begin(100);
    assert(fixture.provider.Read(kActor, kIdentity).usable());
    fixture.Begin(121);
    assert(!fixture.provider.Read(kActor, kIdentity).usable());
    fixture.memory.denied.clear();
    fixture.Begin(200);
    assert(fixture.provider.Read(kActor, kIdentity).usable());
    fixture.Missing();
    fixture.Begin(320);
    assert(fixture.provider.Read(kActor, kIdentity).usable());
    fixture.Begin(321);
    assert(!fixture.provider.Read(kActor, kIdentity).usable());
}

void TestJumpAndLocalSuppression() {
    Fixture fixture;
    fixture.Begin();
    assert(fixture.provider.Read(kActor, kIdentity).usable());
    const Vec3 jumped{2000.0F, 2000.0F, 300.0F};
    fixture.memory.Put(kComponent + 0x1F0, jumped);
    fixture.memory.Put(kActor + 0xA8, jumped);
    fixture.Transform(kMesh + 0x1E0, jumped, {2.0F, 3.0F, 4.0F});
    fixture.Begin(10);
    const auto& held = fixture.provider.Read(kActor, kIdentity);
    assert(held.usable());
    Expect(held.entity.position, kPosition);
    fixture.Begin(131);
    assert(!fixture.provider.Read(kActor, kIdentity).usable());

    Fixture nearby;
    nearby.memory.denied.insert(kSelfComponent + 0x1F0);
    nearby.memory.Put(kFallback + 0x134, Vec3{1001.0F, 2001.0F, 900.0F});
    nearby.Begin();
    assert(!nearby.provider.Read(kActor, kIdentity).usable());
    assert(nearby.memory.Count(kFallback + 0x134, 12) == 1);
}

void TestContextAndInvalidContext() {
    for (int field = 0; field < 5; ++field) {
        Fixture fixture;
        fixture.Begin();
        assert(fixture.provider.Read(kActor, kIdentity).usable());
        fixture.Missing();
        switch (field) {
            case 0: ++fixture.context.pid; break;
            case 1: ++fixture.context.process_start; break;
            case 2: ++fixture.context.module_base; break;
            case 3: ++fixture.context.world; break;
            case 4: ++fixture.context.self_actor; break;
        }
        fixture.Begin(10);
        assert(!fixture.provider.Read(kActor, kIdentity).usable());
    }
    for (int field = 0; field < 4; ++field) {
        Fixture fixture;
        fixture.Begin();
        assert(fixture.provider.Read(kActor, kIdentity).usable());
        switch (field) {
            case 0: fixture.context.pid = 0; break;
            case 1: fixture.context.module_base = 0; break;
            case 2: fixture.context.world = 0; break;
            case 3: fixture.context.self_actor = 0; break;
        }
        const auto reads_before = fixture.memory.reads.size();
        fixture.Begin(10);
        assert(!fixture.provider.Read(kActor, kIdentity).usable());
        assert(fixture.memory.reads.size() == reads_before);
    }
}

void TestActorLifetimeAndReset() {
    for (int field = 0; field < 2; ++field) {
        Fixture fixture;
        fixture.Begin();
        assert(fixture.provider.Read(kActor, kIdentity).usable());
        fixture.Missing();
        fixture.Begin(10);
        auto changed = kIdentity;
        if (field == 0) ++changed.class_address;
        else ++changed.health_component;
        assert(!fixture.provider.Read(kActor, changed).usable());
    }
    Fixture forgotten;
    forgotten.Begin();
    assert(forgotten.provider.Read(kActor, kIdentity).usable());
    forgotten.Missing();
    forgotten.provider.Forget(kActor);
    assert(!forgotten.provider.Read(kActor, kIdentity).usable());

    Fixture absent;
    absent.Begin();
    assert(absent.provider.Read(kActor, kIdentity).usable());
    absent.Begin(10); // Actor is absent for this entire frame.
    absent.Missing();
    absent.Begin(20); // Completed-frame absence removes both caches.
    assert(!absent.provider.Read(kActor, kIdentity).usable());

    Fixture reset;
    reset.Begin();
    assert(reset.provider.Read(kActor, kIdentity).usable());
    reset.provider.Reset();
    const auto count = reset.memory.reads.size();
    assert(!reset.provider.Read(kActor, kIdentity).usable());
    assert(reset.memory.reads.size() == count);
    reset.Missing();
    reset.Begin(10);
    assert(!reset.provider.Read(kActor, kIdentity).usable());

    Fixture unavailable;
    unavailable.Begin();
    assert(unavailable.provider.Read(kActor, kIdentity).usable());
    const auto reads_before = unavailable.memory.reads.size();
    unavailable.provider.BeginFrame(unavailable.context, {}, kStart + 10000000, {});
    assert(!unavailable.provider.Read(kActor, kIdentity).usable());
    assert(unavailable.memory.reads.size() == reads_before);
    unavailable.Missing();
    unavailable.Begin(20);
    assert(!unavailable.provider.Read(kActor, kIdentity).usable());
}

void TestMeshLifetimeReset() {
    Fixture fixture;
    fixture.Begin();
    assert(fixture.provider.Read(kActor, kIdentity).mesh == kMesh);
    constexpr Address replacement_mesh = kMesh + 0x10000;
    fixture.memory.Put(kActor + 0xE20, replacement_mesh);
    fixture.memory.Put(kMesh + 0x588, std::int32_t{0});
    fixture.memory.Put(replacement_mesh + 0x580, kBones);
    fixture.memory.Put(replacement_mesh + 0x588, std::int32_t{80});
    fixture.memory.Put(replacement_mesh + 0x58C, std::int32_t{80});
    fixture.memory.Put(replacement_mesh + 0x558, std::array<std::int32_t, 2>{-1, 0});
    fixture.memory.Put(replacement_mesh + 0x5C4, std::array<std::int32_t, 2>{0, 0});
    fixture.Transform(replacement_mesh + 0x1E0, kPosition, {2.0F, 3.0F, 4.0F});
    fixture.Begin(10);
    // Upstream's 121 ms selection hysteresis keeps the original mesh while
    // coordinate history repairs it. Forget must invalidate both mechanisms.
    assert(fixture.provider.Read(kActor, kIdentity).mesh == kMesh);
    fixture.provider.Forget(kActor);
    const auto& replaced = fixture.provider.Read(kActor, kIdentity);
    assert(replaced.mesh == replacement_mesh);
    assert(replaced.usable());

    fixture.Missing();
    fixture.memory.denied.insert(replacement_mesh + 0x1E0);
    auto next_identity = kIdentity;
    ++next_identity.class_address;
    // Identity replacement in the same frame may never return the memoized
    // sample from the preceding actor lifetime.
    assert(!fixture.provider.Read(kActor, next_identity).usable());
}

void TestPublicationFiniteGate() {
    Fixture fixture;
    fixture.Begin();
    const Sample original = fixture.provider.Read(kActor, kIdentity);
    assert(original.usable());
    Sample altered = original;
    altered.entity.bones[1].x = std::numeric_limits<float>::quiet_NaN();
    assert(!altered.usable());
    altered = original;
    altered.entity.bones[14].z = std::numeric_limits<float>::infinity();
    assert(!altered.usable());
    altered = original;
    altered.entity.position = {0.0F, 0.0F, -90000.0F};
    assert(!altered.usable());
    altered = original;
    altered.entity.position_valid = 3;
    assert(!altered.usable());
    altered = original;
    altered.entity.bones_valid = 3;
    assert(!altered.usable());
}

void TestMaleAndFemaleSemanticSlots() {
    for (const auto& indices : {kMaleIndices, kFemaleIndices}) {
        Fixture fixture(indices);
        fixture.Begin();
        const auto& sample = fixture.provider.Read(kActor, kIdentity);
        assert(sample.usable());
        assert(sample.bone_mapping.indices == indices);
        for (std::size_t slot = 0; slot < indices.size(); ++slot) {
            const float i = static_cast<float>(slot);
            Expect(sample.entity.bones[slot],
                   {1000.0F + 2.0F * (i + 1.0F),
                    2000.0F + 3.0F * (i * 2.0F + 1.0F),
                    300.0F + 4.0F * (25.0F - i)});
            assert(fixture.memory.Count(kBones + 48 * indices[slot], 40) == 0);
        }
        // Fixed 6/3 are Spine4/Spine1 in both observed rigs, never neck/pelvis.
        assert(fixture.memory.Count(kBones + 48 * 6, 40) == 0);
        assert(fixture.memory.Count(kBones + 48 * 3, 40) == 0);
    }
}

void TestRigIdentityChangesDropHistoryAndMemo() {
    for (bool same_frame : {false, true}) {
        for (int field = 0; field < 4; ++field) {
            Fixture fixture;
            fixture.Begin();
            assert(fixture.provider.Read(kActor, kIdentity).usable());
            fixture.Missing();
            if (field == 0) {
                // The actor switches mesh but keeps its skeleton and mapping.
                fixture.memory.Put(kActor + 0xE30, kMesh + 0x10000);
            } else if (field == 1) {
                ++fixture.mapping.skeletal_mesh;
            } else if (field == 2) {
                ++fixture.mapping.asset_name_index;
            } else {
                fixture.mapping.indices = kMaleIndices;
            }
            if (!same_frame) fixture.Begin(10);
            // A perfectly usable sample exists only 10 ms (or zero ms) ago;
            // it must not cross any of these mesh/asset/mapping boundaries.
            assert(!fixture.provider.Read(kActor, kIdentity).usable());
        }
    }
}

void TestInvalidMappingNeverUsesFixedBonesOrHistory() {
    for (int error = 0; error < 7; ++error) {
        Fixture fixture;
        fixture.Begin();
        assert(fixture.provider.Read(kActor, kIdentity).usable());
        switch (error) {
            case 0: fixture.mapping.valid = false; break;
            case 1: fixture.mapping.skeletal_mesh = 0; break;
            case 2: fixture.mapping.asset_name_index = 0; break;
            case 3: fixture.mapping.indices[0] = -1; break;
            case 4: fixture.mapping.indices[0] = 80; break; // == bone count
            case 5: fixture.mapping.indices[0] = 1024; break;
            case 6: fixture.mapping.indices[0] = fixture.mapping.indices[1]; break;
        }
        fixture.Begin(10);
        const auto transforms_before = fixture.memory.Count(kMesh + 0x1E0, 40);
        const auto& rejected = fixture.provider.Read(kActor, kIdentity);
        assert(!rejected.usable());
        assert(rejected.entity.bones_valid == 0);
        assert(fixture.memory.Count(kMesh + 0x1E0, 40) == transforms_before);
        // Even a later successful resolution cannot resurrect history that
        // became unverifiable while the actor's transforms are unavailable.
        fixture.mapping = {kSkeletalMesh, 1234, kFemaleIndices, true};
        fixture.Missing();
        fixture.Begin(20);
        assert(!fixture.provider.Read(kActor, kIdentity).usable());
    }
    Fixture missing_resolver;
    missing_resolver.Begin();
    assert(missing_resolver.provider.Read(kActor, kIdentity).usable());
    missing_resolver.provider.BeginFrame(missing_resolver.context,
        [&missing_resolver](Address address, void* output, std::size_t size) {
            return missing_resolver.memory.Read(address, output, size);
        }, kStart + 10000000, {});
    assert(!missing_resolver.provider.Read(kActor, kIdentity).usable());
}

void TestObservedUndergroundBonesAreNotPublished() {
    // Captured actor 0x6a147c0000 from runtime-probe-2: all bytes finite and
    // upstream leaves both flags set on a cold-cache rejection.
    constexpr Vec3 position{-4181.29688F, -8352.47656F, -411.164062F};
    const coordinate_recovery::Bones observed{{
        {-1.5068363F, -6.94531155F, -89920.5703F},
        {-3.58398366F, 3.99804664F, -89945.1953F},
        {-3.41210842F, 9.82714748F, -89983.1953F},
        {-17.7939434F, -9.58984184F, -89939.4688F},
        {9.39160156F, 13.6611309F, -89932.9219F},
        {-7.83691549F, -37.0810509F, -89958.75F},
        {24.7275352F, 0.00781072862F, -89961.2891F},
        {5.09081554F, -60.5058517F, -89952.7109F},
        {16.6230431F, -24.7846661F, -89952.8047F},
        {-14.7900362F, 6.44726562F, -89991.4922F},
        {4.47070408F, 19.0463829F, -89990.3359F},
        {-16.8203125F, -22.8056602F, -90035.1484F},
        {20.9384747F, 14.5703096F, -90039.4922F},
        {-28.551754F, -18.3847618F, -90087.6719F},
        {19.1953125F, 38.7929611F, -90087.6719F},
    }};
    Fixture fixture;
    fixture.memory.Put(kComponent + 0x1F0, position);
    fixture.memory.Put(kActor + 0xA8, position);
    fixture.Transform(kMesh + 0x1E0, {}, {1.0F, 1.0F, 1.0F});
    for (std::size_t i = 0; i < observed.size(); ++i)
        fixture.Transform(kBones + 48 * kFemaleIndices[i], observed[i], {1.0F, 1.0F, 1.0F});
    fixture.Begin();
    const auto& sample = fixture.provider.Read(kActor, kIdentity);
    assert(sample.entity.position_valid == 0 && sample.entity.bones_valid == 0);
    assert(!sample.usable());
}

void SetPose(Fixture& fixture, Vec3 center, Vec3 origin) {
    fixture.memory.Put(kComponent + 0x1F0, center);
    fixture.memory.Put(kActor + 0xA8, center);
    fixture.Transform(kMesh + 0x1E0, origin, {1.0F, 1.0F, 1.0F});
    for (std::size_t i = 0; i < fixture.mapping.indices.size(); ++i) {
        const float slot = static_cast<float>(i);
        const Vec3 world{center.x + slot + 1.0F, center.y + slot,
                         center.z + 85.0F - 10.0F * slot};
        fixture.Transform(kBones + 48 * fixture.mapping.indices[i],
            coordinate_recovery::subtract(world, origin), {1.0F, 1.0F, 1.0F});
    }
}

void TestRenderOriginUsesSameTransformForEachPose() {
    for (float height : {100.0F, 80.0F}) {
        Fixture fixture;
        const Vec3 origin{kPosition.x + 2.0F, kPosition.y - 3.0F, kPosition.z - height};
        SetPose(fixture, kPosition, origin);
        fixture.Begin();
        const auto& sample = fixture.provider.Read(kActor, kIdentity);
        assert(sample.usable() && sample.render_position_valid);
        assert(!sample.render_position_from_history);
        Expect(sample.render_position, origin);
        Expect(sample.entity.position, kPosition);
        Expect(sample.entity.bones[0], {kPosition.x + 1.0F, kPosition.y, kPosition.z + 85.0F});
        assert(fixture.memory.Count(kMesh + 0x1E0, 40) == 2);

        // Offset validity is part of publication, independently of finite bones.
        Sample unanchored = sample;
        unanchored.render_position_valid = false;
        assert(!unanchored.usable());
    }
}

void TestRenderOriginFollowsRepairedCenterWithoutExtendingWindow() {
    Fixture fixture;
    const Vec3 origin{kPosition.x, kPosition.y, kPosition.z - 80.0F};
    SetPose(fixture, kPosition, origin);
    fixture.Begin();
    const auto original = fixture.provider.Read(kActor, kIdentity);
    assert(original.usable());
    fixture.Missing();
    fixture.Begin(100);
    auto sample = fixture.provider.Read(kActor, kIdentity);
    assert(sample.usable() && sample.render_position_from_history);
    Expect(sample.render_position, origin);

    // An incomplete fresh pose cannot combine its new center with old bones.
    fixture.memory.denied.erase(kComponent + 0x1F0);
    const Vec3 moved{kPosition.x + 10.0F, kPosition.y + 5.0F, kPosition.z + 20.0F};
    fixture.memory.Put(kComponent + 0x1F0, moved);
    fixture.memory.Put(kActor + 0xA8, moved);
    fixture.Begin(120);
    sample = fixture.provider.Read(kActor, kIdentity);
    assert(sample.usable() && sample.render_position_from_history);
    Expect(sample.entity.position, original.entity.position);
    Expect(sample.render_position, origin);
    Expect(sample.entity.bones[0], original.entity.bones[0]);
    fixture.Begin(121);
    sample = fixture.provider.Read(kActor, kIdentity);
    assert(!sample.usable() && !sample.render_position_valid);
}

void TestFreshBonesUpdateOriginAgainstRecoveredCenter() {
    Fixture fixture;
    SetPose(fixture, kPosition, {kPosition.x, kPosition.y, kPosition.z - 100.0F});
    fixture.Begin();
    assert(fixture.provider.Read(kActor, kIdentity).usable());
    const Vec3 new_origin{kPosition.x, kPosition.y, kPosition.z - 80.0F};
    SetPose(fixture, kPosition, new_origin);
    fixture.memory.denied.insert(kComponent + 0x1F0);
    fixture.Begin(100);
    auto sample = fixture.provider.Read(kActor, kIdentity);
    assert(sample.usable() && sample.render_position_from_history);
    Expect(sample.entity.position, kPosition);
    Expect(sample.render_position, {kPosition.x, kPosition.y, kPosition.z - 100.0F});
    fixture.Missing();
    fixture.Begin(121);
    assert(!fixture.provider.Read(kActor, kIdentity).usable());
}

void TestRejectedTransformCannotReplaceOrRefreshOrigin() {
    for (bool same_timestamp : {false, true}) {
        Fixture fixture;
        const Vec3 origin{kPosition.x, kPosition.y, kPosition.z - 100.0F};
        SetPose(fixture, kPosition, origin);
        fixture.Begin();
        assert(fixture.provider.Read(kActor, kIdentity).usable());
        SetPose(fixture, kPosition, {kPosition.x, kPosition.y, kPosition.z - 80.0F});
        fixture.Transform(kBones + 48 * fixture.mapping.indices[0],
                          {9999.0F, 9999.0F, 9999.0F}, {1.0F, 1.0F, 1.0F});
        fixture.Begin(same_timestamp ? 0 : 100);
        const auto sample = fixture.provider.Read(kActor, kIdentity);
        assert(sample.usable() && sample.render_position_from_history);
        Expect(sample.render_position, origin);
        fixture.Missing();
        fixture.Begin(121);
        assert(!fixture.provider.Read(kActor, kIdentity).usable());
    }

    // A same-timestamp primary jump leaves cache.timestamp equal to now while
    // the filter repairs at the new center. Raw bones are still near the old
    // cached center, but this is not a fresh acceptance of the changed origin.
    Fixture jumped;
    const Vec3 original_origin{kPosition.x, kPosition.y, kPosition.z - 100.0F};
    SetPose(jumped, kPosition, original_origin);
    jumped.Begin();
    assert(jumped.provider.Read(kActor, kIdentity).usable());
    SetPose(jumped, kPosition, {kPosition.x, kPosition.y, kPosition.z - 80.0F});
    jumped.memory.Put(kComponent + 0x1F0, Vec3{kPosition.x + 1000.0F, kPosition.y, kPosition.z});
    jumped.Begin();
    const auto sample = jumped.provider.Read(kActor, kIdentity);
    assert(sample.usable() && sample.render_position_from_history);
    Expect(sample.render_position, original_origin);
}

void TestInvalidOriginCannotBeAcceptedDespiteCompensatedBones() {
    for (bool warm : {false, true}) {
        Fixture fixture;
        const Vec3 origin{kPosition.x, kPosition.y, kPosition.z - 80.0F};
        if (warm) {
            SetPose(fixture, kPosition, origin);
            fixture.Begin();
            assert(fixture.provider.Read(kActor, kIdentity).usable());
        }
        // Large local translations could compensate for an invalid C2W
        // origin, producing plausible world bones. Reject the whole raw read.
        SetPose(fixture, kPosition, {kPosition.x, kPosition.y, -90000.0F});
        fixture.Begin(100);
        const auto sample = fixture.provider.Read(kActor, kIdentity);
        assert(sample.usable() == warm);
        if (warm) {
            assert(sample.render_position_from_history);
            Expect(sample.render_position, origin);
        } else {
            assert(!sample.render_position_valid);
        }
        fixture.Begin(121);
        assert(!fixture.provider.Read(kActor, kIdentity).usable());
    }
}

void TestOriginDoesNotCrossAssetChanges() {
    Fixture fixture;
    SetPose(fixture, kPosition, {kPosition.x, kPosition.y, kPosition.z - 100.0F});
    fixture.Begin();
    assert(fixture.provider.Read(kActor, kIdentity).usable());
    ++fixture.mapping.skeletal_mesh;
    fixture.Missing();
    fixture.Begin(10);
    const auto rejected = fixture.provider.Read(kActor, kIdentity);
    assert(!rejected.usable() && !rejected.render_position_valid);
    fixture.memory.denied.clear();
    const Vec3 replacement_origin{kPosition.x, kPosition.y, kPosition.z - 80.0F};
    SetPose(fixture, kPosition, replacement_origin);
    fixture.Begin(20);
    const auto fresh = fixture.provider.Read(kActor, kIdentity);
    assert(fresh.usable() && !fresh.render_position_from_history);
    Expect(fresh.render_position, replacement_origin);
}

constexpr Address kSecondBones = kBones + 0x10000;

void AddSecondBoneBuffer(Fixture& fixture, float x_offset = 5.0F) {
    fixture.memory.Put(kMesh + 0x590, kSecondBones);
    fixture.memory.Put(kMesh + 0x598, std::int32_t{80});
    fixture.memory.Put(kMesh + 0x59C, std::int32_t{80});
    for (int i = 0; i < 80; ++i)
        fixture.Transform(kSecondBones + 48 * i, {}, {1, 1, 1});
    for (std::size_t slot = 0; slot < fixture.mapping.indices.size(); ++slot) {
        const float i = static_cast<float>(slot);
        fixture.Transform(kSecondBones + 48 * fixture.mapping.indices[slot],
                          {i + 1.0F + x_offset, i * 2.0F + 1.0F, 25.0F - i},
                          {1, 1, 1});
    }
}

void TestActiveBufferOneUsedBySelectionAndSampling() {
    Fixture fixture;
    AddSecondBoneBuffer(fixture);
    fixture.memory.Put(kMesh + 0x5C4, std::int32_t{1});
    // Bank zero is inactive and invalid; selection must validate bank one.
    fixture.memory.Put(kMesh + 0x588, std::int32_t{0});
    fixture.Begin();
    const auto sample = fixture.provider.Read(kActor, kIdentity);
    assert(sample.usable() && !sample.render_position_from_history);
    Expect(sample.entity.bones[0], {1012, 2003, 400});
    assert(fixture.memory.Count(kBones + 48 * fixture.mapping.indices[0], 40) == 0);
    assert(fixture.memory.Count(kSecondBones, 74 * 48 + 40) == 1);
}

void TestInvalidReadIndexDoesNotFallBackToBankZero() {
    for (int index : {-1, 2, std::numeric_limits<int>::max()}) {
        Fixture fixture;
        fixture.memory.Put(kMesh + 0x5C4, index);
        fixture.Begin();
        const auto sample = fixture.provider.Read(kActor, kIdentity);
        assert(!sample.usable() && sample.entity.bones_valid == 0);
        for (const auto& bone : sample.entity.bones) Expect(bone, {});
        assert(fixture.memory.Count(kMesh + 0x1E0, 40) == 0);
        assert(fixture.memory.Count(kBones + 48 * fixture.mapping.indices[0], 40) == 0);
    }
    Fixture missing;
    missing.memory.denied.insert(kMesh + 0x5C4);
    missing.Begin();
    assert(!missing.provider.Read(kActor, kIdentity).usable());
}

void TestReadBufferSwitchRetriesConsistentPose() {
    Fixture fixture;
    AddSecondBoneBuffer(fixture);
    bool changed = false;
    fixture.memory.after_read = [&](Address address) {
        if (!changed && address == kBones) {
            changed = true;
            fixture.memory.Put(kMesh + 0x5C4, std::array<std::int32_t, 2>{1, 1});
        }
    };
    fixture.Begin();
    const auto sample = fixture.provider.Read(kActor, kIdentity);
    assert(changed && sample.usable());
    for (std::size_t slot = 0; slot < fixture.mapping.indices.size(); ++slot) {
        const float i = static_cast<float>(slot);
        Expect(sample.entity.bones[slot], {1000 + 2 * (i + 6), 2000 + 3 * (2 * i + 1),
                                          300 + 4 * (25 - i)});
    }
    assert(fixture.memory.Count(kMesh + 0x1E0, 40) == 4);
}

void TestHeaderAndRevisionChangesRetryWithoutMixedBones() {
    for (bool revision_only : {false, true}) {
        Fixture fixture;
        AddSecondBoneBuffer(fixture);
        bool changed = false;
        fixture.memory.after_read = [&](Address address) {
            if (!changed && address == kBones) {
                changed = true;
                if (revision_only) {
                    // Simulate two publications returning to the same bank:
                    // pointer/index alone would miss this ABA transition.
                    fixture.memory.Put(kMesh + 0x5C8, std::uint32_t{2});
                    fixture.Transform(kBones + 48 * fixture.mapping.indices[0],
                                      {6, 1, 25}, {1, 1, 1});
                } else {
                    fixture.memory.Put(kMesh + 0x580, kSecondBones);
                }
            }
        };
        fixture.Begin();
        const auto sample = fixture.provider.Read(kActor, kIdentity);
        assert(changed && sample.usable());
        Expect(sample.entity.bones[0], {1012, 2003, 400});
        assert(fixture.memory.Count(kMesh + 0x1E0, 40) == 4);
    }
}

void TestComponentChangesRetryWithoutMixedPose() {
    Fixture fixture;
    bool changed = false;
    const Vec3 moved{kPosition.x + 5, kPosition.y + 3, kPosition.z};
    fixture.memory.after_read = [&](Address address) {
        if (!changed && address == kBones) {
            changed = true;
            fixture.Transform(kMesh + 0x1E0, moved, {2, 3, 4});
        }
    };
    fixture.Begin();
    const auto sample = fixture.provider.Read(kActor, kIdentity);
    assert(changed && sample.usable());
    Expect(sample.render_position, moved);
    Expect(sample.entity.bones[0], {1007, 2006, 400});
    assert(fixture.memory.Count(kMesh + 0x1E0, 40) == 4);
}

void TestPersistentBufferChurnIsBoundedAndNeverPublishesResidual() {
    Fixture fixture;
    AddSecondBoneBuffer(fixture);
    int revision = 0;
    fixture.memory.after_read = [&](Address address) {
        if (address == kBones ||
            address == kSecondBones) {
            ++revision;
            fixture.memory.Put(kMesh + 0x5C4, std::array<std::int32_t, 2>{revision & 1, revision});
        }
    };
    fixture.Begin();
    const auto rejected = fixture.provider.Read(kActor, kIdentity);
    assert(!rejected.usable() && rejected.entity.bones_valid == 0);
    for (const auto& bone : rejected.entity.bones) Expect(bone, {});
    assert(revision == 2 && fixture.memory.Count(kMesh + 0x1E0, 40) == 4);

    Fixture partial;
    AddSecondBoneBuffer(partial);
    partial.memory.Put(kMesh + 0x5C4, std::int32_t{1});
    partial.memory.denied.insert(kSecondBones + 48 * partial.mapping.indices[3]);
    partial.Begin();
    const auto failure = partial.provider.Read(kActor, kIdentity);
    assert(!failure.usable() && failure.entity.bones_valid == 0);
    for (const auto& bone : failure.entity.bones) Expect(bone, {});
}
void TestCommonMaskAndSentinelRecoverBeforeRotateScale() {
    for (bool sentinel : {false, true}) {
        Fixture fixture;
        const Vec3 mask{12000, -18000, 4000};
        const Vec3 raw_primary = sentinel ? Vec3{0, 0, -90000} : kPosition;
        fixture.memory.Put(kActor + 0xA8, coordinate_recovery::add(kPosition, mask));
        fixture.memory.Put(kComponent + 0x1F0, raw_primary);
        fixture.Transform(kMesh + 0x1E0, raw_primary, {2, 3, 4});
        const float half = std::sqrt(0.5F);
        fixture.memory.Put(kMesh + 0x1E0, std::array<float, 4>{0, 0, half, half});
        fixture.Transform(kBones, mask, {1, 1, 1});
        for (std::size_t slot = 0; slot < fixture.mapping.indices.size(); ++slot) {
            const float i = static_cast<float>(slot);
            fixture.Transform(kBones + 48 * fixture.mapping.indices[slot],
                coordinate_recovery::add(mask, {i + 1, 2 * i + 1, 25 - i}), {1, 1, 1});
        }
        fixture.Begin();
        const auto sample = fixture.provider.Read(kActor, kIdentity);
        assert(sample.usable() && !sample.render_position_from_history);
        Expect(sample.entity.position, kPosition);
        Expect(sample.render_position, kPosition);
        for (std::size_t slot = 0; slot < fixture.mapping.indices.size(); ++slot) {
            const float i = static_cast<float>(slot);
            const auto& actual = sample.entity.bones[slot];
            assert(std::fabs(actual.x - (1000 - 3 * (2 * i + 1))) < 0.002F);
            assert(std::fabs(actual.y - (2000 + 2 * (i + 1))) < 0.002F);
            assert(std::fabs(actual.z - (300 + 4 * (25 - i))) < 0.002F);
        }
    }
}

void TestAtomicInputChurnRejectsWithoutMixedPublication() {
    for (int field = 0; field < 6; ++field) {
        Fixture fixture;
        int mutation = 0;
        fixture.memory.after_read = [&](Address address) {
            if (address != kBones) return;
            ++mutation;
            switch (field) {
                case 0: fixture.memory.Put(kActor + 0xA8,
                    Vec3{kPosition.x + mutation, kPosition.y, kPosition.z}); break;
                case 1: fixture.memory.Put(kComponent + 0x1F0,
                    Vec3{kPosition.x + mutation, kPosition.y, kPosition.z}); break;
                case 2: fixture.memory.Put(kBones + 0x10, Vec3{float(mutation), 0, 0}); break;
                case 3: fixture.memory.Put(kActor + 0xCC, std::uint32_t{100} + mutation); break;
                case 4: {
                    const Address pointer = kComponent + 0x10000 * mutation;
                    fixture.memory.Put(kActor + 0x338, pointer);
                    fixture.memory.Put(pointer + 0x1F0, kPosition);
                    break;
                }
                case 5: fixture.memory.Put(kActor + 0xE20, kMesh + 0x10000 * mutation); break;
            }
        };
        fixture.Begin();
        const auto sample = fixture.provider.Read(kActor, kIdentity);
        assert(mutation == 2);
        assert(!sample.usable() && sample.entity.position_valid == 0 && sample.entity.bones_valid == 0);
        for (const auto& bone : sample.entity.bones) Expect(bone, {});
    }
}

void TestMasterPoseNeverUsesUnmappedChildBonesOrHistory() {
    for (bool warm : {false, true}) {
        Fixture fixture;
        if (warm) {
            fixture.Begin();
            assert(fixture.provider.Read(kActor, kIdentity).usable());
        }
        fixture.memory.Put(kMesh + 0x558, std::array<std::int32_t, 2>{42, 7});
        fixture.Begin(10);
        assert(!fixture.provider.Read(kActor, kIdentity).usable());
        fixture.memory.Put(kMesh + 0x558, std::array<std::int32_t, 2>{-1, 0});
        fixture.Missing();
        fixture.Begin(20);
        assert(!fixture.provider.Read(kActor, kIdentity).usable());
    }
}

void TestRepTickIsAnEpochBoundaryNotATimeout() {
    Fixture fixture;
    fixture.Begin();
    assert(fixture.provider.Read(kActor, kIdentity).usable());
    for (int second = 1; second <= 10; ++second) {
        const Vec3 mask{float(7000 * second), float(-8000 * second), float(3000 * second)};
        fixture.memory.Put(kActor + 0xA8, coordinate_recovery::add(kPosition, mask));
        fixture.Transform(kBones, mask, {1, 1, 1});
        for (std::size_t slot = 0; slot < fixture.mapping.indices.size(); ++slot) {
            const float i = static_cast<float>(slot);
            fixture.Transform(kBones + 48 * fixture.mapping.indices[slot],
                coordinate_recovery::add(mask, {i + 1, 2 * i + 1, 25 - i}), {1, 1, 1});
        }
        fixture.Begin(second * 1000);
        const auto sample = fixture.provider.Read(kActor, kIdentity);
        assert(sample.usable() && !sample.render_position_from_history);
        Expect(sample.entity.position, kPosition);
        Expect(sample.entity.bones[0], {1002, 2003, 400});
    }
    for (bool incomplete : {false, true}) {
        Fixture respawn;
        respawn.Begin();
        assert(respawn.provider.Read(kActor, kIdentity).usable());
        const Vec3 center{8000, 9000, 400};
        SetPose(respawn, center, center);
        respawn.memory.Put(kActor + 0xCC, std::uint32_t{0});
        if (incomplete) respawn.memory.denied.insert(kBones + 0x10);
        respawn.Begin(10);
        const auto sample = respawn.provider.Read(kActor, kIdentity);
        assert(sample.usable() == !incomplete);
        if (!incomplete) {
            assert(!sample.render_position_from_history);
            Expect(sample.entity.position, center);
        } else {
            respawn.memory.denied.clear();
            respawn.Begin(20);
            const auto recovered = respawn.provider.Read(kActor, kIdentity);
            assert(recovered.usable() && !recovered.render_position_from_history);
            Expect(recovered.entity.position, center);
        }
    }
}

void TestConfirmedMovementJumpStartsANewCacheEpoch() {
    Fixture fixture;
    SetPose(fixture, kPosition, kPosition);
    fixture.Begin();
    const auto original = fixture.provider.Read(kActor, kIdentity);
    const Vec3 jumped{kPosition.x + 2000, kPosition.y + 1000, kPosition.z};
    SetPose(fixture, jumped, jumped);
    fixture.Begin(10);
    const auto pending = fixture.provider.Read(kActor, kIdentity);
    assert(pending.usable() && pending.render_position_from_history);
    Expect(pending.entity.position, original.entity.position);
    const Vec3 confirmed{jumped.x + 4, jumped.y + 3, jumped.z};
    SetPose(fixture, confirmed, confirmed);
    fixture.Begin(17);
    const auto accepted = fixture.provider.Read(kActor, kIdentity);
    assert(accepted.usable() && !accepted.render_position_from_history);
    Expect(accepted.entity.position, confirmed);
    Expect(accepted.render_position, confirmed);
    Expect(accepted.entity.bones[0], {confirmed.x + 1, confirmed.y, confirmed.z + 85});
    fixture.Missing();
    fixture.Begin(137);
    assert(fixture.provider.Read(kActor, kIdentity).usable());
    fixture.Begin(138);
    assert(!fixture.provider.Read(kActor, kIdentity).usable());
}

void TestSingleJumpAndIncompleteReadCannotConfirm() {
    Fixture fixture;
    SetPose(fixture, kPosition, kPosition);
    fixture.Begin();
    assert(fixture.provider.Read(kActor, kIdentity).usable());
    const Vec3 jumped{kPosition.x + 2000, kPosition.y, kPosition.z};
    SetPose(fixture, jumped, jumped);
    fixture.Begin(10);
    assert(fixture.provider.Read(kActor, kIdentity).render_position_from_history);
    // Returning to the accepted location discards the unconfirmed excursion.
    SetPose(fixture, kPosition, kPosition);
    fixture.Begin(17);
    auto sample = fixture.provider.Read(kActor, kIdentity);
    assert(sample.usable() && !sample.render_position_from_history);
    Expect(sample.entity.position, kPosition);
    SetPose(fixture, jumped, jumped);
    fixture.Begin(24);
    sample = fixture.provider.Read(kActor, kIdentity);
    assert(sample.usable() && sample.render_position_from_history);
    Expect(sample.entity.position, kPosition);
    // A broken acquisition between the two candidates cancels confirmation.
    fixture.Missing();
    fixture.Begin(31);
    assert(fixture.provider.Read(kActor, kIdentity).render_position_from_history);
    fixture.memory.denied.clear();
    fixture.Begin(38);
    sample = fixture.provider.Read(kActor, kIdentity);
    assert(sample.usable() && sample.render_position_from_history);
    Expect(sample.entity.position, kPosition);
    fixture.Begin(45);
    sample = fixture.provider.Read(kActor, kIdentity);
    assert(sample.usable() && !sample.render_position_from_history);
    Expect(sample.entity.position, jumped);
}

void TestDisagreeingOrOldCandidatesCannotExtendHistory() {
    Fixture fixture;
    SetPose(fixture, kPosition, kPosition);
    fixture.Begin();
    assert(fixture.provider.Read(kActor, kIdentity).usable());
    int i = 0;
    for (const int time : {10, 70, 121, 180}) {
        const Vec3 candidate{kPosition.x + 2000 * (++i), kPosition.y, kPosition.z};
        SetPose(fixture, candidate, candidate);
        fixture.Begin(time);
        const auto sample = fixture.provider.Read(kActor, kIdentity);
        assert(sample.usable() == (time <= 120));
        if (sample.usable()) {
            assert(sample.render_position_from_history);
            Expect(sample.entity.position, kPosition);
        }
    }
    Fixture stale;
    SetPose(stale, kPosition, kPosition);
    stale.Begin();
    assert(stale.provider.Read(kActor, kIdentity).usable());
    const Vec3 candidate{kPosition.x + 2000, kPosition.y, kPosition.z};
    SetPose(stale, candidate, candidate);
    stale.Begin(10);
    assert(stale.provider.Read(kActor, kIdentity).render_position_from_history);
    stale.Begin(10); // A second call at the same clock cannot confirm motion.
    assert(stale.provider.Read(kActor, kIdentity).render_position_from_history);
    stale.Begin(131); // The prior candidate is now beyond the short window.
    assert(!stale.provider.Read(kActor, kIdentity).usable());
    stale.Begin(138);
    const auto confirmed = stale.provider.Read(kActor, kIdentity);
    assert(confirmed.usable() && !confirmed.render_position_from_history);
    Expect(confirmed.entity.position, candidate);
}

void TestPendingJumpDoesNotCrossLifetimeBoundaries() {
    for (int boundary = 0; boundary < 5; ++boundary) {
        Fixture fixture;
        SetPose(fixture, kPosition, kPosition);
        fixture.Begin();
        assert(fixture.provider.Read(kActor, kIdentity).usable());
        const Vec3 candidate{kPosition.x + 2000, kPosition.y, kPosition.z};
        SetPose(fixture, candidate, candidate);
        fixture.Begin(10);
        assert(fixture.provider.Read(kActor, kIdentity).render_position_from_history);
        auto identity = kIdentity;
        switch (boundary) {
            case 0: ++fixture.context.world; break;
            case 1: ++identity.health_component; break;
            case 2: ++fixture.mapping.skeletal_mesh; break;
            case 3: fixture.memory.Put(kActor + 0xCC, std::uint32_t{0}); break;
            case 4: fixture.provider.Forget(kActor); break;
        }
        fixture.Missing();
        fixture.Begin(17);
        assert(!fixture.provider.Read(kActor, identity).usable());
        fixture.memory.denied.clear();
        fixture.Begin(24);
        const auto fresh = fixture.provider.Read(kActor, identity);
        assert(fresh.usable() && !fresh.render_position_from_history);
        Expect(fresh.entity.position, candidate);
    }
}

} // namespace

void TestUnsetSpawnPositionDoesNotPublishOrRecoverOldPose() {
    Fixture fixture;
    fixture.Begin();
    assert(fixture.provider.Read(kActor, kIdentity).usable());
    fixture.memory.Put(kActor + 0xA8, Vec3{});
    fixture.memory.Put(kComponent + 0x1F0, Vec3{});
    fixture.Transform(kMesh + 0x1E0, {}, {2, 3, 4});
    fixture.Begin(10);
    const auto unset = fixture.provider.Read(kActor, kIdentity);
    assert(!unset.usable() && !unset.render_position_from_history);
    Vec3 anchor{1, 2, 3};
    Address mesh = 7;
    assert(!codv::top_pro::ReadFreshAnchor(
        [&](Address a, void* p, std::size_t n) { return fixture.memory.Read(a, p, n); },
        kActor, anchor, mesh));
    Expect(anchor, {});
    fixture.Missing();
    fixture.Begin(20);
    assert(!fixture.provider.Read(kActor, kIdentity).usable());
}

int main() {
    TestUnsetSpawnPositionDoesNotPublishOrRecoverOldPose();
    TestConfirmedMovementJumpStartsANewCacheEpoch();
    TestSingleJumpAndIncompleteReadCannotConfirm();
    TestDisagreeingOrOldCandidatesCannotExtendHistory();
    TestPendingJumpDoesNotCrossLifetimeBoundaries();
    TestCommonMaskAndSentinelRecoverBeforeRotateScale();
    TestAtomicInputChurnRejectsWithoutMixedPublication();
    TestMasterPoseNeverUsesUnmappedChildBonesOrHistory();
    TestRepTickIsAnEpochBoundaryNotATimeout();
    TestActiveBufferOneUsedBySelectionAndSampling();
    TestInvalidReadIndexDoesNotFallBackToBankZero();
    TestReadBufferSwitchRetriesConsistentPose();
    TestHeaderAndRevisionChangesRetryWithoutMixedBones();
    TestComponentChangesRetryWithoutMixedPose();
    TestPersistentBufferChurnIsBoundedAndNeverPublishesResidual();
    TestLayoutAndMemoization();
    TestRecoveryWindowAndColdFailure();
    TestFreshBonesCannotRefreshAnIncompletePose();
    TestJumpAndLocalSuppression();
    TestContextAndInvalidContext();
    TestActorLifetimeAndReset();
    TestMeshLifetimeReset();
    TestPublicationFiniteGate();
    TestMaleAndFemaleSemanticSlots();
    TestRigIdentityChangesDropHistoryAndMemo();
    TestInvalidMappingNeverUsesFixedBonesOrHistory();
    TestObservedUndergroundBonesAreNotPublished();
    TestRenderOriginUsesSameTransformForEachPose();
    TestRenderOriginFollowsRepairedCenterWithoutExtendingWindow();
    TestFreshBonesUpdateOriginAgainstRecoveredCenter();
    TestRejectedTransformCannotReplaceOrRefreshOrigin();
    TestInvalidOriginCannotBeAcceptedDespiteCompensatedBones();
    TestOriginDoesNotCrossAssetChanges();
    std::puts("Recovered coordinate provider: all integration checks passed");
}
