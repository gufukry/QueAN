#include "esp_projection.h"
#include "../runtime/driver_diagnostics.h"

#include "Android_draw/esp.h"
#include "esp_assets.h"
#include "spike_draw.h"
#include "spike_layout.h"
#include "../runtime/overlay_config_state.h"
#include "Android_draw/draw.h"
#include "../../Android_draw/ui/ui_common.h"
#include "player_box_geometry.h"
#include "utils/color_util.h"
#include "utils/game_math.h"

#include "../game/item_catalog.h"
#include "../game/ue4/UE4Offsets.h"
#include "../game/game_state.h"
#include "../game/physx_bridge/PhysxBridge.h"
#include "../game/target_runtime_state.h"
#include "../game/visibility/los_cache.h"
#include "../game/visibility/visible_scene.h"

#include "ImGui/imgui.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>

namespace titan::codv {
namespace {

// === Saved IDA evidence exported from anonx_320000000.bin ===
//
// Ray engine: sub_48AD8C → SceneRange → HeightField → DynamicRigid.
// geomID != -1 blocks; missing scenes / invalid input fail-open (visible).
//
// ESP cover-color path (PopulateWorldActors) is NOT single-endpoint only:
//
//   0x4c4338  BL sub_48AD8C   ; endpoint A
//   0x4c433c  TBNZ W0,#0, loc_4C4364   ; if CLEAR → set visible, done
//   0x4c435c  BL sub_48AD8C   ; endpoint B (only if A blocked)
//   0x4c4360  TBZ  W0,#0, loc_4C436C   ; if B also BLOCKED → stay covered
//   0x4c4364  STRB #1, visible         ; A or B clear → 掩体前
//
// So cover coloring is **OR of two world endpoints**: any clear ⇒ visible.
// The target dataflow is exact: 0x4c1c48 stores the bone-output base as
// var_D20+0xC. Therefore 0x4c4324 reads output slot 0 (Head), while
// 0x4c4348 reads base+0x18, output slot 2 (Pelvis). The missing-bone paths at
// 0x4c205c and 0x4c20b0 use the actor root directly.
//
// 返回 true = 射线真的跑了(对方 fn_00180560288 的 `ok` 位); *out_clear = 可见。
// 两者分开是因为 los_cache 对"没跑成"和"跑了且可见"的处置不同: 前者 10ms 后重试,
// 后者才写进缓存压 50~70ms。合成一个 bool 就分不出来了。
bool RenderQueryLineOfSight(const FRenderCharacterData& cd,
                            const Vector3& origin,
                            bool* out_clear) {
    auto& visibility = ::codv::visibility::SceneManager::Instance();

    *out_clear = true;  // 对方把结果数组预置成 1: 没跑成 = 可见
    if (!origin.IsFinite() || !visibility.IsReady()) {
        return false;
    }

    // 返回 true = 这一发跑了; *clear 写可见性。
    auto point_clear = [&](const Vector3& target, bool* clear) -> bool {
        *clear = true;
        if (!target.IsFinite()) {
            return false;  // sub_48AD8C invalid-input path keeps default clear
        }
        bool blocked = false;
        if (!visibility.QueryBlocked(origin, target, &blocked, false)) {
            return false;  // query unavailable → fail-open
        }
        *clear = !blocked;
        return true;
    };

    const FBonePositions& bones = cd.BonePositions;
    if (bones.bHasAny) {
        if (!point_clear(bones.Head, out_clear)) {
            return false;
        }
        if (*out_clear) {
            return true;  // 头可见就不打第二发,对方 0x4c433c TBNZ 同款短路
        }
        return point_clear(bones.Pelvis, out_clear);
    }

    return point_clear(cd.Position, out_clear);
}

bool RenderQueryBoneLineOfSight(const Vector3& origin,
                                const Vector3& target,
                                bool* out_clear) {
    *out_clear = true;
    auto& visibility = ::codv::visibility::SceneManager::Instance();
    if (!origin.IsFinite() || !target.IsFinite() || !visibility.IsReady()) {
        return false;
    }
    bool blocked = false;
    if (!visibility.QueryBlocked(origin, target, &blocked, false)) {
        return false;
    }
    *out_clear = !blocked;
    return true;
}

// 可见性降频层已搬到 game/visibility/los_cache.h。
//
// 原来这里是 ZEN 的 s_visCheckFrame @0xea4b40 帧 %5 降频(魔数乘法取模 ->
// 0x4e623c CBZ 消费; 检查帧打射线, 其余 4 帧读 per-actor 有效位, 没置起来就
// 默认可见)。fuzz_imgui_physx_real.elf 的 fn_0018055E5A8 是同一层的更完整版本:
// 换成了墙钟 —— 251ms TTL + 按 key 散开的 50~70ms 退避 + 三源代际失效。用帧数
// 降频在 30fps 和 144fps 下节奏差 5 倍, 墙钟没这个问题; 更关键的是代际: 帧 %5
// 版本没有任何"几何变了"的信号, 烟一放出来缓存还会说可见。
//
// 保留的一条 ZEN 结论: 0x4e58b4 CMP W19,W0 / 0x4e58c0 MOV W27,WZR —— 可见色与
// 掩体色相同时直接清零, 结果没人消费就一条射线都不打。Titan 的对应量是
// cover_color 开关(esp.h `s.cover_color && t.covered` 是 covered 的唯一消费者),
// 已经在下面 physx_cover_mode 里。

// Prefer ViewOrigin then CameraLocation. Caller must pass the reader snapshot
// self (not a live render override) so LOS origin shares the same time base as
// character bone endpoints — otherwise strafing causes false cover.
// Do not use the actor foot position as ray origin.
bool PickLosOrigin(const FSelfData& self, Vector3* origin) {
    if (origin == nullptr || !self.bCameraValid) return false;
    if (self.ViewOrigin.IsFinite() && !self.ViewOrigin.IsZero()) {
        *origin = self.ViewOrigin;
        return true;
    }
    if (self.CameraLocation.IsFinite() && !self.CameraLocation.IsZero()) {
        *origin = self.CameraLocation;
        return true;
    }
    return false;
}

struct EspProjectionContext {
    FCameraProjection camera;

