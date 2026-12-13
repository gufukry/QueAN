// Uses the shared memory fixture and the production publisher extracted by the runner.
void ExpectPublished(const Sample& sample) {
    assert(sample.usable());
    const auto published = Publish(sample);
    assert(published.ok && published.bones.bHasAny);
    assert(published.mesh == sample.mesh);
    assert(published.source != EPositionSource::None);
    assert(published.position.x == sample.render_position.x);
    assert(published.position.y == sample.render_position.y);
    assert(published.position.z == sample.render_position.z);
    for (int slot = 0; slot < BoneSlotCount; ++slot) {
        assert(published.bones.IsValid(slot));
        const auto* bone = published.bones.GetBonePtr(slot);
        const auto& expected = sample.entity.bones[slot];
        assert(bone && bone->IsFinite());
        assert(bone->x == expected.x && bone->y == expected.y && bone->z == expected.z);
    }
}

void ExpectHidden(const Sample& sample) {
    assert(!sample.usable());
    const auto published = Publish(sample);
    assert(!published.ok && published.bones.IsEmpty());
    assert(published.source == EPositionSource::None);
}

void TestRepeatedDropoutAndRestore(bool bones_only) {
    Fixture fixture;
    fixture.Begin();
    ExpectPublished(fixture.provider.Read(kActor, kIdentity));
    std::int64_t elapsed = 0;
    for (int cycle = 0; cycle < 20; ++cycle) {
        if (bones_only) {
            fixture.memory.denied.insert(kBones + 48 * kFemaleIndices[0]);
        } else {
            fixture.Missing();
        }
        fixture.Begin(elapsed + 80);
        const auto& warm = fixture.provider.Read(kActor, kIdentity);
        ExpectPublished(warm);
        assert(warm.render_position_from_history);
        fixture.Begin(elapsed + 129);
        ExpectHidden(fixture.provider.Read(kActor, kIdentity));
        fixture.Begin(elapsed + 2000);
        ExpectHidden(fixture.provider.Read(kActor, kIdentity));
        fixture.memory.denied.clear();
        elapsed += 2008;
        fixture.Begin(elapsed);
        const auto& restored = fixture.provider.Read(kActor, kIdentity);
        ExpectPublished(restored);
        assert(!restored.render_position_from_history);
        Expect(restored.entity.position, kPosition);
    }
    std::printf("PASS: %s, 20 expired dropouts restored all 15 published bones\n",
                bones_only ? "bone read failure" : "position/transform read failure");
}

void TestMappingAndLifetimeRestore() {
    Fixture fixture;
    fixture.Begin();
    ExpectPublished(fixture.provider.Read(kActor, kIdentity));
    fixture.mapping.valid = false;
    fixture.Begin(8);
    ExpectHidden(fixture.provider.Read(kActor, kIdentity));
    fixture.mapping.valid = true;
    fixture.Begin(16);
    ExpectPublished(fixture.provider.Read(kActor, kIdentity));

    const ActorIdentity next_identity{kIdentity.class_address, kIdentity.health_component + 8};
    fixture.Missing();
    fixture.Begin(24);
    ExpectHidden(fixture.provider.Read(kActor, next_identity));
    fixture.memory.denied.clear();
    fixture.Begin(32);
    ExpectPublished(fixture.provider.Read(kActor, next_identity));

    fixture.context.world += 0x1000;
    fixture.Missing();
    fixture.Begin(40);
    ExpectHidden(fixture.provider.Read(kActor, next_identity));
    fixture.memory.denied.clear();
    fixture.Begin(48);
    ExpectPublished(fixture.provider.Read(kActor, next_identity));

    fixture.provider.Forget(kActor);
    fixture.Missing();
    fixture.Begin(56);
    ExpectHidden(fixture.provider.Read(kActor, next_identity));
    fixture.memory.denied.clear();
    fixture.Begin(64);
    ExpectPublished(fixture.provider.Read(kActor, next_identity));
    std::puts("PASS: mapping, identity, world and actor eviction recover without stale publication");
}

void TestReaderAndSnapshotResume() {
    Fixture fixture;
    FSelfData self{};
    self.bValid = true;
    self.TeamId = 1;
    std::unordered_map<uintptr_t, FCharacterData> actors;
    auto& actor = actors[kActor];
    actor.Address = kActor;
    actor.CurrentHp = 100;
    actor.bHealthReadValid = true;
    actor.TeamId = 2;
    Snapshot snapshot;
    const auto update = [&](bool expected_ready) {
        ApplyToCharacter(fixture.provider.Read(kActor, kIdentity), actor);
        Capture(actors, snapshot);
        assert(snapshot.Characters.size() == 1);
        const auto& rendered = snapshot.Characters.front();
        assert(titan::codv::BuildTargetRuntimeState(actor, self).Ready() == expected_ready);
        assert(titan::codv::BuildTargetRuntimeState(rendered, self).Ready() == expected_ready);
        if (expected_ready) {
            for (int slot = 0; slot < BoneSlotCount; ++slot) {
                assert(rendered.BonePositions.IsValid(slot));
                assert(*rendered.BonePositions.GetBonePtr(slot) == *actor.BonePositions.GetBonePtr(slot));
            }
        }
    };
    fixture.Begin();
    update(true);
    fixture.Missing();
    fixture.Begin(80);
    update(true);
    fixture.Begin(129);
    update(false);
    fixture.Begin(2000);
    update(false);
    fixture.memory.denied.clear();
    fixture.Begin(2008);
    update(true);

    actor.PlayerName = "previous actor";
    Capture(actors, snapshot);
    actor.PlayerName.clear();
    actor.BonePositions = {};
    Capture(actors, snapshot);
    assert(snapshot.Characters.front().PlayerName.empty());
    assert(snapshot.Characters.front().BonePositions.IsEmpty());
    fixture.Begin(2016);
    update(true);
    std::puts("PASS: real reader writeback, reused snapshot slots and render/control eligibility recover");
}
} // namespace

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    TestRepeatedDropoutAndRestore(false);
    TestRepeatedDropoutAndRestore(true);
    TestMappingAndLifetimeRestore();
    TestReaderAndSnapshotResume();
    std::puts("PASS: provider-to-reader publication recovery checks");
}
