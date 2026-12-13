#include "game/reader.h"
#include "game/game_state.h"
#include "game/visibility/los_cache.h"
#include "game/visibility/visible_scene.h"
#include "game/physx_bridge/PhysxBridge.h"
#include <algorithm>
#include <cmath>

void FDataReader::UpdateLineOfSight(BaseRW* drv, const CheatConfig& cfg) {
    auto& visibility = codv::visibility::SceneManager::Instance();

    // 配置代际(对方 qword_180EB4D90,菜单侧写)。对方是"改一次菜单项 ++ 一次",
    // Titan 这边配置是整份泵下来的,所以把影响 LOS 结论的字段打成一个指纹交给
    // los_cache,它自己判变没变。少一个字段 = 改了设置但缓存最多 251ms 不认账。
    uint64_t los_tag = 1469598103934665603ull;
    auto mix = [&los_tag](uint64_t v) {
        los_tag = (los_tag ^ v) * 1099511628211ull;
    };
    mix(static_cast<uint64_t>(cfg.player.cover_render_mode));
    mix(cfg.physx.enabled ? 1u : 0u);
    mix(cfg.physx.use_line_of_sight ? 1u : 0u);
    mix(cfg.physx.dynamic_smoke ? 1u : 0u);
    mix(static_cast<uint64_t>(static_cast<uint32_t>(cfg.physx.refresh_interval_ms)));
    mix(cfg.anti_flash.enabled ? 1u : 0u);
    codv::visibility::SetLosConfigTag(los_tag);

    const bool cover_needs_physx =
        cfg.physx.enabled && cfg.physx.use_line_of_sight &&
        NeedsPhysxLineOfSight(cfg);
    const bool anti_flash_needs_physx = cfg.anti_flash.enabled;

    if ((cover_needs_physx || anti_flash_needs_physx) &&
        SelfData.bValid &&
        drv != nullptr) {
        // 每 reader 帧(30~240Hz)只泵刷新间隔。原来还泵 cache_mode(配置里没有读写键,
        // 恒 0) 和 self-exclusion(消费者已删,写了没人读) —— 三个 SceneManager::mutex_
        // 白拿,而这把锁跟 Shutdown 是同一把。
        visibility.SetRefreshIntervalMs(cfg.physx.refresh_interval_ms);
        visibility.SetDiagnosticsEnabled(cfg.physx.debug_hint);
        // ESP and ordinary aim have no universal distance limit. Bound against
        // every currently queryable actor/item, not a fabricated ESP setting.
        // Any unknown/nonfinite endpoint keeps the conservative full range.
        const Vector3 origin=SelfData.ViewOrigin.IsFinite() && !SelfData.ViewOrigin.IsZero()
            ? SelfData.ViewOrigin : SelfData.Position;
        float radius=2000.f;
        bool unknown=!origin.IsFinite();
        const auto include=[&](const Vector3& point) {
            if (!point.IsFinite()) {unknown=true;return;}
            radius=std::max(radius,origin.Distance(point)+2000.f);
        };
        // Only LOS consumers need to widen the DynamicRigid interest sphere.
        // Iterating every cached actor/item every reader frame was wasted work
        // when cover coloring, anti-flash and aim were all disabled.
        const bool esp_los = cfg.misc.enable_esp && cfg.player.cover_color_enabled;
        const bool aim_los = cfg.gyro.enabled || cfg.touch.enabled;
        for (const auto& pair:KnownActors) {
            if (!esp_los && !aim_los && !cfg.anti_flash.enabled) break;
            const auto& character=pair.second;
            if (!character.HasValidPosition()) continue;
            include(character.Position);
            if (character.BonePositions.bHasAny) {
                include(character.BonePositions.Head);include(character.BonePositions.Pelvis);
            }
        }
        if (cfg.anti_flash.enabled || esp_los) {
            for (const auto& pair:KnownItems) include(pair.second.Position);
        }
        for (const auto& aim:cfg.aim_weapon.groups)
            if (aim.enabled && std::isfinite(aim.max_aim_distance))
                radius=std::max(radius,std::clamp(aim.max_aim_distance,1.f,500.f)*100.f+2000.f);
        if (cfg.gyro.enabled && std::isfinite(cfg.gyro.max_aim_distance))
            radius=std::max(radius,std::clamp(cfg.gyro.max_aim_distance,1.f,500.f)*100.f+2000.f);
        if (origin.IsFinite()) physx_set_dynamic_interest(origin.x,origin.y,origin.z,unknown?500000.f:radius);
        visibility.Initialize(drv,
                              GameState::GetPid(),
                              GameState::GetLibUE4());
    }
}