    bool HasAnyProjection() const { return camera.bValid; }
};

EspProjectionContext BuildProjectionContext(const FSelfData& self) {
    EspProjectionContext ctx;
    if (self.bCameraValid) {
        BuildCameraProjection(self.CameraLocation, self.CameraRotation, self.Fov, ctx.camera);
    }
    return ctx;
}

// Debug: dump every triangle in the DynamicLoad + HeightField + DynamicRigid
// BVHs as ImGui line segments in the overlay. Uses physx_collect_debug_lines
// which returns 7 floats per line: {x1,y1,z1, x2,y2,z2, scene_id}. Scene id
// determines color so the user can eyeball which BVH a given wall lives in.
//   scene_id=1 (kSceneIdDynamicLoad)  → green
//   scene_id=2 (kSceneIdHeightField)  → blue
//   scene_id=3 (kSceneIdDynamicRigid) → red
//   other                              → gray
void DrawPhysxDebugMesh(const FSelfData& self,
                        const EspProjectionContext& projection,
                        float radius_cm,
                        float screen_w,
                        float screen_h) {
    if (!self.bCameraValid || !projection.HasAnyProjection()) {
        return;
    }
    const Vector3 center = self.CameraLocation.IsFinite() && !self.CameraLocation.IsZero()
                               ? self.CameraLocation
                               : self.Position;
    if (!center.IsFinite() || center.IsZero()) {
        return;
    }
    if (!std::isfinite(radius_cm) || radius_cm < 500.f) {
        radius_cm = 500.f;
    }

    // Reused across frames to avoid per-frame vector allocation. Higher cap so
    // multi-building wireframes are not truncated to the first few meshes.
    // 上限必须 == physx_collect_debug_lines 内部的硬钳位 60000(PhysxBridge.cpp
    // safe_max_lines)。原来这里写 80000,后 20000 条 × 7 float = 560KB 谁也写不进去,
    // 却因为是 static thread_local 而在整个进程生命周期里挂着。
    static thread_local std::vector<float> line_buffer;
    constexpr int kMaxLines = 60000;
    if (line_buffer.size() < static_cast<size_t>(kMaxLines) * 7u) {
        line_buffer.resize(static_cast<size_t>(kMaxLines) * 7u);
    }

    const int written = physx_collect_debug_lines(center.x, center.y, center.z,
                                                  radius_cm,
                                                  line_buffer.data(),
                                                  kMaxLines);
    if (written <= 0) {
        return;
    }

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    if (dl == nullptr) {
        return;
    }
    // Semi-transparent so wireframe doesn't dominate the view.
    const ImU32 col_dynamic_load  = IM_COL32( 90, 220,  90, 140);
    const ImU32 col_height_field  = IM_COL32( 90, 160, 255, 140);
    const ImU32 col_dynamic_rigid = IM_COL32(255, 100, 100, 140);
    const ImU32 col_unknown       = IM_COL32(180, 180, 180, 140);

    for (int i = 0; i < written; ++i) {
        const float* seg = line_buffer.data() + static_cast<size_t>(i) * 7u;
        const Vector3 a{seg[0], seg[1], seg[2]};
        const Vector3 b{seg[3], seg[4], seg[5]};
        const int scene_id = static_cast<int>(seg[6]);
        if (!a.IsFinite() || !b.IsFinite()) {
            continue;
        }
        const auto pa = WorldToScreenCameraEx(a, projection.camera, screen_w, screen_h, 0.0f);
        const auto pb = WorldToScreenCameraEx(b, projection.camera, screen_w, screen_h, 0.0f);
        // Reject if either endpoint is behind camera or non-finite; a proper
        // clip against the near plane would need a segment-plane intersection,
        // which we skip for a debug view.
        if (!pa.bFinite || !pb.bFinite || pa.bBehind || pb.bBehind) {
            continue;
        }
        if (!pa.bOnScreen && !pb.bOnScreen) {
            continue;
        }
        ImU32 col = col_unknown;
        if (scene_id == 1) col = col_dynamic_load;
        else if (scene_id == 2) col = col_height_field;
        else if (scene_id == 3) col = col_dynamic_rigid;
        dl->AddLine(ImVec2(pa.ScreenX, pa.ScreenY),
                    ImVec2(pb.ScreenX, pb.ScreenY),
                    col, 1.0f);
    }

    // Legend in the top-left so the user knows which color means what.
    const float pad = 8.0f;
    const float row_h = 16.0f;
    const float x = pad;
    float y = pad;
    dl->AddText(ImVec2(x, y), col_dynamic_load,  "  Green : DynamicLoad (static)");
    y += row_h;
    dl->AddText(ImVec2(x, y), col_height_field,  "  Blue  : HeightField");
    y += row_h;
    dl->AddText(ImVec2(x, y), col_dynamic_rigid, "  Red   : DynamicRigid");
    y += row_h;
    char stats[128];
    std::snprintf(stats, sizeof(stats), "  Lines rendered: %d / cap %d (radius %.0fcm)",
                  written, kMaxLines, radius_cm);
    dl->AddText(ImVec2(x, y), IM_COL32(220, 220, 220, 200), stats);
}

FWorldToScreenExResult ProjectWorldEx(const Vector3& pos,
                                      const EspProjectionContext& ctx,
                                      float sw,
                                      float sh,
                                      float margin = 0.0f) {
    if (ctx.camera.bValid) {
        return WorldToScreenCameraEx(pos, ctx.camera, sw, sh, margin);
    }
    return {};
}

FWorldToScreenResult ProjectWorld(const Vector3& pos,
                                  const EspProjectionContext& ctx,
                                  float sw,
                                  float sh,
                                  float margin = 0.0f) {
    const auto projected = ProjectWorldEx(pos, ctx, sw, sh, margin);
    if (!projected.bFinite || !projected.bOnScreen) {
        return {0.f, 0.f, false};
    }
    return {projected.ScreenX, projected.ScreenY, true};
}

bool ProjectBone(const FBonePositions& bones, const EspProjectionContext& projection,
                 int index, float sw, float sh, ImVec2& out) {
    if (!bones.IsValid(index)) return false;
    const Vector3* bone = bones.GetBonePtr(index);
    if (!bone || !bone->IsFinite() || bone->IsZero()) return false;
    // ZEN box/skel project has no ±200px margin (sub_498E68 0x4A07E4 path).
    auto screen = ProjectWorld(*bone, projection, sw, sh, 0.0f);
    if (!screen.bValid) return false;
    out = ImVec2(screen.ScreenX, screen.ScreenY);
    return true;
}

// IDA sub_498E68 @ 0x4A07E4..0x4A0A20 — ESP box is TWO world points only:
//   foot/root = validated foot bones when available; actor position is fallback
//   head      = smoothed bone0 if any xyz ≠ 0, else (actor.x, actor.y, actor.z+180)
//   center_x  = foot screen X
//   top/bot   = head/foot screen Y raw (no 0.10/0.03 pad)
//   height    = max(foot_y - head_y, 1.0)
//   width     = height * 0.5
// Titan multi-joint AABB / anchor sh*180/clip_w / width*0.45 were inventions.
bool ComputeZenTwoPointBox(const FRenderCharacterData& cd,
                           const EspProjectionContext& projection,
                           float sw,
                           float sh,
                           float& center_x,
                           float& top,
                           float& bottom) {
    if (!cd.HasValidPosition() || !cd.Position.IsFinite() || cd.Position.IsZero()) {
        return false;
    }

    // Legacy fallback only. Normal box geometry is computed from the exact
    // projected bone points in FillTarget, so it needs no per-hero Z offset.
    Vector3 foot_world = cd.Position;
    const Vector3* left_foot = cd.BonePositions.GetBonePtr(13);
    const Vector3* right_foot = cd.BonePositions.GetBonePtr(14);
    const bool left_foot_valid =
        cd.BonePositions.IsValid(13) && left_foot != nullptr &&
        left_foot->IsFinite() && !left_foot->IsZero();
    const bool right_foot_valid =
        cd.BonePositions.IsValid(14) && right_foot != nullptr &&
        right_foot->IsFinite() && !right_foot->IsZero();

    Vector3 bone_foot{};
    bool has_bone_foot = false;
    if (left_foot_valid && right_foot_valid) {
        bone_foot.x = (left_foot->x + right_foot->x) * 0.5f;
        bone_foot.y = (left_foot->y + right_foot->y) * 0.5f;
        bone_foot.z = std::min(left_foot->z, right_foot->z);
        has_bone_foot = true;
    } else if (left_foot_valid) {
        bone_foot = *left_foot;
        has_bone_foot = true;
    } else if (right_foot_valid) {
        bone_foot = *right_foot;
        has_bone_foot = true;
    }

    if (has_bone_foot) {
        const float dx = bone_foot.x - cd.Position.x;
        const float dy = bone_foot.y - cd.Position.y;
        const float dz = bone_foot.z - cd.Position.z;
        constexpr float kMaxFootPlanarOffset = 140.0f;
        if (dx * dx + dy * dy <=
                kMaxFootPlanarOffset * kMaxFootPlanarOffset &&
            dz >= -220.0f && dz <= 80.0f) {
            foot_world = bone_foot;
        }
    }

    auto foot = ProjectWorld(foot_world, projection, sw, sh, 0.0f);
    if (!foot.bValid) {
        return false;
    }

    Vector3 head_world = foot_world;
    head_world.z += cd.bIsCrouched ? 140.0f : 180.0f;
    const Vector3* head_bone = cd.BonePositions.GetBonePtr(0);
    const bool head_from_bone =
        cd.BonePositions.IsValid(0) &&
        head_bone != nullptr &&
        head_bone->IsFinite() &&
        !head_bone->IsZero();
    if (head_from_bone) {
        head_world = *head_bone;
    }

    auto head = ProjectWorld(head_world, projection, sw, sh, 0.0f);
    if (!head.bValid) {
        return false;
    }

    center_x = foot.ScreenX;          // foot screen X only
    top = head.ScreenY;               // raw, no pad
    bottom = foot.ScreenY;
    float height = bottom - top;
    // 0x4A09D4: FCSEL height = max(height, 1.0)
    if (!std::isfinite(height) || height < 1.0f) {
        height = 1.0f;
        top = bottom - height;
    }
    return std::isfinite(center_x) && std::isfinite(top) && std::isfinite(bottom);
}

void FillCommonTargetFields(const FRenderCharacterData& cd,
                            const FSelfData& self,
                            ESP::Target& out) {
    out.health = cd.MaxHp > 0.1f ? std::clamp(cd.CurrentHp / cd.MaxHp, 0.0f, 1.0f) : 1.0f;
    out.armor = cd.ArmorMax > 0.1f ? std::clamp(cd.Armor / cd.ArmorMax, 0.0f, 1.0f) : 0.0f;
    out.distance_m = self.bValid ? self.Position.Distance(cd.Position) / 100.0f : 0.0f;
    out.player_name = !cd.PlayerName.empty() ? cd.PlayerName.c_str() : nullptr;
    out.is_ai = cd.bIsBot;
    // Offset 模式默认信号; 实时 PhysX 模式由下方 LOS 整段覆盖 (anonx +0xE1)。
    out.covered = !cd.bRecentlyRendered;
    out.ammo_cur = cd.AmmoCur;
    out.ammo_max = cd.AmmoMax;
    // WeaponNameFromId 是 kWeaponNames 的 24 项线性扫描,而 esp.h 里 7 处读
    // weapon_name 全部带 s.weapon_text 前置(761/769/770/857/859/862/865),
    // 该开关默认关。关着的时候每人每帧扫一遍再丢掉。字段默认就是 nullptr。
    out.weapon_name = ESP::g_settings.weapon_text ? WeaponNameFromId(cd.WeaponId) : nullptr;
    out.has_spike = cd.bHasSpike;
    out.is_crouched = cd.bIsCrouched;
}

struct FrameAssetCache {
    std::unordered_map<int, const EspTextureAsset*> avatars;
    std::unordered_map<int, const EspTextureAsset*> weapons;

