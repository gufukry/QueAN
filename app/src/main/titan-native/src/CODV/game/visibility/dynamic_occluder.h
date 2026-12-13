#pragma once

// 动态技能遮挡层：技能墙/烟/赛博笼，优先于 DynamicRigid 和静态场景查询。
//
// 来源：fuzz_imgui_physx_real.elf 逆向，证据全文见
//   E:\Taitan\.tmpdiag\fuzz_physx_new_20260806\FINDINGS.md 第 2/4/5 节。
//
// 对方的掩体判定入口 fn_00180560288 是两段式：
//   ① fn_00180505e94 对三个 embree 场景做批量 LOS（Titan 已 1:1 = physx_trace_scene）
//   ② 对 ① 判「可见」的点，再过一遍**解析体**：圆柱（2D 射线-圆 + Z 区间）
//      与墙板（OBB 三次区间裁剪）。这两组体不进 BVH，是每帧从技能 actor 重建的。
// Titan 此前只有 ①。本文件补 ②。
//
// 生产链（每个 reader 拍）：
//   actor 扫描发现 → 观测记录(56B) → 四条轨迹流水线 + 赛博笼 → 墙板/圆柱 → 加锁发布
// 消费链（任意线程）：
//   SceneManager::QueryBlocked 先调 BlocksSegment，未命中才进入分层 Embree 查询。

#include "../../utils/game_math.h"
#include "../../memory/base_rw.h"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace codv::visibility {

// 类名分类器。对方在 0x1805414DC–0x180541CE8 用内联 MOVZ/MOVK 8 字节比较 +
// memchr 锚点做子串搜索；只有 ToxicScreen 是整串精确、Pro 前缀必须命中 index 0。
enum class EDynamicOccluderClass : uint8_t {
    None = 0,
    PhoenixWall,    // BP_AGT_PH_C_BlazeWall_New_C   (子串)
    PhoenixBullet,  // BP_AGT_PH_C_BulletActor_C     (子串)
    HarborWall,     // BP_AGT_HA_Q_BlazeWall_C       (子串)
    HarborBullet,   // BP_AGT_HA_Q_BulletActor_C     (子串)
    NeonWall,       // BP_AGT_NE_C_WallActor_New_C   (子串)
    NeonBullet,     // BP_AGT_NE_C_CosmeticBullet_C  (子串)
    ViperWall,      // BP_AGT_VI_E_ToxicScreen_C     (整串精确)
    ViperBullet,    // BP_AGT_VI_E_Pro…              (前缀, 必须 index 0)
    CypherCage,     // BP_AGT_CY_Q_BulletActor_C / GAA_AGT_CY_Q_BulletActor_C
    GenericSmoke,   // item_catalog classified smoke actor
};

EDynamicOccluderClass ClassifyDynamicOccluder(const std::string& name);

class DynamicOccluders {
public:
    static DynamicOccluders& Instance();

    // reader actor 扫描命中上述类名时登记。只登记地址+类别，不读内存。
    void Observe(uintptr_t actor, EDynamicOccluderClass kind);

    // 每个 reader 拍调一次：刷新观测 → 跑流水线 → 发布。
    // enabled=false 时立刻清空已发布集合（否则关开关后旧墙会一直挡）。
    void Update(BaseRW* drv, bool enabled, uint64_t now_ms);
    // Legacy compatibility only; reader now publishes once after its scan.
    void UpdateIfDirty(BaseRW* drv, bool enabled, uint64_t now_ms);

    void Clear();

    // 消费端。eye→point 线段是否被任一动态体挡住。
    bool BlocksSegment(const Vector3& eye, const Vector3& point) const;

    // 无锁快路径：没有任何动态体时消费端连锁都不用抢。
    bool HasOccluders() const { return has_any_.load(std::memory_order_acquire); }

    // 代际计数（对方 qword_180EB4DA0）。发布时对整组墙板+圆柱算 FNV-1a 内容哈希，
    // **只有哈希变了才 ++**，并且跳过 0（0 保留给「从未发布过」）。
    // 可见性缓存拿它做失效判据：烟一冒出来，所有缓存条目立刻作废。
    // 单纯用「发布次数」当代际会让缓存每帧全废，等于没有缓存。
    uint64_t Generation() const { return generation_.load(std::memory_order_acquire); }

private:
    DynamicOccluders() = default;

    // ---- 发布记录（对方 40B / 32B 布局里真正被 LOS 读到的字段）----
    struct FWallSlab {
        uintptr_t handle = 0;
        float ax = 0.f, ay = 0.f;   // +0x08 / +0x0C
        float bx = 0.f, by = 0.f;   // +0x14 / +0x18
        float z_min = 0.f;          // +0x20
        float z_max = 0.f;          // +0x24
    };
    struct FSmokeCylinder {
        uintptr_t handle = 0;
        float cx = 0.f, cy = 0.f;   // +0x08 / +0x0C
        float radius = 0.f;         // +0x14
        float z_min = 0.f;          // +0x18
        float z_max = 0.f;          // +0x1C
    };

