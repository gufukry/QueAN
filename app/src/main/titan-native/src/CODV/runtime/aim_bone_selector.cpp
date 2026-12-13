#include "aim_bone_selector.h"

#include <cmath>

namespace titan::codv {
namespace {

const Vector3* ValidBonePtr(const FBonePositions& bones, int slot) {
    if (!bones.IsValid(slot)) {
        return nullptr;
    }
    const Vector3* bone = bones.GetBonePtr(slot);
    return (bone && bone->IsFinite()) ? bone : nullptr;
}

AimPointSelection FromBonePtr(const Vector3* bone) {
    if (bone && bone->IsFinite()) {
        return {*bone, true};
    }
    return {};
}

AimPointSelection SelectHeadPoint(const FBonePositions& bones) {
    return FromBonePtr(ValidBonePtr(bones, 0));
}

AimPointSelection SelectNeckPoint(const FBonePositions& bones) {
    return FromBonePtr(ValidBonePtr(bones, 1));
}

AimPointSelection SelectChestPoint(const FBonePositions& bones) {
    const Vector3* neck = ValidBonePtr(bones, 1);
    const Vector3* pelvis = ValidBonePtr(bones, 2);
    if (neck && pelvis) {
        return {*neck * 0.7f + *pelvis * 0.3f, true};
    }
    return {}; // A missing chest estimate must not silently select a disabled neck/pelvis.
}

bool IsNearestPartIndex(int part) {
    return part >= 0 && part < kAimPartCount;
}

bool IsScreenPointInside(float sx, float sy, float screen_w, float screen_h) {
    return std::isfinite(sx) && std::isfinite(sy) &&
           sx >= 0.0f && sy >= 0.0f &&
           sx <= screen_w && sy <= screen_h;
}

} // namespace

AimPointSelection SelectAimPart(const FBonePositions& bones, int part) {
    static_assert(kAimPartCount == BoneSlotCount + 1);
    if (!IsNearestPartIndex(part)) return {};
    AimPointSelection selected = part == kAimPartChest
        ? SelectChestPoint(bones) : FromBonePtr(ValidBonePtr(bones, AimPartBoneSlot(part)));
    if (selected.valid) selected.nearest_part = part;
    return selected;
}

AimPointSelection SelectAimPoint(const FBonePositions& bones, EAimBone bone) {
    switch (bone) {
        case EAimBone::Head:
        case EAimBone::ForceHead:
            return SelectHeadPoint(bones);
        case EAimBone::Neck:
            return SelectNeckPoint(bones);
        case EAimBone::Chest:
            return SelectChestPoint(bones);
        case EAimBone::Nearest:
            return {};
    }
    return {};
}

AimPointSelection SelectAimPoint(const FCharacterData& cd, EAimBone bone) {
    return SelectAimPoint(cd.BonePositions, bone);
}

bool ProjectWorldToScreenCamera(const FCameraProjection& camera,
                                const Vector3& world,
                                float screen_w,
                                float screen_h,
                                float& out_x,
                                float& out_y) {
    const FWorldToScreenExResult projected =
        WorldToScreenCameraEx(world, camera, screen_w, screen_h, 0.0f);
    if (!projected.bFinite || projected.bBehind) {
        return false;
    }
    out_x = projected.ScreenX;
    out_y = projected.ScreenY;
    return true;
}

bool ProjectWorldToScreenApprox(const FSelfData& self,
                                const Vector3& world,
                                float angle_per_px,
                                float screen_w,
                                float screen_h,
                                float& out_x,
                                float& out_y) {
    if (!self.bCameraValid || !world.IsFinite()) return false;
    const FRotator target = VectorToRotator(world - self.CameraLocation);
    const float yaw = DeltaAngleDeg(target.Yaw, self.CameraYaw);
    const float pitch = DeltaAngleDeg(target.Pitch, self.CameraPitch);
    out_x = screen_w * 0.5f + yaw / angle_per_px;
    out_y = screen_h * 0.5f - pitch / angle_per_px;
    return std::isfinite(out_x) && std::isfinite(out_y);
}

bool ProjectWorldToScreenForGate(const FSelfData& self,
                                 const FCameraProjection& camera,
                                 const Vector3& world,
                                 float angle_per_px,
                                 float screen_w,
                                 float screen_h,
                                 float& out_x,
                                 float& out_y) {
    if (camera.bValid) {
        return ProjectWorldToScreenCamera(camera, world, screen_w, screen_h, out_x, out_y);
    }
    return ProjectWorldToScreenApprox(self, world, angle_per_px, screen_w, screen_h, out_x, out_y);
}

AimPointSelection SelectNearestScreenAimPoint(const FSelfData& self,
                                              const FCameraProjection& camera,
                                              const FBonePositions& bones,
                                              float angle_per_px,
                                              float screen_w,
                                              float screen_h,
                                              float center_x,
                                              float center_y,
                                              int locked_part,
                                              int allowed_parts) {
    auto projected_distance = [&](const AimPointSelection& point, float& out_dist_sq) {
        if (!point.valid || !point.world.IsFinite()) {
            return false;
        }
        float sx = 0.0f;
        float sy = 0.0f;
        if (!ProjectWorldToScreenForGate(self, camera, point.world, angle_per_px, screen_w, screen_h, sx, sy)) {
            return false;
        }
        if (!IsScreenPointInside(sx, sy, screen_w, screen_h)) {
            return false;
        }
        const float dx = sx - center_x;
        const float dy = sy - center_y;
        out_dist_sq = dx * dx + dy * dy;
        return true;
    };

    if (IsNearestPartIndex(locked_part) && (allowed_parts & (1 << locked_part))) {
        AimPointSelection locked = SelectAimPart(bones, locked_part);
        float ignored = 0.0f;
        if (projected_distance(locked, ignored)) {
            return locked;
        }
    }

    AimPointSelection best{};
    float best_dist_sq = 0.0f;
    for (int part = 0; part < kAimPartCount; ++part) {
        if (!(allowed_parts & (1 << part))) continue;
        AimPointSelection candidate = SelectAimPart(bones, part);
        float dist_sq = 0.0f;
        if (!projected_distance(candidate, dist_sq)) {
            continue;
        }
        if (!best.valid || dist_sq < best_dist_sq) {
            best = candidate;
            best_dist_sq = dist_sq;
        }
    }
    return best;
}

AimPointSelection SelectNearestScreenAimPoint(const FSelfData& self,
                                              const FCameraProjection& camera,
                                              const FCharacterData& cd,
                                              float angle_per_px,
                                              float screen_w,
                                              float screen_h,
                                              float center_x,
                                              float center_y,
                                              int locked_part,
                                              int allowed_parts) {
    AimPointSelection selected =
        SelectNearestScreenAimPoint(self, camera, cd.BonePositions, angle_per_px,
                                    screen_w, screen_h, center_x, center_y, locked_part, allowed_parts);
    return selected;
}

} // namespace titan::codv