    const EspTextureAsset* GetHeroAvatar(int hero_id) {
        auto it = avatars.find(hero_id);
        if (it != avatars.end()) return it->second;
        const EspTextureAsset* asset = EspAssetManager::instance().GetHeroAvatar(hero_id);
        avatars.emplace(hero_id, asset);
        return asset;
    }

    const EspTextureAsset* GetWeaponIcon(int weapon_id) {
        auto it = weapons.find(weapon_id);
        if (it != weapons.end()) return it->second;
        const EspTextureAsset* asset = EspAssetManager::instance().GetWeaponIcon(weapon_id);
        weapons.emplace(weapon_id, asset);
        return asset;
    }
};

void ProjectNeededBones(const FRenderCharacterData& cd,
                        const EspProjectionContext& projection,
                        float sw,
                        float sh,
                        ImVec2 (&bone_points)[BoneSlotCount],
                        bool (&bone_valid)[BoneSlotCount]) {
    // Project once and share the exact same screen points between skeleton and
    // box geometry. This keeps both overlays attached even when actor Position
    // is a capsule center or comes from a different coordinate fallback.
    for (int i = 0; i < BoneSlotCount; ++i) {
        bone_valid[i] = ProjectBone(cd.BonePositions, projection, i, sw, sh, bone_points[i]);
    }
}

bool ComputeBoneScreenBox(const ImVec2 (&bone_points)[BoneSlotCount],
                          const bool (&bone_valid)[BoneSlotCount],
                          float& center_x,
                          float& top,
                          float& bottom) {
    float min_x = FLT_MAX;
    float min_y = FLT_MAX;
    float max_x = -FLT_MAX;
    float max_y = -FLT_MAX;
    int valid_count = 0;

    for (int i = 0; i < BoneSlotCount; ++i) {
        if (!bone_valid[i]) continue;
        const ImVec2& point = bone_points[i];
        if (!std::isfinite(point.x) || !std::isfinite(point.y)) continue;
        min_x = std::min(min_x, point.x);
        min_y = std::min(min_y, point.y);
        max_x = std::max(max_x, point.x);
        max_y = std::max(max_y, point.y);
        ++valid_count;
    }

    // Require a real body chain. A couple of cached joints are not enough to
    // define a stable player box and should fall back to the legacy anchor.
    if (valid_count < 5 || !(max_y > min_y + 2.0f)) return false;

    center_x = (min_x + max_x) * 0.5f;
    top = min_y;
    bottom = max_y;
    return std::isfinite(center_x) && std::isfinite(top) && std::isfinite(bottom);
}

bool ComputeOffscreenIndicator(const FRenderCharacterData& cd,
                               const EspProjectionContext& projection,
                               float sw,
                               float sh,
                               ImVec2& pos,
                               float& angle) {
    if (!cd.HasValidPosition() || !cd.Position.IsFinite() || cd.Position.IsZero()) {
        return false;
    }

    const auto projected = ProjectWorldEx(cd.Position, projection, sw, sh, 0.0f);
    if (!projected.bFinite || projected.bOnScreen) {
        return false;
    }

    const float cx = sw * 0.5f;
    const float cy = sh * 0.5f;
    float dx = projected.ScreenX - cx;
    float dy = projected.ScreenY - cy;
    if (projected.bBehind) {
        dx = -dx;
        dy = -dy;
    }
    float len = std::sqrt(dx * dx + dy * dy);
    if (!std::isfinite(len) || len < 1.0f) {
        dx = 0.0f;
        dy = projected.bBehind ? 1.0f : -1.0f;
        len = 1.0f;
    }
    dx /= len;
    dy /= len;

    // offscreen_arrow_size = tip 距准心 px。
    const float length = std::max(20.0f, ESP::g_settings.offscreen_arrow_size + 36.0f);
    pos = ImVec2(cx + dx * length, cy + dy * length);
    angle = std::atan2(dy, dx);
    return std::isfinite(pos.x) && std::isfinite(pos.y) && std::isfinite(angle);
}

bool ComputeClampedScreenAnchor(const FWorldToScreenExResult& projected,
                                float sw,
                                float sh,
                                ImVec2& out,
                                bool& out_on_screen) {
    if (!projected.bFinite) {
        return false;
    }
    out_on_screen = projected.bOnScreen;
    if (projected.bOnScreen) {
        out = ImVec2(projected.ScreenX, projected.ScreenY);
        return std::isfinite(out.x) && std::isfinite(out.y);
    }

    const float cx = sw * 0.5f;
    const float cy = sh * 0.5f;
    float dx = projected.ScreenX - cx;
    float dy = projected.ScreenY - cy;
    if (projected.bBehind) {
        dx = -dx;
        dy = -dy;
    }

    float len = std::sqrt(dx * dx + dy * dy);
    if (!std::isfinite(len) || len < 1.0f) {
        dx = 0.0f;
        dy = projected.bBehind ? 1.0f : -1.0f;
        len = 1.0f;
    }
    dx /= len;
    dy /= len;

    constexpr float margin = 28.0f;
    const float half_w = std::max(1.0f, sw * 0.5f - margin);
    const float half_h = std::max(1.0f, sh * 0.5f - margin);
    const float sx = std::abs(dx) > 0.001f ? half_w / std::abs(dx) : 1.0e6f;
    const float sy = std::abs(dy) > 0.001f ? half_h / std::abs(dy) : 1.0e6f;
    const float scale = std::min(sx, sy);
    out = ImVec2(cx + dx * scale, cy + dy * scale);
    return std::isfinite(out.x) && std::isfinite(out.y);
}

float ClampUiAxis(float value, float lo, float hi) {
    if (hi < lo) {
        return (lo + hi) * 0.5f;
    }
    return std::clamp(value, lo, hi);
}

bool FillOffscreenTarget(const FRenderCharacterData& cd,
                         const FSelfData& self,
                         const EspProjectionContext& projection,
                         float sw,
                         float sh,
                         ESP::Target& out) {
    ImVec2 arrow_pos{};
    float arrow_angle = 0.0f;
    if (!ComputeOffscreenIndicator(cd, projection, sw, sh, arrow_pos, arrow_angle)) {
        return false;
    }

    FillCommonTargetFields(cd, self, out);
    out.offscreen = true;
    out.offscreen_pos = arrow_pos;
    out.offscreen_angle = arrow_angle;
    return true;
}

bool FillTarget(const FRenderCharacterData& cd,
                const FSelfData& self,
                const EspProjectionContext& projection,
                float sw,
                float sh,
                ESP::Target& out,
                FrameAssetCache& asset_cache) {
    ImVec2 joints[ESP::JOINT_COUNT]{};
    ImVec2 bone_points[BoneSlotCount]{};
    bool bone_valid[BoneSlotCount] = {};
    // static:值是编译期常量,不 static 的话每人每帧都要往栈上重铺一遍 60 字节。
    static constexpr int slot_map[ESP::JOINT_COUNT] = {
        0, 1, 3, 4, 5, 6, 7, 8, 2, 9, 10, 11, 12, 13, 14,
    };
    bool any_joint = false;
    const bool need_skeleton = ESP::g_settings.skeleton;
    ProjectNeededBones(cd, projection, sw, sh, bone_points, bone_valid);
    if (need_skeleton) {
        for (int i = 0; i < ESP::JOINT_COUNT; ++i) {
            if (bone_valid[slot_map[i]]) {
                joints[i] = bone_points[slot_map[i]];
                any_joint = true;
            }
        }
    }

    float top = 0.0f;
    float bottom = 0.0f;
    float center_x = 0.0f;
    // Prefer the exact projected bones used by the skeleton. Position/Z is
    // only a fallback for frames where a complete bone chain is unavailable.
    if (!ComputeBoneScreenBox(bone_points, bone_valid, center_x, top, bottom) &&
        !ComputeZenTwoPointBox(cd, projection, sw, sh, center_x, top, bottom)) {
        return false;
    }

    PlayerBoxBounds box{};
    if (!BuildPlayerBoxBounds(center_x, top, bottom, box)) return false;
    out.box_min = ImVec2(box.left, box.top);
    out.box_max = ImVec2(box.right, box.bottom);
    FillCommonTargetFields(cd, self, out);
    out.has_skeleton = any_joint;
    // need_skeleton 为假时 joints[] 从没被写过(声明处已值初始化),而 out.joints[]
    // 同样是值初始化的。这时候这个拷贝就是把 15 个零 ImVec2 搬到另 15 个零上。
    if (need_skeleton) {
        for (int i = 0; i < ESP::JOINT_COUNT; ++i) out.joints[i] = joints[i];
    }

    if (ESP::g_settings.head_icon) {
        // AvatarId 优先;失败再试 HeroId。
        // 仅用 AvatarId 时,皮肤/短号不一致会导致幻棱/钢锁等新角色永远 miss。
        const EspTextureAsset* avatar = nullptr;
        if (cd.AvatarId > 0) {
            avatar = asset_cache.GetHeroAvatar(cd.AvatarId);
        }
        if ((!avatar || !avatar->valid()) && cd.HeroId > 0 && cd.HeroId != cd.AvatarId) {
            avatar = asset_cache.GetHeroAvatar(cd.HeroId);
        }
        if (avatar && avatar->valid()) {
            out.has_head_icon = true;
            out.head_icon_id = (ImTextureID)avatar->texture_id;
            out.head_icon_w = static_cast<int>(avatar->width);
            out.head_icon_h = static_cast<int>(avatar->height);
        }
    }
    if (ESP::g_settings.weapon_icon) {
        const EspTextureAsset* weapon = asset_cache.GetWeaponIcon(cd.WeaponId);
        if (weapon && weapon->valid()) {
            out.has_weapon_icon = true;
            out.weapon_icon_id = (ImTextureID)weapon->texture_id;
            out.weapon_icon_w = static_cast<int>(weapon->width);
            out.weapon_icon_h = static_cast<int>(weapon->height);
        }
    }
    return true;
}

ImU32 SkillColorForItem(const FItemData& item, const SkillCheats& skill) {
    const bool team = item.TeamSide == 0;
    switch (static_cast<ESkillItemKind>(item.SkillKind)) {
        case ESkillItemKind::Destroyable:
            return RgbToU32(team ? skill.destroyable_team_color : skill.destroyable_enemy_color);
        case ESkillItemKind::Flash:
            return RgbToU32(team ? skill.flash_team_color : skill.flash_enemy_color);
        case ESkillItemKind::Damage:
            return RgbToU32(team ? skill.damage_team_color : skill.damage_enemy_color);
        case ESkillItemKind::Utility:
            return RgbToU32(team ? skill.utility_team_color : skill.utility_enemy_color);
        case ESkillItemKind::Smoke:
            return RgbToU32(team ? skill.smoke_team_color : skill.smoke_enemy_color);
        case ESkillItemKind::IsoBall:
            return RgbToU32(team ? skill.iso_ball_team_color : skill.iso_ball_enemy_color);
        case ESkillItemKind::ExpBall:
            return RgbToU32(team ? skill.exp_ball_team_color : skill.exp_ball_enemy_color);
        case ESkillItemKind::PickupWeapon:
            return RgbToU32(skill.pickup_weapon_color);
        default:
            return item.Color ? item.Color : IM_COL32(255, 255, 255, 230);
    }
}

void DrawOutlinedLabelText(ImDrawList* dl,
                           ImFont* font,
                           float font_size,
                           ImVec2 pos,
                           ImU32 color,
                           const char* text,
                           ImU32 outline = IM_COL32(0, 0, 0, 180)) {
    if (!dl || !text || !text[0]) return;
    auto add_text = [&](ImVec2 p, ImU32 c) {
        if (font && font_size > 0.0f) {
            dl->AddText(font, font_size, p, c, text);
        } else {
            dl->AddText(p, c, text);
        }
    };
    add_text(ImVec2(pos.x + 1.0f, pos.y + 1.0f), outline);
    add_text(ImVec2(pos.x - 1.0f, pos.y + 1.0f), outline);
    add_text(ImVec2(pos.x + 1.0f, pos.y - 1.0f), outline);
    add_text(ImVec2(pos.x - 1.0f, pos.y - 1.0f), outline);
    add_text(pos, color);
}

ImVec2 CalcLabelTextSize(ImFont* font, float font_size, const char* text) {
    if (!text || !text[0]) return ImVec2(0.0f, 0.0f);
    if (font && font_size > 0.0f) {
        return font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, text);
    }
    return ImGui::CalcTextSize(text);
}

void DrawCenteredOutlinedLabelText(ImDrawList* dl,
                                   ImFont* font,
                                   float font_size,
                                   ImVec2 center,
                                   ImU32 color,
                                   const char* text) {
    const ImVec2 size = CalcLabelTextSize(font, font_size, text);
    DrawOutlinedLabelText(dl, font, font_size,
                          ImVec2(center.x - size.x * 0.5f, center.y - size.y * 0.5f),
                          color, text);
}

bool DrawWorldItemLabel(const FItemData& item,
                        const FSelfData& self,
                        const CheatConfig& config,
                        const EspProjectionContext& projection,
                        float sw,
                        float sh,
                        FrameAssetCache& asset_cache) {
    (void)self;
    if (!item.Position.IsFinite() || item.Position.IsZero()) return false;
    const auto screen = ProjectWorld(item.Position, projection, sw, sh);
    if (!screen.bValid) return false;

    const ESkillItemKind kind = static_cast<ESkillItemKind>(item.SkillKind);
    const bool pickup_weapon = kind == ESkillItemKind::PickupWeapon;
    const bool timed_smoke =
        kind == ESkillItemKind::Smoke &&
        item.bSmokeLifetimeValid;

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImFont* font = ImGui::GetFont();
    const float font_size = std::clamp(config.skill.text_size, 8.0f, 32.0f);
    const ImU32 color = SkillColorForItem(item, config.skill);
    const ImVec2 center(screen.ScreenX, screen.ScreenY);

    if (pickup_weapon) {
        if (item.WeaponId > 0) {
            const EspTextureAsset* weapon = asset_cache.GetWeaponIcon(item.WeaponId);
            if (weapon && weapon->valid()) {
                const float icon_h = std::clamp(font_size * 0.72f, 10.0f, 28.0f);
                const float aspect = weapon->height > 0.0f ? weapon->width / weapon->height : 2.0f;
                float icon_w = icon_h * (aspect > 0.0f ? aspect : 2.0f);
                const float max_w = font_size * 4.6f;
                if (icon_w > max_w) {
                    const float scale = max_w / icon_w;
                    icon_w *= scale;
                }
                const ImVec2 min(center.x - icon_w * 0.5f, center.y - icon_h * 0.5f);
                const ImVec2 max(center.x + icon_w * 0.5f, center.y + icon_h * 0.5f);
                dl->AddImage((ImTextureID)weapon->texture_id, min, max,
                             ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f),
                             ESP::WithAlpha(color, 245));
                return true;
            }
        }

        const char* fallback_name = item.DisplayName.c_str();
        if ((!fallback_name || !fallback_name[0]) && item.WeaponId > 0) {
            if (const char* weapon_name = EspAssetManager::instance().GetWeaponName(item.WeaponId)) {
                fallback_name = weapon_name;
            }
        }
        DrawCenteredOutlinedLabelText(dl, font, std::clamp(font_size * 0.72f, 8.0f, 24.0f),
                                      center, color, fallback_name);
        return fallback_name && fallback_name[0];
    }