    // ---- 观测记录（对方 56 字节 / stride 0x38，组装于 0x180541D00）----
    struct FObservation {
        uintptr_t actor = 0;        // +0x00
        uintptr_t owner = 0;        // +0x08  actor+0x140
        uintptr_t instigator = 0;   // +0x10  actor+0x180
        Vector3 pos{};              // +0x18  root+0x118
        Vector3 vel{};              // +0x24  root+0x158（仅弹体）
        bool state_ok = false;      // +0x30
    };

    // ---- 轨迹节点（对方 216 字节节点，fn_001805e9a54 / fn_001805ea5a4）----
    struct FTrailNode {
        uintptr_t wall_actor = 0;       // key
        uintptr_t bound_bullet = 0;     // +24  绑定的弹体 actor
        uintptr_t wall_owner = 0;       // +32
        uintptr_t wall_instigator = 0;  // +40
        uint64_t freeze_stamp_ms = 0;   // +56 (= 墙板生成器读的 +0x80)
        uint64_t last_seen_ms = 0;      // +64  存活刷新戳
        Vector3 wall_pos{};             // +72 / +80
        uint64_t bullet_seen_ms = 0;    // +136
        bool alive = false;             // +157
        bool matched_this_tick = false; // +158
        bool frozen = false;            // +159
        bool wall_anchored = false;     // +160 (a7)
        bool expired = false;           // +161
        bool state_ok = false;          // +162
        bool bound = false;             // +134

        // fn_001805ea5a4 的追加器状态（对方视角 N = node+24）
        bool appender_init = false;     // N+132
        bool trail_open = false;        // N+133
        Vector3 last_pos{};             // N+60..68
        uint64_t last_pos_ms = 0;       // N+96
        Vector3 motion_start{};         // node+96 / +104
        uint64_t stationary_since_ms = 0;  // N+120
        int confirm_count = 0;          // N+128
        float anchor_z = 0.f;           // +164
        std::vector<Vector3> pts;       // +168
        std::vector<uint64_t> ts;       // +192
    };

    struct FWallPipeline {
        EDynamicOccluderClass wall_kind = EDynamicOccluderClass::None;
        EDynamicOccluderClass bullet_kind = EDynamicOccluderClass::None;
        bool wall_anchored = false;   // a7
        uint64_t ttl_ms = 0;          // a8, 0 = 不过期
        uint64_t age_gate_ms = 0;
        float z_down = 0.f;
        float z_up = 0.f;
        float half_width = 0.f;
        std::unordered_map<uintptr_t, FTrailNode> nodes;
    };

    struct FRegistryEntry {
        EDynamicOccluderClass kind = EDynamicOccluderClass::None;
        uint8_t miss = 0;
    };

    bool ReadObservation(BaseRW* drv, uintptr_t actor, EDynamicOccluderClass kind,
                         FObservation& out) const;

    void RunTrailRecorder(FWallPipeline& pipe,
                          const std::vector<FObservation>& walls,
                          const std::vector<FObservation>& bullets,
                          uint64_t now_ms);
    void AppendTrailPoint(FTrailNode& node, const Vector3& pos, uint64_t now_ms,
                          float vel_x, float vel_y);
    void EmitWallSlabs(const FWallPipeline& pipe, std::vector<FWallSlab>& out) const;
    void EmitCypherCages(const std::vector<FObservation>& cages, uint64_t now_ms,
                         std::vector<FSmokeCylinder>& out);
    void EmitGenericSmokes(const std::vector<FObservation>& smokes,
                           std::vector<FSmokeCylinder>& out) const;

    static uint64_t ContentHash(const std::vector<FWallSlab>& walls,
                                const std::vector<FSmokeCylinder>& cylinders);

    void Publish(std::vector<FWallSlab>&& walls, std::vector<FSmokeCylinder>&& cylinders);

    // 生产侧（reader 线程独占，不加锁）
    std::unordered_map<uintptr_t, FRegistryEntry> registry_;
    FWallPipeline pipelines_[4];
    std::unordered_map<uintptr_t, uint64_t> cage_spawn_ms_;

    // 发布侧
    mutable std::mutex publish_mutex_;
    std::vector<FWallSlab> live_walls_;
    std::vector<FSmokeCylinder> live_cylinders_;
    std::atomic<bool> has_any_{false};
    std::atomic<bool> dirty_{false};
    std::atomic<uint64_t> generation_{0};
    uint64_t content_hash_ = 0;   // 对方 qword_180ED7168
    bool pipelines_ready_ = false;
};

} // namespace codv::visibility
