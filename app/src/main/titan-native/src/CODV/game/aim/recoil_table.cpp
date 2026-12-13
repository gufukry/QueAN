#include "recoil_table.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace codv::aim::recoil {
namespace {

// Fuzz table @0x7d507bcc80. Names follow the project's id_catalog.cpp.
constexpr WeaponRecoilEntry kRecoilTable[] = {
    {10103, "狂怒", 1.30f, 0.90f},
    {10201, "蜂刺", 1.20f, 0.90f},
    {10202, "骇灵", 1.60f, 0.90f},
    {10401, "燎犬", 1.00f, 0.70f},
    {10403, "幻影", 1.80f, 1.50f},
    {10404, "狂徒", 1.80f, 1.00f},
    {10601, "战神", 1.25f, 2.00f},
    {10602, "奥丁", 1.50f, 0.75f},
    {10105, "正义", 1.50f, 1.20f},
    {10402, "戊卫", 1.50f, 1.20f},
};

struct CorrectedRecoil {
    float pitch;
    float base0;
    float base1;
};

CorrectedRecoil CorrectRecoil(const RecoilInputs& in) {
    const auto table = LookupWeaponRecoil(in.weapon_id);
    float base0 = in.base0;
    float base1 = in.base1;
    if (!std::isfinite(base0) || !std::isfinite(base1)) {
        base0 = 0.f;
        base1 = 0.f;
    }
    const float extra = std::isfinite(in.extra) ? std::clamp(in.extra, -5.f, 5.f) : 0.f;
    // Exact sample comparison; do not change the reader's general ADS semantics.
    if (in.aiming_state == 0x100) {
        const float sum = extra + table.table_yaw;
        if (sum != 0.f) base0 = sum + base0;
    }
    return {table.table_pitch, base0, base1};
}

} // namespace

int FindWeaponRecoilIndex(int weapon_id) {
    for (size_t i = 0; i < sizeof(kRecoilTable) / sizeof(kRecoilTable[0]); ++i) {
        if (kRecoilTable[i].weapon_id == weapon_id) return static_cast<int>(i);
    }
    return -1;
}

WeaponRecoilEntry LookupWeaponRecoil(int weapon_id) {
    const int index = FindWeaponRecoilIndex(weapon_id);
    if (index >= 0) return kRecoilTable[index];
    return {weapon_id, nullptr, 1.5f, 0.f};
}

void ComputeRecoilScreenOffset(const RecoilInputs& in, bool enabled, bool y_only,
                              float fov_deg, float half_w, float half_h,
                              float& out_screen_x, float& out_screen_y) {
    out_screen_x = 0.f;
    out_screen_y = 0.f;
    if (!enabled || !in.pawn) return;
    if (!std::isfinite(fov_deg) || !std::isfinite(half_w) || !std::isfinite(half_h) ||
        fov_deg <= 1.f || fov_deg >= 179.f || half_w <= 0.f || half_h <= 0.f) return;

    const auto recoil = CorrectRecoil(in);
    // Exact instruction bits 0x3c0efa35 / 0x3c8efa35, NOT IDA's rounded decimals.
    const float tangent = tanf(fov_deg * 0x1.1df46ap-7f);
    if (!std::isfinite(tangent) || fabsf(tangent) <= 1e-6f) return;
    const float scale = (half_w / tangent) * 0x1.1df46ap-6f;
    out_screen_x = recoil.pitch * (scale * recoil.base1);
    out_screen_y = recoil.pitch * -(recoil.base0 * scale);
    if (!std::isfinite(out_screen_x) || !std::isfinite(out_screen_y)) {
        out_screen_x = 0.f;
        out_screen_y = 0.f;
    }
    if (y_only) out_screen_x = 0.f;
}

void ComputeRecoilAngleOffset(const RecoilInputs& in,
                             float& out_yaw, float& out_pitch) {
    out_yaw = 0.f;
    out_pitch = 0.f;
    if (!in.pawn) return;
    const auto recoil = CorrectRecoil(in);
    out_yaw = -(recoil.pitch * recoil.base1);
    out_pitch = -(recoil.pitch * recoil.base0);
    if (!std::isfinite(out_yaw) || !std::isfinite(out_pitch)) {
        out_yaw = 0.f;
        out_pitch = 0.f;
    }
}

} // namespace codv::aim::recoil