    // 技能/物资绘制:普通技能只画中心描边文字,烟雾再追加秒数和细条。
    char label[256];
    int label_len = 0;
    if (timed_smoke) {
        label_len = std::snprintf(label, sizeof(label), "%s %.1fs",
                                  item.DisplayName.c_str(),
                                  std::max(0.0f, item.SmokeRemainingTime));
    } else {
        label_len = std::snprintf(label, sizeof(label), "%s", item.DisplayName.c_str());
    }
    if (label_len < 0) label_len = 0;
    if (label_len >= (int)sizeof(label)) label_len = (int)sizeof(label) - 1;

    auto append_line = [&](const std::string& src) {
        if (src.empty() || label_len + 1 >= (int)sizeof(label)) return;
        const int written = std::snprintf(label + label_len, sizeof(label) - label_len,
                                          "\n%s", src.c_str());
        if (written > 0) label_len = std::min<int>(label_len + written, (int)sizeof(label) - 1);
    };
    if (config.world.debug_show_model && !item.ModelName.empty()) {
        append_line(item.ModelName);
    }
    if (config.world.debug_show_class && !item.ClassName.empty() && item.ClassName != item.ModelName) {
        append_line(item.ClassName);
    }

    if (label[0]) {
        DrawCenteredOutlinedLabelText(dl, font, font_size, center, color, label);
    }

