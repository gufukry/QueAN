#include "minimap_render.h"

#include "radar_protocol.h"
#include "radar_settings.h"
#include "../game/target_runtime_state.h"
#include "../game/types.h"
#include "../render/esp_assets.h"

#include "ImGui/imgui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstddef>
#include <string>
#include <vector>

namespace titan::radar {
namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kDeg2Rad = kPi / 180.0f;

constexpr float kZenithSizeToScale = 0.7f / 100.0f * 225.0f; // 1.575

constexpr float kFovTipLen = 20.0f;
constexpr float kFovSideLen = 10.0f;
constexpr float kFovHalfAngle = 0.52359879f; // π/6
constexpr float kFovLineThick = 1.5f;

constexpr float kFallbackDotRadius = 7.0f;
constexpr float kSpikeHalf = 5.0f;

struct V2 {
    float x;
    float y;
};

struct MapRadarInfo {
    MapId map_id = MapId::Unknown;
    float center_x = 0.0f;
    float center_y = 0.0f;
    float scale = 0.0f;
};

constexpr MapRadarInfo kMapRadarTable[] = {
    {MapId::Ascent,   1097.079956f, -4259.390137f, 50.0f},
    {MapId::Duality,  7756.549805f,  -782.546997f, 60.0f},
    {MapId::Port,    -2504.100098f,   966.038025f, 46.0f},
    {MapId::Triad,    1823.199951f, -7920.500000f, 42.0f},
    {MapId::Bonsai,   2365.889893f, -4524.600098f, 50.0f},
    {MapId::Foxtrot,  5039.750000f,   479.485992f, 50.0f},
    {MapId::Canyon,   8482.389648f, -1097.260010f, 40.0f},
    {MapId::Rook,       80.534897f,   105.874001f, 40.0f},
    {MapId::Pitt,     5347.379883f,   212.690002f, 46.0f},
    {MapId::Jam,      5742.100098f,   522.210022f, 46.0f},
    {MapId::Juliett,   213.869995f,   141.830002f, 46.0f},
    {MapId::Infinity,  174.199997f,    76.599998f, 42.0f},
    // Derived from callouts_Summit.json bounds. Half-span is ~6319 units;
    // scale 42 covers 6615 units at the default 100-size radar.
    {MapId::Plummet,  6440.850098f,  6250.049805f, 42.0f},
};

const MapRadarInfo* LookupMapRadarInfo(MapId map_id) {
    for (const auto& entry : kMapRadarTable) {
        if (entry.map_id == map_id) {
            return &entry;
        }
    }
    return nullptr;
}

struct TeamColor {
    ImU32 dot;
    ImU32 arrow;
    ImU32 ring;
};

constexpr TeamColor kTeamColors[] = {
    { IM_COL32(255,  86,  86, 255), IM_COL32(255,  86,  86, 230), IM_COL32(255,  86,  86, 160) },
    { IM_COL32( 70, 160, 255, 255), IM_COL32( 70, 160, 255, 230), IM_COL32( 70, 160, 255, 160) },
    { IM_COL32(255, 206,  84, 255), IM_COL32(255, 206,  84, 230), IM_COL32(255, 206,  84, 160) },
    { IM_COL32( 86, 224, 145, 255), IM_COL32( 86, 224, 145, 230), IM_COL32( 86, 224, 145, 160) },
    { IM_COL32(204, 126, 255, 255), IM_COL32(204, 126, 255, 230), IM_COL32(204, 126, 255, 160) },
    { IM_COL32(255, 142,  72, 255), IM_COL32(255, 142,  72, 230), IM_COL32(255, 142,  72, 160) },
    { IM_COL32( 82, 224, 220, 255), IM_COL32( 82, 224, 220, 230), IM_COL32( 82, 224, 220, 160) },
    { IM_COL32(255, 112, 176, 255), IM_COL32(255, 112, 176, 230), IM_COL32(255, 112, 176, 160) },
};

float SelfYawDeg(const FSelfData& self) {
    return self.CameraRotation.Yaw;
}

bool IsFinitePoint(const V2& p) {
    return std::isfinite(p.x) && std::isfinite(p.y);
}

V2 WorldToRadarByCamera(const Vector3& world,
                        const Vector3& origin,
                        float camera_yaw,
                        float effective_scale,
                        const V2& center) {
    const float scale = std::max(0.5f, effective_scale);
    const float rel_x = (origin.x - world.x) / scale;
    const float rel_y = (origin.y - world.y) / scale;

    if (!std::isfinite(camera_yaw)) {
        return {rel_x + center.x, rel_y + center.y};
    }

    const float angle = (camera_yaw - 90.0f) * kDeg2Rad;
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    return {
        rel_x * c + rel_y * s + center.x,
        rel_y * c - rel_x * s + center.y,
    };
}

TeamColor ColorForTeam(int team_id, bool teammate, bool is_bot) {
    if (is_bot) {
        return { IM_COL32(240, 240, 240, 255), IM_COL32(220, 220, 220, 220), IM_COL32(200, 200, 200, 160) };
    }
    if (team_id > 0) {
        const size_t idx = static_cast<size_t>(team_id) %
                           (sizeof(kTeamColors) / sizeof(kTeamColors[0]));
        return kTeamColors[idx];
    }
    return teammate
        ? TeamColor{ IM_COL32(70, 160, 255, 255), IM_COL32(70, 160, 255, 230), IM_COL32(70, 160, 255, 160) }
        : TeamColor{ IM_COL32(255,  86,  86, 255), IM_COL32(255,  86,  86, 230), IM_COL32(255,  86,  86, 160) };
}

void DrawFovChevron(ImDrawList* dl, const V2& pos, float yaw_rel_deg, ImU32 color) {
    const float draw_a = (yaw_rel_deg + 270.0f) * kDeg2Rad;
    const float cd = std::cos(draw_a);
    const float sd = std::sin(draw_a);
    const ImVec2 tip(pos.x + cd * kFovTipLen, pos.y + sd * kFovTipLen);

    const float la = draw_a - kFovHalfAngle;
    const float ra = draw_a + kFovHalfAngle;
    const ImVec2 left(tip.x + std::cos(la) * (-kFovSideLen),
                      tip.y + std::sin(la) * (-kFovSideLen));
    const ImVec2 right(tip.x + std::cos(ra) * (-kFovSideLen),
                       tip.y + std::sin(ra) * (-kFovSideLen));

    dl->AddLine(tip, left, color, kFovLineThick);
    dl->AddLine(tip, right, color, kFovLineThick);
}

void DrawAgentIcon(ImDrawList* dl,
                   const V2& pos,
                   float icon_size,
                   ImTextureID tex,
                   ImU32 tint,
                   ImU32 ring) {
    const float half = icon_size * 0.5f; // IDA 0x4a18b0: FMUL size, #0.5
    const ImVec2 pmin(pos.x - half, pos.y - half);
    const ImVec2 pmax(pos.x + half, pos.y + half);
    dl->AddImage(tex, pmin, pmax, ImVec2(0, 0), ImVec2(1, 1), tint);
    dl->AddCircle(ImVec2(pos.x, pos.y), half + 0.5f, ring, 24, 1.4f);
}

void DrawFallbackDot(ImDrawList* dl, const V2& pos, float radius, const TeamColor& color) {
    dl->AddCircleFilled(ImVec2(pos.x, pos.y), radius, color.dot, 24);
    dl->AddCircle(ImVec2(pos.x, pos.y), radius, IM_COL32(0, 0, 0, 180), 24, 0.5f);
}

void DrawPlayerMarker(ImDrawList* dl,
                      const V2& pos,
                      float yaw_rel_deg,
                      const TeamColor& color,
                      float icon_size,
                      ImTextureID icon_tex,
                      bool has_icon,
                      float distance_m,
                      bool show_distance) {
    DrawFovChevron(dl, pos, yaw_rel_deg, color.arrow);

    if (has_icon && icon_tex != 0) {
        DrawAgentIcon(dl, pos, icon_size, icon_tex, IM_COL32_WHITE, color.ring);
    } else {
        const float r = std::max(kFallbackDotRadius, icon_size * 0.28f);
        DrawFallbackDot(dl, pos, r, color);
    }

    if (show_distance && distance_m > 0.5f && std::isfinite(distance_m)) {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%.0fm", distance_m);
        const ImVec2 ts = ImGui::CalcTextSize(buf);
        const ImVec2 tp(pos.x - ts.x * 0.5f, pos.y + icon_size * 0.55f + 2.0f);
        dl->AddText(ImVec2(tp.x + 1.0f, tp.y + 1.0f), IM_COL32(0, 0, 0, 180), buf);
        dl->AddText(tp, color.dot, buf);
    }
}

void DrawRadarFrame(ImDrawList* dl, const V2& center, float radius) {
    const ImVec2 c(center.x, center.y);
    dl->AddCircle(c, radius, IM_COL32(255, 255, 255, 70), 100, 1.0f);

    const ImU32 cross = IM_COL32(255, 255, 255, 48);
    dl->AddLine(ImVec2(center.x - radius, center.y),
                ImVec2(center.x + radius, center.y), cross, 1.0f);
    dl->AddLine(ImVec2(center.x, center.y - radius),
                ImVec2(center.x, center.y + radius), cross, 1.0f);

    // 刻度盘的角度是固定的 72 个 5° 步进,跟 center/radius 无关。以前每帧现算
    // 72 次 cos + 72 次 sin(144 次 libm 调用),现在进程内只算一次。
    struct TickEntry { float ca, sa, len; };
    static const auto kTicks = [] {
        std::array<TickEntry, 72> t{};
        for (int i = 0; i < 72; ++i) {
            const int deg = i * 5;
            const float a = deg * kDeg2Rad;
            t[i].ca = std::cos(a);
            t[i].sa = std::sin(a);
            t[i].len = (deg % 90) == 0 ? 8.0f : ((deg % 30) == 0 ? 5.0f : 3.0f);
        }
        return t;
    }();

    for (const TickEntry& t : kTicks) {
        const float inner = radius - t.len;
        dl->AddLine(ImVec2(center.x + t.ca * inner, center.y + t.sa * inner),
                    ImVec2(center.x + t.ca * radius, center.y + t.sa * radius),
                    IM_COL32(255, 255, 255, 40), 1.0f);
    }
}

// EspAssetManager::GetHeroAvatar 每次都要拿它内部那把 mutex(ESP 那条路径也在抢),
// 而雷达上同一局最多十来个 hero_id、每帧还要问两次(avatar_id 不中再问 hero_id)。
// 一帧内答案不可能变 —— 按 id 记住结果, 每个 id 一帧只穿一次锁。
// (只有渲染线程调用, thread_local 即可。)
// 这一帧内 "hero id → texture" 的解析结果。纹理本身由 EspAssetManager 持有,
// 这里只是避免重复穿它那把 mutex —— 每帧开头 clear(), 绝不跨帧持有 ImTextureID
// (渲染器重建会 InvalidateRendererAssets 把纹理全删掉)。只有渲染线程会碰。
struct HeroIconCacheEntry { int id; ImTextureID tex; bool ok; };
thread_local std::vector<HeroIconCacheEntry> g_hero_icon_frame_cache;

ImTextureID LookupHeroIconCached(int id, bool* out_ok) {
    for (const HeroIconCacheEntry& e : g_hero_icon_frame_cache) {
        if (e.id == id) { *out_ok = e.ok; return e.tex; }
    }
    const titan::codv::EspTextureAsset* avatar =
        titan::codv::EspAssetManager::instance().GetHeroAvatar(id);
    HeroIconCacheEntry entry{id, 0, false};
    if (avatar && avatar->valid()) {
        entry.tex = (ImTextureID)avatar->texture_id;
        entry.ok = true;
    }
    g_hero_icon_frame_cache.push_back(entry);
    *out_ok = entry.ok;
    return entry.tex;
}

// EspAssetManager::GetHeroAvatar 每次都要拿它内部那把 mutex(ESP 那条路径也在抢),
// 而雷达上同一局最多十来个 hero_id、每人每帧还要问两次(avatar_id 不中再问 hero_id)。
ImTextureID ResolveHeroIcon(int avatar_id, int hero_id, bool* out_ok) {
    *out_ok = false;
    ImTextureID tex = 0;
    if (avatar_id > 0) {
        tex = LookupHeroIconCached(avatar_id, out_ok);
    }
    if (!*out_ok && hero_id > 0 && hero_id != avatar_id) {
        tex = LookupHeroIconCached(hero_id, out_ok);
    }
    return *out_ok ? tex : 0;
}

} // namespace

