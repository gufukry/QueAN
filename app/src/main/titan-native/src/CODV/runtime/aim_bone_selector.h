#pragma once

#include "../game/types.h"
#include "../state/cheat_state.h"
#include "../utils/game_math.h"

namespace titan::codv {

struct AimPointSelection {
    Vector3 world{};
    bool valid = false;
    int nearest_part = -1;
};

AimPointSelection SelectAimPoint(const FCharacterData& cd, EAimBone bone);
AimPointSelection SelectAimPoint(const FBonePositions& bones, EAimBone bone);
AimPointSelection SelectAimPart(const FBonePositions& bones, int part);
AimPointSelection SelectNearestScreenAimPoint(const FSelfData& self,
                                              const FCameraProjection& camera,
                                              const FCharacterData& cd,
                                              float angle_per_px,
                                              float screen_w,
                                              float screen_h,
                                              float center_x,
                                              float center_y,
                                              int locked_part = -1,
                                              int allowed_parts = kAimPartsMask);
AimPointSelection SelectNearestScreenAimPoint(const FSelfData& self,
                                              const FCameraProjection& camera,
                                              const FBonePositions& bones,
                                              float angle_per_px,
                                              float screen_w,
                                              float screen_h,
                                              float center_x,
                                              float center_y,
                                              int locked_part = -1,
                                              int allowed_parts = kAimPartsMask);
bool ProjectWorldToScreenForGate(const FSelfData& self,
                                 const FCameraProjection& camera,
                                 const Vector3& world,
                                 float angle_per_px,
                                 float screen_w,
                                 float screen_h,
                                 float& out_x,
                                 float& out_y);

} // namespace titan::codv