    if (timed_smoke && item.SmokeTotalTime > 0.01f) {
        const float bar_w = font_size * 3.5f;
        const float bar_h = 3.0f;
        const float progress = std::clamp(item.SmokeRemainingTime / item.SmokeTotalTime, 0.0f, 1.0f);
        const ImVec2 bar_min(center.x - bar_w * 0.5f, center.y + font_size * 0.5f + 10.0f);
        const ImVec2 bar_max(bar_min.x + bar_w, bar_min.y + bar_h);
        dl->AddRectFilled(bar_min, bar_max, IM_COL32(40, 40, 40, 180), 0.0f);
        if (progress > 0.0f) {
            dl->AddRectFilled(bar_min, ImVec2(bar_min.x + bar_w * progress, bar_max.y),
                              ESP::WithAlpha(color, 230), 0.0f);
        } else {
            dl->AddRectFilled(bar_min, ImVec2(bar_min.x + 1.0f, bar_max.y),
                              ESP::WithAlpha(color, 160), 0.0f);
        }
    }
    return label[0] != '\0';
}

bool DrawFuzzSpikeWorld(const Vector3& position, bool planted, bool timer_valid,
                        float remaining, const FSelfData& self,
                        const CheatConfig& config, const EspProjectionContext& projection,
                        float sw, float sh) {
    if (!position.IsFinite() || position.IsZero()) return false;
    Vector3 elevated = position;
    elevated.z += planted ? 35.f : 20.f;
    const auto point = ProjectWorldEx(elevated, projection, sw, sh, 0.f);
    if (!point.bFinite || point.bBehind || !point.bOnScreen) return false;
    const float distance = self.bValid ? self.Position.Distance(position)/100.f : -1.f;
    ::codv::spike::DrawWorldMarker(ImGui::GetForegroundDrawList(),ImGui::GetFont(),
        ImVec2(point.ScreenX,point.ScreenY),planted,timer_valid,
        config.world.draw_spike_countdown,remaining,
        config.world.spike_distance ? distance : -1.f,
        config.world.spike_icon,config.world.spike_size);
    return true;
}

