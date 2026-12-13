#pragma once

#include <cstdint>

namespace codv::aim::recoil {

// Values from the current reader snapshot; this helper performs no driver I/O.
struct RecoilInputs {
    uintptr_t pawn = 0;
    int weapon_id = 0;
    int aiming_state = 0;
    float base0 = 0.f;
    float base1 = 0.f;
    float extra = 0.f;
};

struct WeaponRecoilEntry {
    int weapon_id;
    const char* display_name;
    float table_pitch;
    float table_yaw;
};

// The ten entries are overrides, NOT a whitelist. Other IDs use {1.5, 0}.
int FindWeaponRecoilIndex(int weapon_id);
WeaponRecoilEntry LookupWeaponRecoil(int weapon_id);

// Fuzz 0x7d5096b5d0 arithmetic/branches, receiving viewport half-width / half-height.
// See artifacts/fuzz-recoil-port-20261015 for the instruction oracle and limits.
void ComputeRecoilScreenOffset(const RecoilInputs& in, bool enabled, bool y_only,
                              float fov_deg, float half_w, float half_h,
                              float& out_screen_x, float& out_screen_y);

// Existing Titan gyro adapter, not an additional function found in the sample.
// Shares input correction with the projection helper; no strength gain here.
void ComputeRecoilAngleOffset(const RecoilInputs& in,
                             float& out_yaw, float& out_pitch);

} // namespace codv::aim::recoil
