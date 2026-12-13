// Included after the host adapters and extracted production control functions.
namespace {
constexpr uintptr_t kA = 0x50000000;
constexpr uintptr_t kB = 0x60000000;
int checks = 0;
int failures = 0;

void Check(bool ok, const char* message) {
    ++checks;
    if (!ok) {
        ++failures;
        std::printf("FAIL: %s\n", message);
    }
}

bool OutputNonzero() {
    return titan::driver::last_x != 0 || titan::driver::last_y != 0;
}

void TestExpiredLock(float grace, bool fire_only, bool touch_key) {
    Fixture f;
    f.aim.target_dropout_grace_ms = grace;
    if (fire_only) {
        f.aim.aim_trigger = EAimTriggerMode::FireOnly;
        f.reader.self.bFiring = true;
    }
    f.reader.chars[kA] = MakeCharacter(kA, 0);
    Check(f.tick(!touch_key), "baseline target A must be selected");
    if (touch_key) {
        f.config.touch.enabled = true;
        f.config.gyro.enabled = false;
        g_control.touch_target_key = MakeAimTargetKey(1, kA);
    } else {
        Check(OutputNonzero(), "baseline gyro output must be nonzero");
    }
    f.reader.chars[kA] = MakeCharacter(kA, 600);
    f.reader.chars[kB] = MakeCharacter(kB, 100);
    int first_ms = 0;
    for (int elapsed = 8; elapsed <= 5000; elapsed += 8) {
        now_ms += 8;
        if (f.tick(!touch_key) && first_ms == 0) {
            first_ms = elapsed;
            Check(f.decision.target_key == MakeAimTargetKey(1, kB),
                  "reacquisition must choose the in-radius target B");
            if (touch_key) g_control.touch_target_key = f.decision.target_key;
        }
    }
    std::printf("EXPIRED_LOCK grace_ms=%.0f fire_only=%d touch_key=%d recovered_ms=%d\n",
                grace, fire_only, touch_key, first_ms);
    // Protection is temporarily disabled, regardless of its persisted setting.
    // The first invalid sample releases the old key; the next can rank B.
    Check(first_ms > 0 && first_ms <= 16,
          "an invalid old target must be released without dropout grace");
    if (!touch_key) Check(OutputNonzero(), "gyro output must resume after reacquisition");
}

void TestValidRetentionAndDisabledGrace() {
    Fixture f;
    f.reader.chars[kA] = MakeCharacter(kA, 120);
    Check(f.tick(), "retention baseline A");
    f.reader.chars[kB] = MakeCharacter(kB, 75);
    for (int i = 0; i < 20; ++i) {
        now_ms += 8;
        Check(f.tick() && f.decision.target_key == MakeAimTargetKey(1, kA),
              "a still-valid lock must not jump to a closer off-box challenger");
    }
    f.reader.chars[kA].bPositionValid = false;
    now_ms += 8;
    Check(!f.tick() && !OutputNonzero(),
          "an invalid sample must still suppress output");
    Check(g_control.aim_target_key == 0 && g_control.target_hold_last_valid_ms == 0,
          "disabled grace must immediately release the invalid old key");
    now_ms += 8;
    Check(f.tick() && f.decision.target_key == MakeAimTargetKey(1, kB),
          "a valid challenger must not wait for the saved grace period");
}

void TestExplicitBoxSwitch() {
    for (bool box_aim : {false, true}) {
        Fixture f;
        f.aim.box_aim = box_aim;
        f.reader.chars[kA] = MakeCharacter(kA, 0);
        Check(f.tick(), "explicit switch baseline A");
        f.reader.chars[kA] = MakeCharacter(kA, 600);
        f.reader.chars[kB] = MakeCharacter(kB, 0);
        now_ms += 8;
        Check(f.tick() && f.decision.target_key == MakeAimTargetKey(1, kB),
              "explicit entry into B's box must not wait for read-dropout grace");
    }
    Fixture box;
    box.aim.box_aim = true;
    box.reader.chars[kA] = MakeCharacter(kA, 0);
    Check(box.tick(), "box-aim baseline");
    box.reader.chars[kA] = MakeCharacter(kA, 600);
    box.reader.chars[kB] = MakeCharacter(kB, 100);
    for (int i = 0; i < 70; ++i) {
        now_ms += 8;
        Check(!box.tick(), "box aim must not acquire a target outside its box");
    }
    Check(g_control.aim_target_key == 0, "an invalid box-aim lock must expire");
    box.reader.chars[kB] = MakeCharacter(kB, 0);
    now_ms += 8;
    Check(box.tick(), "box aim must recover on a later valid box entry");
}

void TestRejectAndRecover() {
    for (int reason = 0; reason < 8; ++reason) {
        Fixture f;
        f.reader.chars[kA] = MakeCharacter(kA, 100);
        Check(f.tick(), "rejection baseline A");
        auto& actor = f.reader.chars[kA];
        switch (reason) {
        case 0: actor.CurrentHp = 0; break;
        case 1: actor.TeamId = 1; break;
        case 2: actor.bHealthReadValid = false; break;
        case 3: actor.bAimExcludedByState = true; break;
        case 4: actor.bUltimateRouteSignal = true; break;
        case 5: actor.bPositionValid = false; break;
        case 6: actor.BonePositions = {}; break;
        case 7: f.reader.chars.clear(); break;
        }
        now_ms += 8;
        Check(!f.tick() && !OutputNonzero(), "an invalid/dead/team/skill target must produce no output");
        f.reader.chars[kA] = MakeCharacter(kA, 100);
        now_ms += 8;
        Check(f.tick() && OutputNonzero(), "a recovered eligible target must immediately resume output");
    }
}

void TestLosTransitions() {
    Fixture f;
    f.aim.cover_no_aim = true;
    f.config.player.cover_render_mode = ECoverRenderMode::Physx;
    f.config.physx.enabled = f.config.physx.use_line_of_sight = true;
    auto& scene = codv::visibility::SceneManager::Instance();
    scene.ready = scene.blocked = true;
    f.reader.chars[kA] = MakeCharacter(kA, 100);
    Check(!f.tick(), "fully blocked actor must not be selected");
    for (int i = 0; i < 4; ++i) {
        scene.blocked = false;
        now_ms += 8;
        Check(f.tick() && OutputNonzero(), "blocked-to-clear transition must recover on the next sample");
        scene.blocked = true;
        now_ms += 8;
        Check(!f.tick() && !OutputNonzero(), "clear-to-blocked transition must stop output");
    }
    auto& actor = f.reader.chars[kA];
    actor.BonePositions.Neck = {1000, 100, 120};
    actor.BonePositions.bSlotValid[1] = true;
    scene.one_clear_bone = true;
    scene.clear_bone = actor.BonePositions.Neck;
    now_ms += 8;
    Check(!f.tick(), "head-only selection must not fall back to a disabled neck");
    f.aim.aim_bone = EAimBone::ForceHead;
    now_ms += 8;
    Check(f.tick(), "force-head selection must allow its existing any-visible-bone exception");
    scene.one_clear_bone = false;
    scene.available = false;
    now_ms += 8;
    Check(f.tick(), "an unavailable scene query must retain the existing fail-open contract");
    Check(scene.queries > 0, "LOS transitions must execute the real control LOS call chain");
}

void TestFinalDiagnosticAndLiveFire() {
    Fixture f;
    f.reader.chars[kA] = MakeCharacter(kA, 100);
    Check(f.tick(), "diagnostic success baseline");
    Check(last_target_diag.find("final=1") != std::string::npos,
          "target_diag final must match the successful returned decision");
    f.reader.chars.clear();
    now_ms += 1000;
    Check(!f.tick(), "diagnostic no-target baseline");
    Check(last_target_diag.find("final=0") != std::string::npos,
          "target_diag final must match the empty returned decision");

    Fixture firing;
    firing.aim.aim_trigger = EAimTriggerMode::FireOnly;
    firing.reader.self.bFiring = true;
    firing.drv.weapon_state = 0;
    firing.reader.chars[kB] = MakeCharacter(kB, 100);
    Check(firing.tick() && !OutputNonzero(), "a live non-firing byte must suppress gyro output");
    firing.drv.firing_read_ok = false;
    now_ms += 8;
    Check(firing.tick() && OutputNonzero(), "live read failure must retain the reader firing fallback");
}
void TestBackendReadinessRecovery() {
    Fixture f;
    f.reader.chars[kA] = MakeCharacter(kA, 100);
    titan::driver::backend.gyro_ready = false;
    Check(f.tick() && !OutputNonzero(), "unready driver must not inject");
    titan::driver::backend.gyro_ready = true;
    now_ms += 8;
    Check(f.tick() && OutputNonzero(), "ready driver must recover without toggling aim");
    titan::driver::gyro_write_ok = false;
    now_ms += 8;
    const int attempts = titan::driver::write_attempts;
    Check(f.tick() && titan::driver::write_attempts > attempts, "active path must attempt a driver write");
    titan::driver::gyro_write_ok = true;
    now_ms += 8;
    const int successful = titan::driver::nonzero_writes;
    Check(f.tick() && titan::driver::nonzero_writes > successful, "transient write failure must recover on next frame");
}

void TestCameraFailureAndRecovery() {
    Fixture f;
    f.reader.chars[kA] = MakeCharacter(kA, 100);
    Check(f.tick() && OutputNonzero(), "camera baseline");
    camera_read_ok = false;
    now_ms += 8;
    Check(f.tick() && !OutputNonzero(), "failed camera read must stop stale steering");
    camera_read_ok = true;
    now_ms += 8;
    Check(f.tick() && OutputNonzero(), "camera recovery must resume without changing target");
}

void TestPublishTimeoutAndRecovery() {
    Fixture f;
    f.reader.chars[kA] = MakeCharacter(kA, 100);
    Check(f.tick() && OutputNonzero(), "publish timeout baseline");
    now_ms += 201;
    Check(!RunGyroHiFreqTick(&f.drv) && !OutputNonzero(), "stale publication must stop output");
    now_ms += 8;
    Check(f.tick() && OutputNonzero(), "fresh publication must recover after timeout");
    g_gyro_reader_override = true;
    const int attempts = titan::driver::write_attempts;
    RunGyroHiFreqTick(&f.drv);
    Check(titan::driver::write_attempts == attempts, "reader override must prevent competing writes");
    g_gyro_reader_override = false;
    Check(RunGyroHiFreqTick(&f.drv) && titan::driver::write_attempts > attempts,
          "released reader override must resume current publication");
}

void TestStopFailureRetry() {
    Fixture f;
    f.reader.chars[kA] = MakeCharacter(kA, 100);
    Check(f.tick() && OutputNonzero(), "stop retry baseline");
    f.reader.chars.clear();
    titan::driver::gyro_stop_ok = false;
    now_ms += 8;
    f.tick();
    const int attempts = titan::driver::stop_attempts;
    titan::driver::gyro_stop_ok = true;
    RunGyroHiFreqTick(&f.drv);
    Check(titan::driver::stop_attempts > attempts && !OutputNonzero(),
          "failed stop must be retried on the next idle tick");
    f.reader.chars[kA] = MakeCharacter(kA, 100);
    now_ms += 8;
    Check(f.tick() && OutputNonzero(), "successful idle stop must not latch aim off");
}

void TestProductionCameraFallbackParity() {
    for (bool target_view : {false,true}) {
        Fixture f;
        f.reader.chars[kA]=MakeCharacter(kA,100);
        Check(f.tick()&&OutputNonzero(),"real POV read baseline must inject");
        CameraPOVBatched pov{};
        pov.location={0,0,90};pov.rotation={NAN,NAN,NAN};pov.fov=103;
        f.drv.store(CameraCacheAddress(),pov);
        const uintptr_t rotation_address=kController+(target_view?
            UE4::Offsets::APlayerController::TargetViewRotation:
            UE4::Offsets::APlayerController::ControlRotation);
        f.drv.store(rotation_address,FRotator{0,1.5f,0});
        FSelfData reader_camera{};
        Check(FDataReader::ReadCameraView(&f.drv,kController,kCameraManager,reader_camera)&&
              reader_camera.CameraYaw==1.5f,
              "reader must resolve current controller rotation when both POV rotations fail");
        f.drv.camera_reads.clear();
        now_ms+=8;
        Check(f.tick()&&OutputNonzero(),
              "gyro must retain output when the reader's live camera fallback is valid");
        Check(std::find(f.drv.camera_reads.begin(),f.drv.camera_reads.end(),rotation_address)!=
              f.drv.camera_reads.end(),
              "gyro must read live controller rotation, not reuse published angles");
        f.drv.camera_memory.erase(rotation_address);
        now_ms+=8;
        Check(f.tick()&&!OutputNonzero(),
              "all live rotations failing must still stop stale output");
        pov.rotation={0,0,0};
        f.drv.store(CameraCacheAddress(),pov);
        f.drv.camera_reads.clear();
        now_ms+=8;
        Check(f.tick()&&OutputNonzero(),
              "valid POV recovery must resume output without reconfiguration");
        Check(f.drv.camera_reads.size()==1&&f.drv.camera_reads.front()==CameraCacheAddress(),
              "valid primary POV must not add controller or secondary reads");
    }
}
} // namespace

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    for (float grace : {0.0f, 250.0f, 500.0f}) {
        TestExpiredLock(grace, false, false);
        TestExpiredLock(grace, true, false);
        TestExpiredLock(grace, false, true);
    }
    TestValidRetentionAndDisabledGrace();
    TestExplicitBoxSwitch();
    TestRejectAndRecover();
    TestLosTransitions();
    TestFinalDiagnosticAndLiveFire();
    TestBackendReadinessRecovery();
    TestCameraFailureAndRecovery();
    TestPublishTimeoutAndRecovery();
    TestStopFailureRetry();
    TestProductionCameraFallbackParity();
    std::printf("CONTROL_REGRESSION checks=%d failures=%d\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