::codv::spike::PanelPalette CurrentSpikePanelPalette() {
    using UI::ColorU32;
    return {
        ColorU32(UI::T.text, .16f), ColorU32(UI::T.card),
        ColorU32(UI::T.border), ColorU32(UI::T.accent_soft),
        ColorU32(UI::T.track), ColorU32(UI::T.text),
        ColorU32(UI::T.muted), ColorU32(UI::T.accent),
        ColorU32(UI::T.danger), ColorU32(UI::T.warn)
    };
}

void DrawFuzzSpikePanel(const FSpikeState& spike, const FSelfData& self,
                        const CheatConfig& config, float sw, float sh) {
    static ::codv::spike::PanelDrag drag;
    const bool visible = config.world.draw_spike_status && spike.bActive && spike.bTimerValid;
    const float scale = ::codv::spike::PanelScale(config.world.spike_panel_scale);
    const auto& io = ImGui::GetIO();
    const bool menu_open = g_menu_visible.load();
    const bool released = drag.Update(
        ImVec2(config.world.spike_panel_x,config.world.spike_panel_y),ImVec2(sw,sh),scale,
        io.MousePos,io.MouseDown[0],ImGui::IsMouseClicked(0),
        menu_open && !io.WantCaptureMouse && !ImGui::IsAnyItemActive(),visible && menu_open);
    if (released) {
        // Merge only these native-owned fields into the latest snapshot, not
        // the older render snapshot. The existing asynchronous atomic writer
        // handles the shared-file lock, unknown fields, backup and fsync.
        auto updated = GetOverlayConfigSnapshot();
        updated.world.spike_panel_x = drag.position.x;
        updated.world.spike_panel_y = drag.position.y;
        if (SetOverlayConfigSnapshot(updated)) SaveOverlayConfigSnapshot();
    }
    if (!visible) return;
    ::codv::spike::PanelInput panel{};
    panel.active = true;
    panel.defusing = spike.bDefusing;
    panel.remaining = spike.RemainingTime;
    panel.total = spike.TotalTime;
    panel.defuse_remaining = spike.DefuseRemainingTime;
    panel.site = spike.Site;
    panel.distance_m = self.bValid && spike.bPositionValid
        ? self.Position.Distance(spike.Position)/100.f : -1.f;
    const ImVec2 pos = drag.dragging || released ? drag.position : ::codv::spike::PanelPosition(
        ImVec2(config.world.spike_panel_x,config.world.spike_panel_y),ImVec2(sw,sh),scale);
    ::codv::spike::DrawPanel(ImGui::GetForegroundDrawList(),ImGui::GetFont(),panel,pos,scale,
                             CurrentSpikePanelPalette());
}

} // namespace

