#include "dynamic_occluder.h"

#include "../ue4/UE4Offsets.h"
#include "../physx_bridge/PhysxBridge.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <utility>

namespace codv::visibility {

namespace {

// ---- fn_001805ea5a4 / fn_001805e9a54 / fn_001805ed0ec 的硬编码常量 ----
constexpr float kTrailMinSpeedSq   = 810000.0f;  // |v_xy| >= 900 uu/s
constexpr float kTrailMinMoveSq    = 9.0f;       // 位移 >= 3 单位
constexpr float kTrailSpeedRatioSq = 3.24e6f;    // v15*1e6 vs dt^2*3.24e6 -> 1.8 单位/ms
constexpr uint64_t kTrailSegmentGapMs   = 250;   // dt-1 > 0xF9
constexpr float kFreezeMoveSq           = 4.0f;
constexpr uint64_t kFreezeStationaryMs  = 150;
constexpr uint64_t kBulletGoneFreezeMs  = 20;
constexpr uint64_t kNodeEvictMs         = 250;

// ---- 赛博笼（fn_00180555D20）----
constexpr uint64_t kCageLifetimeMs = 7000;
constexpr float kCageRadius = 380.0f;
constexpr float kCageZLift  = 4.0f;
constexpr float kCageHeight = 320.0f;
constexpr float kGenericSmokeRadius = 420.0f;
constexpr float kGenericSmokeHalfHeight = 260.0f;

// ---- 消费端（fn_00180560288）----
constexpr float kSlabHalfThickness = 12.0f;   // 墙板垂直半厚，硬编码
constexpr float kSlabZPad          = 1.0f;    // Z 区间上下各放宽 1

// Titan 侧防御：对方只判有限性，但我们是跨进程读，一次垃圾读能造出一块横跨
// 整张图的墙板。地图坐标绝对值上限 100000（见坐标池边界），这里留 5 倍余量。
constexpr float kWorldAbsLimit = 500000.0f;
// 同上：轨迹点数封顶。对方靠「冻结后不再追加」自然收敛，我们多一道兜底。
constexpr size_t kMaxTrailPoints = 4096;

constexpr uint8_t kRegistryMaxMiss = 3;

// ---- 发布内容哈希（0x1805435A4-0x1805435C0 的 MOVK 序列）----
constexpr uint64_t kFnvSeed  = 0x14650FB0739D0383ull;
constexpr uint64_t kFnvPrime = 0x100000001B3ull;

uint64_t FloatBits(float v)
{
    uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    return static_cast<uint64_t>(bits);
}

bool SaneWorldVec(const Vector3& v)
{
    if (!v.IsFinite() || v.IsZero()) {
        return false;
    }
    return std::fabs(v.x) <= kWorldAbsLimit &&
           std::fabs(v.y) <= kWorldAbsLimit &&
           std::fabs(v.z) <= kWorldAbsLimit;
}

bool ContainsSub(const std::string& hay, const char* needle)
{
    return hay.find(needle) != std::string::npos;
}

// value(t) = base + dir*t 必须落在 [lo,hi]，把可行的 t 区间与 [t_min,t_max] 求交。
bool ClipInterval(float base, float dir, float lo, float hi, float& t_min, float& t_max)
{
    if (std::fabs(dir) < 1e-12f) {
        return base >= lo && base <= hi;
    }
    float ta = (lo - base) / dir;
    float tb = (hi - base) / dir;
    if (ta > tb) {
        std::swap(ta, tb);
    }
    if (ta > t_min) t_min = ta;
    if (tb < t_max) t_max = tb;
    return t_min <= t_max;
}

} // namespace

// ---------------------------------------------------------------------------
// 类名分类器 —— 对方 0x1805414DC–0x180541CE8 + fn_00180561f80
// 匹配方式逐条对齐：ToxicScreen 整串精确、VI_E_Pro 前缀必须命中 index 0、
// 其余全部子串。
// ---------------------------------------------------------------------------
EDynamicOccluderClass ClassifyDynamicOccluder(const std::string& name)
{
    if (name.size() < 16) {
        return EDynamicOccluderClass::None;
    }

    // Viper：先判整串精确，再判前缀，顺序不能反（ToxicScreen 不以 Pro 开头，
    // 但前缀分支是「index 0 命中即算」，先跑精确串更省一次扫描）。
    if (name == "BP_AGT_VI_E_ToxicScreen_C") {
        return EDynamicOccluderClass::ViperWall;
    }
    if (name.rfind("BP_AGT_VI_E_Pro", 0) == 0) {
        return EDynamicOccluderClass::ViperBullet;
    }

    if (ContainsSub(name, "BP_AGT_PH_C_BlazeWall_New_C"))  return EDynamicOccluderClass::PhoenixWall;
    if (ContainsSub(name, "BP_AGT_PH_C_BulletActor_C"))    return EDynamicOccluderClass::PhoenixBullet;
    if (ContainsSub(name, "BP_AGT_HA_Q_BlazeWall_C"))      return EDynamicOccluderClass::HarborWall;
    if (ContainsSub(name, "BP_AGT_HA_Q_BulletActor_C"))    return EDynamicOccluderClass::HarborBullet;
    if (ContainsSub(name, "BP_AGT_NE_C_WallActor_New_C"))  return EDynamicOccluderClass::NeonWall;
    if (ContainsSub(name, "BP_AGT_NE_C_CosmeticBullet_C")) return EDynamicOccluderClass::NeonBullet;

    // 赛博笼：两个类名都是子串匹配（GAA_ 那条不含 BP_ 前缀，必须单列）。
    if (ContainsSub(name, "BP_AGT_CY_Q_BulletActor_C") ||
        ContainsSub(name, "GAA_AGT_CY_Q_BulletActor_C")) {
        return EDynamicOccluderClass::CypherCage;
    }

    return EDynamicOccluderClass::None;
}

DynamicOccluders& DynamicOccluders::Instance()
{
    static DynamicOccluders inst;
    return inst;
}

void DynamicOccluders::Observe(uintptr_t actor, EDynamicOccluderClass kind)
{
    if (actor == 0 || kind == EDynamicOccluderClass::None) {
        return;
    }
    auto it = registry_.find(actor);
    if (it == registry_.end() || it->second.kind != kind) {
        dirty_.store(true, std::memory_order_release);
        physx_wake_dynamic();
    }
    auto& entry = registry_[actor];
    entry.kind = kind;
    entry.miss = 0;
}

void DynamicOccluders::Clear()
{
    dirty_.store(false, std::memory_order_release);
    std::unordered_map<uintptr_t, FRegistryEntry>{}.swap(registry_);
    std::unordered_map<uintptr_t, uint64_t>{}.swap(cage_spawn_ms_);
    for (auto& pipe : pipelines_) {
        decltype(pipe.nodes){}.swap(pipe.nodes);
    }
    Publish({}, {});
}

// ---------------------------------------------------------------------------
// 观测记录 —— 对方 56 字节 / stride 0x38，组装于 0x180541D00–0x180541E34
// 五个偏移全部来自 XOR 0x5A3C7E1D 解密的全局常量，与瓦 SDK 完全吻合。
// ---------------------------------------------------------------------------
bool DynamicOccluders::ReadObservation(BaseRW* drv, uintptr_t actor,
                                       EDynamicOccluderClass kind,
                                       FObservation& out) const
{
    const bool is_trail_bullet =
        kind == EDynamicOccluderClass::PhoenixBullet ||
        kind == EDynamicOccluderClass::HarborBullet ||
        kind == EDynamicOccluderClass::NeonBullet ||
        kind == EDynamicOccluderClass::ViperBullet;
    const bool requires_visible_actor =
        is_trail_bullet || kind == EDynamicOccluderClass::GenericSmoke;

    // 弹体读 actor+0x61（解密自 n1513913980 ^ 0x5A3C7E1D），置位则整条记录丢弃。
    // 墙 actor 不走这道闸门 —— 对方同样只对弹体判。
    // 0x61 是位域字节，这里按 bHidden 位取（与 HasInactiveActorFlags 同源），
    // 不用整字节非零：同字节的其它标志与「弹体还在飞」无关。
    if (requires_visible_actor) {
        const uint8_t flags = drv->read<uint8_t>(
            actor + UE4::Offsets::AActor::bHidden);
        if ((flags & UE4::Offsets::AActor::bHiddenMask) != 0) {
            return false;
        }
    }

    const uintptr_t root = drv->read<uintptr_t>(
        actor + UE4::Offsets::AActor::RootComponent);
    if (!UE4::Offsets::Address::IsValid(root)) {
        return false;
    }

    Vector3 pos{};
    if (!drv->readv(root + UE4::Offsets::USceneComponent::WorldLocation,
                    &pos, sizeof(pos))) {
        return false;
    }
    if (!SaneWorldVec(pos)) {
        return false;
    }

    out = {};
    out.actor = actor;
    out.pos = pos;
    out.owner = drv->read<uintptr_t>(actor + UE4::Offsets::AActor::Owner);
    out.instigator = drv->read<uintptr_t>(actor + UE4::Offsets::AActor::Instigator);

    if (is_trail_bullet) {
        Vector3 vel{};
        if (drv->readv(root + UE4::Offsets::USceneComponent::ComponentVelocity,
                       &vel, sizeof(vel)) && vel.IsFinite()) {
            out.vel = vel;
        }
    }

    // stateOK (0x180541DC8–0x180541DFC): Viper 毒墙读 actor+0x990，(b & 0xFE) == 4
    // 才算有效；其余类一律 1。
    if (kind == EDynamicOccluderClass::ViperWall) {
        const uint8_t state = drv->read<uint8_t>(actor + 0x990);
        out.state_ok = (state & 0xFEu) == 4u;
    } else {
        out.state_ok = true;
    }
    return true;
}

// ---------------------------------------------------------------------------
// 轨迹点追加器 —— fn_001805ea5a4 逐条对齐（FINDINGS §5.5）
// ---------------------------------------------------------------------------
void DynamicOccluders::AppendTrailPoint(FTrailNode& node, const Vector3& pos,
                                        uint64_t now_ms, float vel_x, float vel_y)
{
    if (!node.appender_init) {
        node.last_pos = pos;
        node.last_pos_ms = now_ms;
        node.appender_init = true;
        return;
    }

    const float speed_sq = vel_x * vel_x + vel_y * vel_y;
    const bool fast_enough = ::isfinite(speed_sq) && speed_sq >= kTrailMinSpeedSq;

    const uint64_t dt = (now_ms > node.last_pos_ms) ? (now_ms - node.last_pos_ms) : 0;
    const float dx = pos.x - node.last_pos.x;
    const float dy = pos.y - node.last_pos.y;
    const float move_sq = dx * dx + dy * dy;
    const bool move_finite = ::isfinite(move_sq);
    const bool moved_enough = move_finite && move_sq >= kTrailMinMoveSq;

    // v17: !(move_sq * 1e6 < dt^2 * 3.24e6) —— 等价「速度 >= 1.8 单位/ms」
    const double dt_d = static_cast<double>(dt);
    const bool fast_ratio =
        move_finite &&
        !(static_cast<double>(move_sq) * 1.0e6 <
          dt_d * dt_d * static_cast<double>(kTrailSpeedRatioSq));

    const int need_confirm = node.wall_anchored ? 1 : 2;

    if (node.trail_open) {
        if (node.pts.size() < kMaxTrailPoints) {
            node.pts.push_back({pos.x, pos.y, node.anchor_z});
            node.ts.push_back(now_ms);
        }
    } else {
        const bool moving = node.wall_anchored
                                ? moved_enough
                                : ((fast_enough && moved_enough) || fast_ratio);
        if (moving) {
            if (node.confirm_count == 0) {
                // 「运动起点」(node+96/+104)：对方在轨迹开启时读它作为 a7==0 的首点
                // 与 anchorZ。写点位置未在反汇编里定位到，取「第一次判定为运动的
                // 那一帧的上一帧位置」——语义上唯一说得通的解释。
                node.motion_start = node.last_pos;
            }
            ++node.confirm_count;
            if (node.confirm_count >= need_confirm) {
                // LABEL_46：开轨迹
                node.anchor_z = node.wall_anchored ? node.wall_pos.z : node.motion_start.z;
                const float first_x = node.wall_anchored ? node.wall_pos.x : node.motion_start.x;
                const float first_y = node.wall_anchored ? node.wall_pos.y : node.motion_start.y;
                node.pts.clear();
                node.ts.clear();
                node.trail_open = true;
                node.pts.push_back({first_x, first_y, node.anchor_z});
                node.ts.push_back(now_ms);
            }
        } else {
            node.confirm_count = 0;
        }
    }

    // 冻结：仅 a7 == 1（Neon / Viper），轨迹已开且尚未冻结。
    if (node.wall_anchored && node.trail_open && !node.frozen) {
        if (dt > kTrailSegmentGapMs || !move_finite || move_sq > kFreezeMoveSq) {
            node.stationary_since_ms = 0;
        } else if (node.stationary_since_ms == 0) {
            node.stationary_since_ms = now_ms;
        } else if (now_ms - node.stationary_since_ms >= kFreezeStationaryMs) {
            node.freeze_stamp_ms = now_ms;
            node.frozen = true;
        }
    }

    node.last_pos = pos;
    node.last_pos_ms = now_ms;
}

// ---------------------------------------------------------------------------
// 轨迹记录器 —— fn_001805e9a54 的七个相位（FINDINGS §5.4）
// 相位 2（按刷新表续命）与相位 3 在我们这里是同一件事：墙记录本帧在场即续命，
// 所以合并进相位 3。
// ---------------------------------------------------------------------------
void DynamicOccluders::RunTrailRecorder(FWallPipeline& pipe,
                                        const std::vector<FObservation>& walls,
                                        const std::vector<FObservation>& bullets,
                                        uint64_t now_ms)
{
    // 相位 1
    for (auto& [key, node] : pipe.nodes) {
        (void)key;
        node.matched_this_tick = false;
        // TTL 从「冻结时刻」起算。未冻结的节点 freeze_stamp_ms 为 0，不能参与
        // 比较，否则新节点会在插入的同一拍被判过期。
        if (pipe.ttl_ms != 0 && node.freeze_stamp_ms != 0 &&
            now_ms - node.freeze_stamp_ms >= pipe.ttl_ms) {
            node.expired = true;
        }
    }

    // 相位 3：墙 actor find-or-insert
    for (const auto& wall : walls) {
        auto& node = pipe.nodes[wall.actor];
        node.wall_actor = wall.actor;
        node.wall_anchored = pipe.wall_anchored;
        node.state_ok = wall.state_ok;
        node.wall_pos = wall.pos;
        node.last_seen_ms = now_ms;
        node.alive = true;
        if (wall.owner != 0) node.wall_owner = wall.owner;
        if (wall.instigator != 0) node.wall_instigator = wall.instigator;
    }

    // 相位 4：已绑定节点找到对应弹体
    std::vector<bool> bullet_taken(bullets.size(), false);
    for (auto& [key, node] : pipe.nodes) {
        (void)key;
        if (!node.bound || node.bound_bullet == 0) {
            continue;
        }
        for (size_t i = 0; i < bullets.size(); ++i) {
            if (bullets[i].actor != node.bound_bullet) {
                continue;
            }
            bullet_taken[i] = true;
            node.matched_this_tick = true;
            node.bullet_seen_ms = 0;   // 重置「弹体消失」计时
            if (!node.frozen) {
                AppendTrailPoint(node, bullets[i].pos, now_ms,
                                 bullets[i].vel.x, bullets[i].vel.y);
            }
            break;
        }
    }

    // 相位 5：未绑定弹体按优先级挑空闲节点。
    // 对方的三档判据是三个指针相等比较（rec+8 = Owner, rec+16 = Instigator）；
    // 同分再比墙位置与弹体位置的平方距离。这里按「同源优先」重建：
    //   3 = 弹体 Owner 就是墙 actor；2 = Instigator 相同；1 = Owner 相同。
    for (size_t i = 0; i < bullets.size(); ++i) {
        if (bullet_taken[i]) {
            continue;
        }
        const FObservation& bullet = bullets[i];
        FTrailNode* best = nullptr;
        int best_score = 0;
        float best_dist_sq = 0.f;
        for (auto& [key, node] : pipe.nodes) {
            (void)key;
            if (node.bound || node.expired || !node.alive) {
                continue;
            }
            int score = 0;
            if (bullet.owner != 0 && bullet.owner == node.wall_actor) {
                score = 3;
            } else if (bullet.instigator != 0 && bullet.instigator == node.wall_instigator) {
                score = 2;
            } else if (bullet.owner != 0 && bullet.owner == node.wall_owner) {
                score = 1;
            }
            if (score == 0) {
                continue;
            }
            const Vector3 d = bullet.pos - node.wall_pos;
            const float dist_sq = d.x * d.x + d.y * d.y + d.z * d.z;
            if (best == nullptr || score > best_score ||
                (score == best_score && dist_sq < best_dist_sq)) {
                best = &node;
                best_score = score;
                best_dist_sq = dist_sq;
            }
        }
        if (best == nullptr) {
            continue;
        }
        best->bound = true;
        best->bound_bullet = bullet.actor;
        best->stationary_since_ms = 0;
        best->matched_this_tick = true;
        best->bullet_seen_ms = 0;
        if (!best->frozen) {
            AppendTrailPoint(*best, bullet.pos, now_ms, bullet.vel.x, bullet.vel.y);
        }
    }

    // 相位 6：弹体消失 20 ms 即冻结轨迹
    for (auto& [key, node] : pipe.nodes) {
        (void)key;
        if (node.frozen || node.expired || !node.alive || node.matched_this_tick) {
            continue;
        }
        if (!node.bound) {
            continue;
        }
        if (node.bullet_seen_ms == 0) {
            node.bullet_seen_ms = now_ms;
        } else if (now_ms - node.bullet_seen_ms >= kBulletGoneFreezeMs) {
            node.frozen = true;
            node.freeze_stamp_ms = now_ms;
        }
    }

    // 相位 7：250 ms 未刷新（或已过期）的节点整体逐出
    for (auto it = pipe.nodes.begin(); it != pipe.nodes.end();) {
        const bool stale = now_ms > it->second.last_seen_ms &&
                           now_ms - it->second.last_seen_ms >= kNodeEvictMs;
        if (it->second.expired || stale) {
            it = pipe.nodes.erase(it);
        } else {
            ++it;
        }
    }
}

// ---------------------------------------------------------------------------
// 墙板生成器 —— fn_001805ed0ec（FINDINGS §5.6）
// ---------------------------------------------------------------------------
void DynamicOccluders::EmitWallSlabs(const FWallPipeline& pipe,
                                     std::vector<FWallSlab>& out) const
{
    for (const auto& [key, node] : pipe.nodes) {
        (void)key;
        if (!node.frozen || node.expired || !node.state_ok) {
            continue;   // +0x9F==1 / +0xA1 bit0==0 / +0xA2==1
        }
        size_t count = std::min(node.pts.size(), node.ts.size());

        // ageGate：裁掉时间戳新于 (冻结戳 - ageGate) 的尾部点，避免墙比游戏里
        // 实际生成的墙「跑在前面」。Neon（ageGate=0）不裁。
        if (pipe.age_gate_ms != 0) {
            const uint64_t stamp = node.freeze_stamp_ms;
            if (stamp <= pipe.age_gate_ms) {
                continue;
            }
            const uint64_t cutoff = stamp - pipe.age_gate_ms;
            while (count > 0 && node.ts[count - 1] > cutoff) {
                --count;
            }
        }
        if (count < 2) {
            continue;
        }

        float perp_x = 0.f;
        float perp_y = 0.f;
        if (pipe.half_width > 0.f) {
            const float dx = node.pts[count - 1].x - node.pts[0].x;
            const float dy = node.pts[count - 1].y - node.pts[0].y;
            const float len = std::sqrt(dx * dx + dy * dy);
            if (!::isfinite(len) || !(len > 0.001f)) {
                continue;
            }
            perp_x = -dy / len * pipe.half_width;
            perp_y = dx / len * pipe.half_width;
        }

        const float z_min = node.anchor_z - pipe.z_down;
        const float z_max = node.anchor_z + pipe.z_up;

        for (size_t i = 1; i < count; ++i) {
            const Vector3& a = node.pts[i - 1];
            const Vector3& b = node.pts[i];
            FWallSlab slab{};
            slab.handle = node.wall_actor;
            slab.z_min = z_min;
            slab.z_max = z_max;

            slab.ax = a.x + perp_x;
            slab.ay = a.y + perp_y;
            slab.bx = b.x + perp_x;
            slab.by = b.y + perp_y;
            out.push_back(slab);

            if (pipe.half_width > 0.f) {
                slab.ax = a.x - perp_x;
                slab.ay = a.y - perp_y;
                slab.bx = b.x - perp_x;
                slab.by = b.y - perp_y;
                out.push_back(slab);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// 赛博笼圆柱 —— FINDINGS §4.3 / §4.4
// 对方的「生成时刻」来自 GameplayTag 激活态解析（Activated.Start /
// Ability.ActorState.Activated.End）。那条链是 fn_001805ebc58/ebd80/ec074 三级
// 标签容器遍历，这里退化为「首次看到该 actor 的时刻」——寿命窗口长度与位置
// 参数完全一致，只有起点可能早于真正的激活时刻。
// ---------------------------------------------------------------------------
void DynamicOccluders::EmitCypherCages(const std::vector<FObservation>& cages,
                                       uint64_t now_ms,
                                       std::vector<FSmokeCylinder>& out)
{
    for (const auto& cage : cages) {
        uint64_t& stamp = cage_spawn_ms_[cage.actor];
        if (stamp == 0) {
            stamp = now_ms;
        }
        if (now_ms < stamp) {
            continue;
        }
        if (now_ms - stamp >= kCageLifetimeMs) {
            continue;
        }
        FSmokeCylinder cyl{};
        cyl.handle = cage.actor;
        cyl.cx = cage.pos.x;
        cyl.cy = cage.pos.y;
        cyl.radius = kCageRadius;
        cyl.z_min = cage.pos.z + kCageZLift;
        cyl.z_max = cyl.z_min + kCageHeight;
        out.push_back(cyl);
    }
}

void DynamicOccluders::EmitGenericSmokes(
    const std::vector<FObservation>& smokes,
    std::vector<FSmokeCylinder>& out) const
{
    for (const auto& smoke : smokes) {
        if (!smoke.state_ok || !SaneWorldVec(smoke.pos)) {
            continue;
        }
        FSmokeCylinder cyl{};
        cyl.handle = smoke.actor;
        cyl.cx = smoke.pos.x;
        cyl.cy = smoke.pos.y;
        cyl.radius = kGenericSmokeRadius;
        cyl.z_min = smoke.pos.z - kGenericSmokeHalfHeight;
        cyl.z_max = smoke.pos.z + kGenericSmokeHalfHeight;
        out.push_back(cyl);
    }
}

// ---------------------------------------------------------------------------
// 内容哈希 —— 对方 0x180543594–0x180543684，标准 FNV-1a（64 位）。
//
//   h = (wallCount ^ 0x14650FB0739D0383) * 0x100000001B3
//   每块墙板喂 7 个字段：handle(u64) / ax / ay / bx / by / zMin / zMax
//   h = (h ^ cylCount) * prime
//   每根圆柱喂 6 个字段：handle(u64) / cx / cy / radius / zMin / zMax
//
// 逐指令核过两处细节，别"顺手补齐"：
//  1. 对方墙板记录是 40 字节 {u64; Vector3 a; Vector3 b; float z0,z1}，哈希
//     **跳过** a.z(+0x10) 与 b.z(+0x1C) —— 端点 Z 是从 anchorZ 派生的冗余量。
//     圆柱记录 32 字节同理跳过 center.z(+0x10)。Titan 的结构体本来就只存被喂的
//     那几个字段，逐字段一一对应。
//  2. LDP 取的是 W 寄存器，零扩展进 X。所以是 h ^= (uint64_t)(uint32_t)bits，
//     不是符号扩展。
// ---------------------------------------------------------------------------
uint64_t DynamicOccluders::ContentHash(const std::vector<FWallSlab>& walls,
                                       const std::vector<FSmokeCylinder>& cylinders)
{
    uint64_t h = (static_cast<uint64_t>(walls.size()) ^ kFnvSeed) * kFnvPrime;
    for (const auto& w : walls) {
        h = (h ^ static_cast<uint64_t>(w.handle)) * kFnvPrime;
        h = (h ^ FloatBits(w.ax)) * kFnvPrime;
        h = (h ^ FloatBits(w.ay)) * kFnvPrime;
        h = (h ^ FloatBits(w.bx)) * kFnvPrime;
        h = (h ^ FloatBits(w.by)) * kFnvPrime;
        h = (h ^ FloatBits(w.z_min)) * kFnvPrime;
        h = (h ^ FloatBits(w.z_max)) * kFnvPrime;
    }

    h = (h ^ static_cast<uint64_t>(cylinders.size())) * kFnvPrime;
    for (const auto& c : cylinders) {
        h = (h ^ static_cast<uint64_t>(c.handle)) * kFnvPrime;
        h = (h ^ FloatBits(c.cx)) * kFnvPrime;
        h = (h ^ FloatBits(c.cy)) * kFnvPrime;
        h = (h ^ FloatBits(c.radius)) * kFnvPrime;
        h = (h ^ FloatBits(c.z_min)) * kFnvPrime;
        h = (h ^ FloatBits(c.z_max)) * kFnvPrime;
    }
    return h;
}

void DynamicOccluders::Publish(std::vector<FWallSlab>&& walls,
                               std::vector<FSmokeCylinder>&& cylinders)
{
    const bool any = !walls.empty() || !cylinders.empty();

    // 清空路径对方在 0x180542BEC 直接 `STR XZR` 把哈希写 0（不走 FNV），
    // 这里照抄：空集合的哈希恒为 0，代际只在「之前非空」时才 ++。
    const uint64_t hash = any ? ContentHash(walls, cylinders) : 0;
    bool changed=false;
    {
        std::lock_guard<std::mutex> lock(publish_mutex_);
        live_walls_ = std::move(walls);
        live_cylinders_ = std::move(cylinders);
        if (hash != content_hash_) {
            changed=true;
            content_hash_ = hash;
            // 0x1805436B0-0x1805436C0 的 CSINC 惯用法：gen+1 回绕到 0 时钳成 1,
            // 所以 0 永远只表示「一次都没发布过」。
            uint64_t next = generation_.load(std::memory_order_relaxed) + 1;
            if (next <= 1) {
                next = 1;
            }
            generation_.store(next, std::memory_order_release);
        }
    }
    has_any_.store(any, std::memory_order_release);
    if (changed) physx_wake_dynamic();
}

void DynamicOccluders::Update(BaseRW* drv, bool enabled, uint64_t now_ms)
{
    dirty_.store(false,std::memory_order_release);
    if (!enabled) {
        if (has_any_.load(std::memory_order_acquire) || !registry_.empty()) {
            Clear();
        }
        return;
    }
    if (drv == nullptr) {
        return;
    }

    if (!pipelines_ready_) {
        // FINDINGS §5.3 表格：容器 / a7 / TTL / ageGate / zDown / zUp / halfWidth
        pipelines_[0] = {EDynamicOccluderClass::PhoenixWall, EDynamicOccluderClass::PhoenixBullet,
                         false, 8000, 20, 180.f, 180.f, 0.f, {}};
        pipelines_[1] = {EDynamicOccluderClass::HarborWall, EDynamicOccluderClass::HarborBullet,
                         false, 16000, 10, 180.f, 530.f, 0.f, {}};
        pipelines_[2] = {EDynamicOccluderClass::NeonWall, EDynamicOccluderClass::NeonBullet,
                         true, 3800, 0, 250.f, 250.f, 170.f, {}};
        pipelines_[3] = {EDynamicOccluderClass::ViperWall, EDynamicOccluderClass::ViperBullet,
                         true, 0, 60, 180.f, 180.f, 0.f, {}};
        pipelines_ready_ = true;
    }

    // ---- 刷新观测（对方每帧遍历 0x180ED8820 记录数组做同一件事）----
    std::vector<FObservation> by_class[static_cast<int>(EDynamicOccluderClass::GenericSmoke) + 1];
    for (auto it = registry_.begin(); it != registry_.end();) {
        FObservation ob{};
        if (ReadObservation(drv, it->first, it->second.kind, ob)) {
            it->second.miss = 0;
            by_class[static_cast<int>(it->second.kind)].push_back(ob);
            ++it;
            continue;
        }
        if (it->second.miss < 255) {
            ++it->second.miss;
        }
        if (it->second.miss >= kRegistryMaxMiss) {
            cage_spawn_ms_.erase(it->first);
            it = registry_.erase(it);
        } else {
            ++it;
        }
    }

    // ---- 四条流水线 ----
    std::vector<FWallSlab> walls;
    for (auto& pipe : pipelines_) {
        RunTrailRecorder(pipe,
                         by_class[static_cast<int>(pipe.wall_kind)],
                         by_class[static_cast<int>(pipe.bullet_kind)],
                         now_ms);
        EmitWallSlabs(pipe, walls);
    }

    // ---- 赛博笼 ----
    const auto& cages = by_class[static_cast<int>(EDynamicOccluderClass::CypherCage)];
    std::vector<FSmokeCylinder> cylinders;
    EmitCypherCages(cages, now_ms, cylinders);
    EmitGenericSmokes(
        by_class[static_cast<int>(EDynamicOccluderClass::GenericSmoke)],
        cylinders);

    // 过期回收（§4.5）：本帧没见到的 key 从生成时刻表里擦除。
    if (!cage_spawn_ms_.empty()) {
        for (auto it = cage_spawn_ms_.begin(); it != cage_spawn_ms_.end();) {
            const bool seen = std::any_of(
                cages.begin(), cages.end(),
                [&](const FObservation& c) { return c.actor == it->first; });
            it = seen ? std::next(it) : cage_spawn_ms_.erase(it);
        }
    }

    Publish(std::move(walls), std::move(cylinders));
}

void DynamicOccluders::UpdateIfDirty(BaseRW* drv, bool enabled, uint64_t now_ms)
{
    if (dirty_.exchange(false, std::memory_order_acq_rel)) {
        Update(drv, enabled, now_ms);
    }
}

// ---------------------------------------------------------------------------
// 消费端 —— fn_00180560288 的 ② ③ 两段（FINDINGS §2）
// ---------------------------------------------------------------------------
bool DynamicOccluders::BlocksSegment(const Vector3& eye, const Vector3& point) const
{
    if (!has_any_.load(std::memory_order_acquire)) {
        return false;
    }
    if (!eye.IsFinite() || !point.IsFinite()) {
        return false;
    }

    const float dx = point.x - eye.x;
    const float dy = point.y - eye.y;
    const float dz = point.z - eye.z;

    std::lock_guard<std::mutex> lock(publish_mutex_);

    // ② 圆柱层：2D 射线-圆求交
    const float len_sq = dx * dx + dy * dy;
    if (::isfinite(len_sq) && len_sq > 1.0e-6f) {
        for (const auto& cyl : live_cylinders_) {
            const float mx = eye.x - cyl.cx;
            const float my = eye.y - cyl.cy;
            const float px = point.x - cyl.cx;
            const float py = point.y - cyl.cy;
            const float radius_sq = cyl.radius * cyl.radius;
            const bool eye_inside =
                eye.z >= cyl.z_min && eye.z <= cyl.z_max &&
                mx * mx + my * my <= radius_sq;
            const bool point_inside =
                point.z >= cyl.z_min && point.z <= cyl.z_max &&
                px * px + py * py <= radius_sq;
            // A segment fully contained by one smoke has no boundary root in
            // [0,1]. Endpoint containment is therefore required in addition
            // to the quadratic crossing test.
            if (eye_inside || point_inside) {
                return true;
            }
            const float b = 2.0f * (mx * dx + my * dy);
            const float c = mx * mx + my * my - radius_sq;
            const float disc = b * b - 4.0f * len_sq * c;
            if (!::isfinite(disc) || disc < 0.0f) {
                continue;
            }
            const float s = std::sqrt(disc);
            const float inv = 1.0f / (2.0f * len_sq);
            const float roots[2] = {(-b - s) * inv, (s - b) * inv};
            for (const float root : roots) {
                if (!::isfinite(root) || !(root > 1.0e-4f) || root > 1.0f) {
                    continue;
                }
                const float z = eye.z + dz * root;
                if (z >= cyl.z_min && z <= cyl.z_max) {
                    return true;
                }
            }
        }
    }

    // ③ 墙板层：轴向 / 垂直 / Z 三次区间裁剪，交集非空即遮挡
    for (const auto& slab : live_walls_) {
        const float ax = slab.bx - slab.ax;
        const float ay = slab.by - slab.ay;
        const float len = std::sqrt(ax * ax + ay * ay);
        if (!::isfinite(len) || !(len > 0.001f)) {
            continue;
        }
        const float ux = ax / len;
        const float uy = ay / len;

        const float ox = eye.x - slab.ax;
        const float oy = eye.y - slab.ay;

        float t_min = 0.0f;
        float t_max = 1.0f;

        // clip1: 沿轴向 [0, len]
        if (!ClipInterval(ox * ux + oy * uy, dx * ux + dy * uy, 0.0f, len, t_min, t_max)) {
            continue;
        }
        // clip2: 垂直轴向 ±12（半厚硬编码）
        if (!ClipInterval(-ox * uy + oy * ux, -dx * uy + dy * ux,
                          -kSlabHalfThickness, kSlabHalfThickness, t_min, t_max)) {
            continue;
        }
        // clip3: Z 向 [zMin-1, zMax+1]
        if (!ClipInterval(eye.z, dz, slab.z_min - kSlabZPad, slab.z_max + kSlabZPad,
                          t_min, t_max)) {
            continue;
        }
        return true;
    }

    return false;
}

} // namespace codv::visibility