void DrawOverlayMinimap(const FReaderSnapshot& snapshot,
                        const CheatConfig& cfg,
                        const FSelfData* self_override) {
    if (!cfg.misc.show_overlay_minimap) return;
    const FSelfData& self = (self_override != nullptr && self_override->bCameraValid)
        ? *self_override
        : snapshot.SelfData;
    if (!self.bValid || !self.bCameraValid) return;

    ImGuiIO& io = ImGui::GetIO();
    const float sw = io.DisplaySize.x;
    const float sh = io.DisplaySize.y;
    if (sw <= 0.0f || sh <= 0.0f) return;

    const float radar_size = std::clamp(cfg.radar.radar_size, kRadarSizeMin, kRadarSizeMax);
    const float radius = radar_size * kZenithSizeToScale;
    const V2 center = {
        std::clamp(cfg.radar.radar_x, 0.0f, sw),
        std::clamp(cfg.radar.radar_y, 0.0f, sh),
    };

    const bool small_map = cfg.radar.small_map_mode;
    MapId map_id = MapId::Unknown;
    if (small_map) {
        map_id = DetectCurrentMap();
    }
    const MapRadarInfo* map_info = LookupMapRadarInfo(map_id);
    Vector3 projection_origin = self.Position;
    float effective_scale = std::max(1.0f, cfg.radar.radar_scale);
    if (map_info != nullptr) {
        projection_origin.x = map_info->center_x;
        projection_origin.y = map_info->center_y;
        effective_scale = std::max(0.5f, map_info->scale * (100.0f / radar_size));
    }
    const int my_team = self.TeamId;

    const float icon_size = std::clamp(
        cfg.radar.radar_icon_size, kRadarIconSizeMin, kRadarIconSizeMax);

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    DrawRadarFrame(dl, center, radius);

    g_hero_icon_frame_cache.clear();

    for (const auto& cd : snapshot.Characters) {
        const titan::codv::TargetRuntimeState target_state =
            titan::codv::BuildTargetRuntimeState(cd, self);
        if (!titan::codv::IsTargetUsableForRadar(target_state)) continue;

        const bool teammate = (my_team > 0 && cd.TeamId > 0 && cd.TeamId == my_team);
        if (self.PawnAddress != 0 && cd.Address == self.PawnAddress) continue;

        const V2 p = WorldToRadarByCamera(
            cd.Position, projection_origin, self.CameraRotation.Yaw, effective_scale, center);
        if (!IsFinitePoint(p)) continue;

        const float dx = p.x - center.x;
        const float dy = p.y - center.y;
        if (std::fabs(dx) > radius || std::fabs(dy) > radius) {
            continue;
        }

        const TeamColor color = ColorForTeam(cd.TeamId, teammate, cd.bIsBot);
        const float yaw_rel = cd.bRotationValid ? (cd.Rotation.Yaw - SelfYawDeg(self)) : 0.0f;

        bool has_icon = false;
        ImTextureID icon = 0;
        if (cfg.radar.radar_agent_icon && !cd.bIsBot) {
            icon = ResolveHeroIcon(cd.AvatarId, cd.HeroId, &has_icon);
        }

        const float dxw = cd.Position.x - self.Position.x;
        const float dyw = cd.Position.y - self.Position.y;
        const float dzw = cd.Position.z - self.Position.z;
        const float distance_m =
            std::sqrt(dxw * dxw + dyw * dyw + dzw * dzw) / 100.0f;

        DrawPlayerMarker(dl,
                         p,
                         yaw_rel,
                         color,
                         cd.bIsBot ? icon_size * 0.75f : icon_size,
                         icon,
                         has_icon,
                         distance_m,
                         true);
    }

    const FSpikeState& sp = snapshot.SpikeState;
    if (sp.bActive && sp.bPositionValid && sp.Position.IsFinite() && !sp.Position.IsZero()) {
        V2 p = WorldToRadarByCamera(
            sp.Position, projection_origin, self.CameraRotation.Yaw, effective_scale, center);
        if (IsFinitePoint(p)) {
            const float dx = p.x - center.x;
            const float dy = p.y - center.y;
            if (std::fabs(dx) <= radius && std::fabs(dy) <= radius) {
                dl->AddQuadFilled(
                    ImVec2(p.x, p.y - kSpikeHalf - 1.0f),
                    ImVec2(p.x + kSpikeHalf + 1.0f, p.y),
                    ImVec2(p.x, p.y + kSpikeHalf + 1.0f),
                    ImVec2(p.x - kSpikeHalf - 1.0f, p.y),
                    IM_COL32(255, 200, 0, 255));
                dl->AddQuad(
                    ImVec2(p.x, p.y - kSpikeHalf - 1.0f),
                    ImVec2(p.x + kSpikeHalf + 1.0f, p.y),
                    ImVec2(p.x, p.y + kSpikeHalf + 1.0f),
                    ImVec2(p.x - kSpikeHalf - 1.0f, p.y),
                    IM_COL32(0, 0, 0, 180), 1.2f);
            }
        }
    }
}

} // namespace titan::radar