void DrawEspFromReader(const FReaderSnapshot& reader,
                       const CheatConfig& config,
                       float screen_w,
                       float screen_h,
                       const FSelfData* self_override) {
    // 优先使用渲染线程现读的相机覆盖快照里的相机字段。
    const FSelfData& self = (self_override != nullptr && self_override->bCameraValid)
        ? *self_override
        : reader.GetSelfData();
    const EspProjectionContext projection = BuildProjectionContext(self);
    static DriverDiagnosticLimiter projection_diagnostic;
    const bool log_projection = projection_diagnostic.Due();
    if (log_projection) {
        std::fprintf(stderr, "[WBC-DIAG] projection enabled=%d valid=%d camera=%d input=%zu\n",
            ESP::g_settings.enabled, projection.HasAnyProjection(), self.bCameraValid,
            reader.GetCharacters().size());
    }
    if (!ESP::g_settings.enabled) return;
    // Screen-space panel is independent of the world projection/frustum.
    DrawFuzzSpikePanel(reader.GetSpikeState(), self, config, screen_w, screen_h);
    if (!projection.HasAnyProjection()) return;
    // 资产缓存只在 ESP 确实会生成绘制命令时维护。关闭 ESP、没有有效相机或
    // 不在游戏内时直接返回，避免透明全屏帧里仍做锁、淘汰和文件缓存检查。
    EspAssetManager::instance().BeginFrame();
    const bool draw_offscreen = config.misc.early_warning;
    // ZEN 0x4e58b4/0x4e58c0: 可见色==掩体色 → W27 清零, 一条射线都不打。
    // Titan 的等价量是 cover_color —— 关掉时 t.covered 没有任何消费者
    // (esp.h:768 是唯一读点), 所以整条 LOS 路径连同缓存一起短路。
    const bool physx_cover_mode =
        config.player.cover_render_mode == ECoverRenderMode::Physx &&
        config.physx.enabled &&
        config.physx.use_line_of_sight &&
        ESP::g_settings.cover_color;
    // LOS origin MUST use the reader snapshot camera, not render-thread
    // self_override. Live camera re-read every frame skews the ray origin
    // relative to character bones (still on the reader tick) → false
    // blocked/clear while strafing ("移动时误判"). ESP projection still uses
    // live self for drawing; cover LOS stays time-base aligned with the
    // snapshot bones in reader.GetCharacters().
    const FSelfData& snap_self = reader.GetSelfData();
    Vector3 los_origin{};
    const bool los_origin_valid =
        physx_cover_mode && PickLosOrigin(snap_self, &los_origin);

    // 墙钟基准每帧取一次, 不是每目标取一次 —— 同一帧里所有目标共享同一个 now,
    // 否则 TTL/退避的比较基准在一帧内漂移。
    auto& vis_cache = ::codv::visibility::LosCache::Instance();
    const uint64_t vis_now_ms = GameState::NowMs();
    if (physx_cover_mode) {
        vis_cache.Tick(vis_now_ms);
    } else if (!vis_cache.Empty()) {
        // 掩体着色关掉后不留陈旧结果, 下次打开重新查。
        vis_cache.Clear();
    }

    // thread_local 复用,clear() 保留 capacity,消除每帧分配抖动。
    static thread_local std::vector<ESP::Target> targets;
    static thread_local FrameAssetCache asset_cache;
    const bool need_head_icon = ESP::g_settings.head_icon;
    const bool need_weapon_icon = ESP::g_settings.weapon_icon || config.skill.pickup_weapon;
    targets.clear();
    if (targets.capacity() < reader.GetCharacters().size()) {
        targets.reserve(reader.GetCharacters().size());
    }
    if (need_head_icon) {
        asset_cache.avatars.clear();
    }
    if (need_weapon_icon) {
        asset_cache.weapons.clear();
    }
    if ((need_head_icon || need_weapon_icon) && asset_cache.avatars.bucket_count() < 16) {
        asset_cache.avatars.reserve(16);
        asset_cache.weapons.reserve(16);
    }
    for (const auto& cd : reader.GetCharacters()) {
        const TargetRuntimeState target_state = BuildTargetRuntimeState(cd, self);
        switch (target_state.preprocess_reason) {
            case TargetPreprocessClass::MissingPosition:
            case TargetPreprocessClass::CoordZero:
            case TargetPreprocessClass::CoordPlaceholder:
            case TargetPreprocessClass::Dead:
            case TargetPreprocessClass::TeamFiltered:
                continue;
            case TargetPreprocessClass::Ready:
                break;
        }

        ESP::Target t;
        if (FillTarget(cd, self, projection, screen_w, screen_h, t, asset_cache)) {
            // Cover color comes from the anonx three-scene PhysX LOS path.
            if (physx_cover_mode) {
                // key = actor 地址, 对方 0x180546240 `LDR X1,[X21]` 同款。
                // Visible() 自己决定这一帧要不要真打射线(TTL/退避/代际),
                // 打不打得成都返回一个可用的可见性 —— 拿不出结论时恒为可见。
                const bool visible = vis_cache.Visible(
                    cd.Address, vis_now_ms, los_origin_valid,
                    [&](bool& out_visible) {
                        return RenderQueryLineOfSight(cd, los_origin, &out_visible);
                    });
                t.covered = !visible;

                // Per-joint LOS drives skeleton colors independently. Reuse
                // LosCache with actor+joint-derived keys so each endpoint has
                // its own throttled result instead of inheriting actor LOS.
                if (t.has_skeleton && los_origin_valid) {
                    static constexpr int slot_map[ESP::JOINT_COUNT] = {
                        0, 1, 3, 4, 5, 6, 7, 8, 2, 9, 10, 11, 12, 13, 14,
                    };
                    for (int joint = 0; joint < ESP::JOINT_COUNT; ++joint) {
                        const int slot = slot_map[joint];
                        if (!cd.BonePositions.IsValid(slot)) continue;
                        const Vector3* endpoint = cd.BonePositions.GetBonePtr(slot);
                        if (endpoint == nullptr || !endpoint->IsFinite()) continue;
                        const uintptr_t key = cd.Address ^
                            (uintptr_t(0x9E3779B9u) * uintptr_t(joint + 1));
                        const bool joint_visible = vis_cache.Visible(
                            key, vis_now_ms, true,
                            [&](bool& out_visible) {
                                return RenderQueryBoneLineOfSight(
                                    los_origin, *endpoint, &out_visible);
                            });
                        t.joint_los_valid_mask |= uint16_t(1u << joint);
                        if (joint_visible) {
                            t.joint_visible_mask |= uint16_t(1u << joint);
                        }
                    }

                    // Head+pelvis is only the cheap actor-level probe. A target
                    // leaning around cover can expose a shoulder, hand, hip or
                    // leg while both anchors remain blocked. In that case the
                    // character is partially visible, not fully covered. Keep
                    // per-joint colors for the hidden limbs, but promote the
                    // actor-level state as soon as any sampled joint is clear.
                    if ((t.joint_los_valid_mask & t.joint_visible_mask) != 0) {
                        t.covered = false;
                    }
                }
            }
            targets.push_back(t);
            continue;
        }

        // 预警(EarlyWarning)是屏外箭头的单点开关。
        if (draw_offscreen &&
            FillOffscreenTarget(cd, self, projection, screen_w, screen_h, t)) {
            targets.push_back(t);
        }
    }

    if (log_projection) {
        std::fprintf(stderr, "[WBC-DIAG] projection submitted=%zu\n", targets.size());
    }
    if (!targets.empty()) {
        ESP::Settings draw_settings = ESP::g_settings;
        draw_settings.offscreen_arrow = draw_offscreen;
        ESP::DrawTargets(targets.data(), static_cast<int>(targets.size()), draw_settings);
    }

    // Debug: overlay every BVH triangle as a wireframe so the user can visually
    // confirm which walls actually made it into the PhysX cover scene.
    if (config.physx.enabled && config.physx.draw_debug_mesh) {
        DrawPhysxDebugMesh(self, projection, config.physx.debug_mesh_radius_cm,
                           screen_w, screen_h);
    }
    const FSpikeState& spike = reader.GetSpikeState();
    for (const auto& item : reader.GetItems()) {
        const auto stage = GetSpikeStage(item);
        if (stage != SpikeStage::None) {
            // One route per spike: never layer an old generic label/cylinder
            // over the transplanted world marker.
            if (!config.world.draw_spike) continue;
            const bool planted = stage == SpikeStage::Planted;
            if (planted && (!spike.bActive || spike.ActorAddress != item.Address)) continue;
            DrawFuzzSpikeWorld(item.Position, planted,
                planted && spike.bTimerValid, planted ? spike.RemainingTime : 0.f,
                self, config, projection, screen_w, screen_h);
            continue;
        }
        if (!ShouldDrawWorldItem(item, config.world, config.skill)) continue;
        DrawWorldItemLabel(item, self, config, projection, screen_w, screen_h, asset_cache);
    }

}

} // namespace titan::codv
