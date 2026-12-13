#include "anti_flash.h"

#include "../game/item_catalog.h"
#include "../game/ue4/UE4Offsets.h"
#include "../game/visibility/visible_scene.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <mutex>
#include <random>
#include <string>
#include <vector>

namespace titan::codv {
namespace {

// ── §2 闪光弹类名 → hero_index。与 ZEN 派发器 0x4104AA440..0x4104AA840 同表同序。
// 匹配方式 = 子串包含(ZEN 用内联 std::string::find, 非精确相等)。
struct FlashHeroEntry {
    const char* class_substr;
    int hero_index;  // 1..6
};

constexpr FlashHeroEntry kFlashHeroes[] = {
    {"BP_AGT_PH_Q_Projectile2_C",   1},  // Phoenix 不死鸟
    {"BP_AGT_BR_Q_BulletActor_C",   2},  // Breach  铁壁
    {"GAA_AGT_YO_Q_Bullet_C",       3},  // Yoru    夜露 (GAA_ 前缀, 非 BP_)
    {"BP_AGT_KA_Q_BulletActor_C",   4},  // KAY/O
    {"BP_AGT_SK_E_HawkCharacter_C", 5},  // Skye    斯凯
    {"BP_AGT_VY_E_FlowerActor_C",   6},  // Vyse    维斯
};

// ── 陀螺路径常量。全部取自 IDA 硬证 (40_gyro_path_true_algorithm.md §2)。别调参。
// 到位阈值 0.8° = 0x3F4CCCCD @0x4104B4798/0x4104B9AA0。逐轴独立判, 不是向量长度。
constexpr float kArriveThresholdDeg = 0.8f;
// 步长增益 3.0 @0x4104B9AAC(FMOV S4,#3.0) 与 0x4104B9BFC。
constexpr float kStepGain           = 3.0f;
// 每帧上限 = Speed * 3.0 @0x4104B9AB4(FMUL S4, S0, S4)。
constexpr float kSpeedCapGain       = 3.0f;
// "无进展"判定的容差 0.5° @0x4104B344C(FMOV S1,#0.5)。
constexpr float kProgressEpsDeg     = 0.5f;
constexpr float kPitchClampDeg      = 89.0f;
// Vyse 独有的有界时间窗 [T, T+500)。
constexpr uint64_t kVyseWindowMs    = 500;
// ZEN 无游戏性距离门, 只有 2.5e11 平方距离健全上限(=500000uu)。是否会致盲
// 由触发时刻的屏幕内投影与三场景 LOS 决定, 不能拿这个上限当有效范围。
constexpr float kSaneDistSqUu       = 2.5e11f;

// ── 投掷检测常量。
// ZEN 每帧读闪光弹 actor 的速度向量算 |V|, 用它区分"还在手里"和"已经扔出去"。
// 速度门判据 @0x4104AAA90 `FCMP S15, S14`(S15=|V|)。
//
// 【2026-07-31 新版 Zenith.primary.absolute.elf 逐指令复核 · S14 取值存疑】
// 该点上 S14 唯二的显式写点都是 `FMOV S14, #5.0`(@0x4104A9DE8 循环前导 /
// @0x4104ABD84 循环回边), 而 0x43960000(=300.0) 只出现在 @0x4104AC14C, 进的是
// @0x4104AC190 `FCSEL S14, S0, S1, NE` —— 那是 **Breach 的 timing 默认值 300 毫秒**,
// 与 800/1400/700/100/200/500 同属一条 timing FCSEL 链, 随后在 @0x4104AC3F4
// 与"距起飞毫秒数"S8 比较。因触发块在同一次迭代里位于速度门之后, 上一颗 actor
// 走过触发块会把 S14 留成 timing 值 —— 即 ZEN 自身此处就是顺序相关的。
// 结论: 300.0 无法证实, 但也无法证伪, 故**保留 300.0 不动**(arming 显然是work的,
// 用户报的是"触发不了"而非"不 arming")。真凶在下面的拆除路径, 不在这个阈值。
constexpr float kThrowSpeedUu       = 300.0f;
// 事件参与 re-arm 门的真实窗口 @0x4104AB85C..0x4104AB8B0。
constexpr uint64_t kBreachEventKeepMs = 500;
constexpr uint64_t kKayoEventKeepMs   = 600;
// 位置差分的有效 dt 窗口。太短噪声大, 太长说明中间丢过帧。
constexpr uint64_t kVelSampleMinMs  = 8;
constexpr uint64_t kVelSampleMaxMs  = 250;
// 跟踪表容量上限, 防长时间对局堆积。
constexpr size_t kMaxTrackedItems   = 96;

// 超时预算 @0x4104B3130-0x4104B3184。注意这是**正常流程**的一部分:
// 转不到点就到时进下一状态, 而不是"异常放弃"。
uint64_t TurnTimeoutMs(float return_delay_ms) {   // clamp(RD+300, 200, 1500)
    const float rd = std::max(0.f, return_delay_ms);
    return std::clamp<uint64_t>(static_cast<uint64_t>(rd) + 300, 200, 1500);
}
uint64_t ReturnTimeoutMs(float return_delay_ms) { // clamp(RD+250, 250, 1000)
    const float rd = std::max(0.f, return_delay_ms);
    return std::clamp<uint64_t>(static_cast<uint64_t>(rd) + 250, 250, 1000);
}

// FOV 分档系数。与自瞄 GyroFovDivisor() 逐档相同 —— ZEN 背闪陀螺路径复用同一张表
// (梯子散落在 0x4104B4798 / 0x4104B905C / 0x4104B94C0 / 0x4104B9A08..0x4104B9A7C)。
// 这里必须内联而不是调用自瞄那个: 它参与**步长公式本身**, 不只是末端缩放。
float AntiFlashFovCoeff(float fov_deg) {
    if (!std::isfinite(fov_deg) || fov_deg <= 5.0f || fov_deg >= 180.0f) return 0.0f;
    if (fov_deg >  80.0f && fov_deg <= 160.0f) return 2.5f;
    if (fov_deg >  70.0f && fov_deg <=  80.0f) return 2.0f;
    if (fov_deg >  55.0f && fov_deg <=  70.0f) return 1.6f;
    if (fov_deg >  44.0f && fov_deg <=  55.0f) return 1.3f;
    if (fov_deg >  26.0f && fov_deg <=  44.0f) return 0.7f;
    if (fov_deg >  20.0f && fov_deg <=  26.0f) return 0.5f;
    return 0.27f;
}

struct AntiFlashRuntime {
    EAntiFlashState state = EAntiFlashState::Idle;
    int      hero_index = 0;
    uintptr_t actor = 0;         // 正在处理的闪光弹, 防同一颗重复触发
    uint64_t state_since_ms = 0;
    uint64_t trigger_at_ms = 0;  // Pending → Turning 的时刻
    float    target_yaw = 0.f;
    float    target_pitch = 0.f;
    float    origin_yaw = 0.f;
    float    origin_pitch = 0.f;
    bool     engaged_prev = false;  // 上一帧是否接管, 用于产生 just_engaged/released
    // 卡死检测 (dword_410DA3838 + xmmword_410DC2E40+8 @0x4104B3448)。
    // 只要 max(|dYaw|,|dPitch|) 在 0.5° 容差内没变小, 就认为推不动了。
    float    best_residual_deg = std::numeric_limits<float>::max();
    uint64_t last_progress_ms = 0;
};

// 每颗闪光弹 actor 的飞行跟踪。对应 ZEN 的四张 map:
//   xmmword_410DC3740 = <actor, 峰值速度>
//   xmmword_410DC3718 = <actor, 起飞时刻>
//   xmmword_410DC36F0 = <actor, 已进入飞行跟踪>
//   xmmword_410DC3920 = <actor, 已触发过背闪>
// 合并成一条记录。普通投掷物在离开 ZEN 的当前 36F0 集合后由帧末清理，
// Vyse 则在每个新的 Activated.Start 事件上主动从 3920 擦除；两者都不是永久黑名单。
// Titan 旧版用 std::vector<uintptr_t> g_handled 只进不出 → UE4 actor 地址池化复用,
// 第二颗闪光弹拿到第一颗的地址就被永久拉黑 = 用户报的"只有第一次有效果"。
struct FlashTrack {
    uintptr_t root_component = 0;
    Vector3  last_pos{};
    uint64_t last_pos_ms = 0;
    float    peak_speed = 0.f;
    // KAY/O 分档用的**世界 Z 高度**(20_SPEC §3 + 50_ §1.2 双证:450/850 是高度阈值,
    // 不是速度)。用 peak_speed 时刻的 Z 近似"投出位置的高度" —— 抛物线飞行 peak
    // 速度出现在起飞瞬间, 那时的 Z 就是玩家投出时的高度。触发时刻的 Z 已经是落
    // 点/爆点 Z, 反映不了"从多高投出"这个意图。
    float    peak_z_height = 0.f;
    uint64_t launch_ms = 0;    // 本次投掷/事件跟踪时基;普通投掷物为首次 speed>=300
    uint64_t breach_landed_ms = 0;
    uint64_t kayo_collision_ms = 0;
    uint64_t skye_activation_ms = 0;
    uint64_t vyse_activation_ms = 0;
    uint32_t vyse_event_sequence = 0;
    bool     airborne = false; // 本次英雄相关跟踪周期仍在进行
    bool     decel_grace_used = false;
    bool     skye_launched = false;
    bool     skye_seen_inactive = false;
    bool     handled = false;  // 本次飞行已触发过背闪
};

std::mutex g_mtx;
AntiFlashRuntime g_rt;
std::unordered_map<uintptr_t, FlashTrack> g_tracks;

// ZEN 用 MT19937 + uniform_int_distribution(-n, +n) 做 pitch 随机(§4.3)。
std::mt19937& Rng() {
    static std::mt19937 rng{std::random_device{}()};
    return rng;
}

int MatchFlashHero(const std::string& class_name) {
    for (const auto& e : kFlashHeroes) {
        if (class_name.find(e.class_substr) != std::string::npos) {
            return e.hero_index;
        }
    }
    return 0;
}

bool PickLosOrigin(const FSelfData& self, Vector3& origin) {
    if (self.ViewOrigin.IsFinite() && !self.ViewOrigin.IsZero()) {
        origin = self.ViewOrigin;
        return true;
    }
    if (self.CameraLocation.IsFinite() && !self.CameraLocation.IsZero()) {
        origin = self.CameraLocation;
        return true;
    }
    return false;
}

// ZEN 触发端先走当帧屏幕边界门，再把闪光弹位置交给 sub_4104B1AAC：
// SceneRange / HeightField / DynamicRigid 三个场景都未命中才允许背闪。
// 这两个门必须在 timing 到点时检查，而不是起飞时锁定；否则玩家已经转身、
// 闪光已经飞出屏幕或进入墙后，旧 Pending 仍会无条件接管视角。
bool FlashCanAffectViewNow(const FItemData& item,
                           const FSelfData& self,
                           const FCameraProjection& camera,
                           float screen_w,
                           float screen_h,
                           FWorldToScreenExResult* projected) {
    const FWorldToScreenExResult proj =
        WorldToScreenCameraEx(item.Position, camera, screen_w, screen_h);
    if (!proj.bFinite || proj.bBehind || !proj.bOnScreen) {
        return false;
    }

    auto& visibility = ::codv::visibility::SceneManager::Instance();
    if (!visibility.IsReady()) {
        return false;
    }

    Vector3 origin{};
    if (!PickLosOrigin(self, origin)) {
        return false;
    }

    bool blocked = false;
    Vector3 los_target = item.Position;
    los_target.z += 10.f;  // ZEN 0x4104AC3C0..0x4104AC3D4
    if (!visibility.QueryBlocked(origin, los_target, &blocked) || blocked) {
        return false;
    }
    if (projected != nullptr) {
        *projected = proj;
    }
    return true;
}

// ZEN §1/§3: 每英雄延迟。CustomTiming 关 → 用内置常量表(实际出厂生效的那条);
// 开 → 用配置里的 8 条滑条值。
// 返回 <0 表示该英雄关闭(ZEN 语义: timing==0 即 OFF, 滑条显示 "OFF")。
struct HeroTimings {
    float phoenix = 0.f;
    float breach = 0.f;
    float yoru = 0.f;
    float kayo_low = 0.f;
    float kayo_high = 0.f;
    float kayo_collision = 0.f;
    float skye = 0.f;
    float vyse = 0.f;
};

HeroTimings ResolveHeroTimings(const AntiFlashCheats& cfg) {
    // 内置常量表 = ZEN 运行时默认(§1 默认值双证)。
    constexpr HeroTimings kBuiltin{
        500.f, 300.f, 500.f, 800.f, 1400.f, 700.f, 100.f, 200.f};
    if (!cfg.custom_timing) return kBuiltin;
    return HeroTimings{
        cfg.phoenix_timing,
        cfg.breach_timing,
        cfg.yoru_timing,
        cfg.kayo_low_timing,
        cfg.kayo_high_timing,
        cfg.kayo_collision_timing,
        cfg.skye_timing,
        cfg.vyse_timing,
    };
}

void MarkHandled(uintptr_t actor) {
    if (actor == 0) return;
    auto it = g_tracks.find(actor);
    if (it != g_tracks.end()) it->second.handled = true;
}

// 更新一颗闪光弹的飞行状态, 返回"本帧是否是可触发的飞行中闪光弹"。
//
// ZEN @0x4104AA918-0x4104AAB68 的等价实现:
//   speed = |velocity|
//   speed >= 300 的第一帧建立投掷时基
//   speed < 300 时清除普通飞行表；AAA98/AAAC4 对高速投掷提供一次减速延续
//
bool UpdateFlightState(
    const FItemData& item,
    int hero_index,
    uint64_t now_ms,
    FlashTrack& tk) {
    if (!item.bFlashMotionValid || item.FlashRootComponent == 0 ||
        !item.Position.IsFinite() || item.Position.IsZero()) {
        return false;
    }

    // RootComponent changes are a reliable identity edge when UE reuses the
    // same actor address before Titan's batched actor scan has evicted it.
    if (tk.root_component != 0 &&
        tk.root_component != item.FlashRootComponent) {
        tk = FlashTrack{};
    }
    tk.root_component = item.FlashRootComponent;

    float speed = 0.f;
    bool speed_valid = false;

    if (item.bVelocityValid && item.Velocity.IsFinite()) {
        speed = std::sqrt(item.Velocity.x * item.Velocity.x +
                          item.Velocity.y * item.Velocity.y +
                          item.Velocity.z * item.Velocity.z);
        speed_valid = std::isfinite(speed);
    }

    // Keep a position sample for stale pruning and as a fallback when the direct
    // ComponentVelocity read fails on a transient frame.
    // 首次见到: 只播种采样点, 本帧无法算速度。
    if (tk.last_pos_ms == 0) {
        tk.last_pos = item.Position;
        tk.last_pos_ms = now_ms;
        if (!speed_valid) return false;
    }

    if (!speed_valid) {
        const uint64_t dt = (now_ms > tk.last_pos_ms) ? (now_ms - tk.last_pos_ms) : 0;
        if (dt < kVelSampleMinMs) {
            return tk.airborne && !tk.handled;
        }
        const Vector3 d = item.Position - tk.last_pos;
        tk.last_pos = item.Position;
        tk.last_pos_ms = now_ms;
        if (dt > kVelSampleMaxMs) {
            return tk.airborne && !tk.handled;
        }
        const float dist = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        if (!std::isfinite(dist)) return false;
        speed = dist * 1000.0f / static_cast<float>(dt);
    } else {
        tk.last_pos = item.Position;
        tk.last_pos_ms = now_ms;
    }

    // Skye @0x4104AACC8..0x4104AB250: hawk reaches 500, observe a clear
    // actor+0x61 bit 0, then record the next rising edge as detonation.
    if (hero_index == 5) {
        if (tk.launch_ms == 0) {
            tk.launch_ms = now_ms;
            tk.airborne = true;
            tk.handled = false;
        }
        if (speed >= UE4::Offsets::AntiFlashActor::SkyeLaunchSpeed) {
            tk.skye_launched = true;
        }
        if (tk.skye_launched && item.bSkyeSignalValid) {
            if (!item.bSkyeSignalActive) {
                tk.skye_seen_inactive = true;
            } else if (tk.skye_seen_inactive && tk.skye_activation_ms == 0) {
                tk.skye_activation_ms = now_ms;
            }
        }
        return !tk.handled;
    }

    // Vyse 的原版跟踪门由英雄事件分支常驻打开，实际触发仍严格依赖
    // Activated.Start。它不能被普通投掷物的 300/2000 速度链挡住。
    if (hero_index == 6) {
        // ZEN 0x4104AB40C..0x4104AB450 records each newly appended
        // Activated.Start and immediately erases this actor from 3920. A
        // FlowerActor can therefore activate more than once without being
        // destroyed or changing address.
        if (item.VyseActivationMs != 0 &&
            (item.VyseActivationMs != tk.vyse_activation_ms ||
             item.FlashEventSequence != tk.vyse_event_sequence)) {
            tk.vyse_activation_ms = item.VyseActivationMs;
            tk.vyse_event_sequence = item.FlashEventSequence;
            tk.launch_ms = item.VyseActivationMs;
            tk.handled = false;
        }
        tk.airborne = tk.vyse_activation_ms != 0;
        return tk.airborne && !tk.handled;
    }

    if (speed >= kThrowSpeedUu) {
        // 原版 xmmword_410DC3718/36F0 在首次越过 300 时建立时基。
        // 新一次飞行必须先清上次的峰值和事件，避免 actor 地址复用串状态。
        if (!tk.airborne) {
            tk.peak_speed = speed;
            tk.peak_z_height = item.Position.z;  // 起飞瞬间的 Z, 作为 KO 分档默认值
            tk.breach_landed_ms = 0;
            tk.kayo_collision_ms = 0;
            tk.decel_grace_used = false;
            tk.launch_ms = now_ms;
            tk.handled = false;
        } else if (speed > tk.peak_speed) {
            tk.peak_speed = speed;
            // 同步 KO 分档用的高度: 抛物线的 peak_speed 出现在起飞瞬间, 之后单调
            // 递减(空气阻力+重力), 所以 peak_speed 时刻的 Z 稳定近似"投出高度"。
            tk.peak_z_height = item.Position.z;
        }
        tk.airborne = true;

        // KAY/O collision event @0x4104AAB6C..0x4104AAC88: after a peak of
        // at least 1200, the first drop below 800 records the collision time.
        if (hero_index == 4 && tk.peak_speed >= 1200.f &&
            speed < 800.f && tk.kayo_collision_ms == 0) {
            tk.kayo_collision_ms = now_ms;
        }
        return !tk.handled;
    }

    // 还在手里 / 已经落定。记录事件后按原版的短窗口保留；否则清掉整次飞行，
    // 让相同 actor 地址下一次越过 300 时重新 arm。
    if (hero_index == 4 && tk.airborne && tk.peak_speed >= 1200.f &&
        tk.kayo_collision_ms == 0) {
        tk.kayo_collision_ms = now_ms;
    }
    if (hero_index == 2 && tk.airborne && tk.breach_landed_ms == 0) {
        tk.breach_landed_ms = now_ms;
    }

    const uint64_t event_ms = hero_index == 2
        ? tk.breach_landed_ms
        : (hero_index == 4 ? tk.kayo_collision_ms : 0);
    const uint64_t keep_ms = hero_index == 2
        ? kBreachEventKeepMs
        : (hero_index == 4 ? kKayoEventKeepMs : 0);
    const bool preserve_event =
        tk.launch_ms != 0 && event_ms >= tk.launch_ms && event_ms != 0 &&
        now_ms >= event_ms && now_ms - event_ms < keep_ms;
    if (preserve_event) {
        tk.airborne = false;
        return !tk.handled;
    }

    // ZEN AAA98 first erases the peak entry, then AAAC4 uses the old peak
    // register for one frame. This is exactly one grace frame, not a persistent
    // airborne latch.
    if (tk.airborne && !tk.decel_grace_used && speed <= 900.0f &&
        tk.peak_speed >= 2000.0f) {
        tk.decel_grace_used = true;
        return !tk.handled;
    }

    const uintptr_t root_component = tk.root_component;
    const Vector3 last_pos = tk.last_pos;
    const uint64_t last_pos_ms = tk.last_pos_ms;
    tk = FlashTrack{};
    tk.root_component = root_component;
    tk.last_pos = last_pos;
    tk.last_pos_ms = last_pos_ms;
    return false;
}

// 清掉本帧世界里已经不存在的 actor, 防跟踪表无限增长。
void PruneTracks(const std::unordered_map<uintptr_t, FItemData>& items, uint64_t now_ms) {
    for (auto it = g_tracks.begin(); it != g_tracks.end();) {
        const bool stale = (now_ms > it->second.last_pos_ms) &&
                           (now_ms - it->second.last_pos_ms > 5000);
        if (stale || items.find(it->first) == items.end()) {
            it = g_tracks.erase(it);
        } else {
            ++it;
        }
    }
    if (g_tracks.size() > kMaxTrackedItems) g_tracks.clear();
}

void EnterState(EAntiFlashState s, uint64_t now_ms) {
    g_rt.state = s;
    g_rt.state_since_ms = now_ms;
}

void ResetLocked() {
    g_rt = AntiFlashRuntime{};
    decltype(g_tracks){}.swap(g_tracks);
}

// 朝 (target_yaw, target_pitch) 走一步, 把注入量写进 steer。两轴都到位返回 true。
//
// ZEN 陀螺路径 @0x4104B9AA8 (逐指令见 40_ §2.2):
//   thr = 0.8;  cap = Speed * 3.0
//   if (|dYaw|   >= thr) outYaw   = sign(dYaw)   * min(cap, |dYaw|   / fovCoeff * 3.0)
//   if (|dPitch| >= thr) outPitch = sign(dPitch) * min(cap, |dPitch| / fovCoeff * 3.0)
//
// 三处与触摸路径的本质差异, 别再抄错:
//  1. **逐轴独立**判阈值与夹紧, 不是向量长度 —— 两轴各走各的。
//  2. Speed 是**上限倍率, 越大越快**(cap=Speed*3), 不是除数。
//  3. 没有 fps 项, 没有 dist*0.02 的 ease-out, 没有亚像素累加器。
//     ease-out 来自 |d|/fovCoeff*3 本身随剩余角变小而变小。
bool StepToward(float target_yaw, float target_pitch,
                const FSelfData& self, const AntiFlashCheats& cfg,
                AntiFlashSteer& steer, float& residual_out) {
    const float dyaw   = DeltaAngleDeg(target_yaw, self.CameraYaw);
    const float dpitch = DeltaAngleDeg(target_pitch, self.CameraPitch);
    const float ayaw   = std::fabs(dyaw);
    const float apitch = std::fabs(dpitch);
    residual_out = std::max(ayaw, apitch);   // 0x4104B3448 FMAXNM

    const bool yaw_done   = ayaw   < kArriveThresholdDeg;
    const bool pitch_done = apitch < kArriveThresholdDeg;
    if (yaw_done && pitch_done) {
        return true;   // 调用方在此写 (0,0) —— ZEN 0x4104B8228 也是显式归零
    }

    // fovCoeff==0 表示 FOV 不可信。此时按 1.0 走, 至少还有 cap 兜底,
    // 总比整帧不动强(ZEN 的梯子对非法 FOV 落到 0.27 那一档, 同样不会为 0)。
    float coeff = AntiFlashFovCoeff(self.Fov);
    if (!(coeff > 0.001f)) coeff = 1.0f;

    const float cap = std::max(cfg.speed, 0.f) * kSpeedCapGain;

    if (!yaw_done) {
        const float mag = std::min(cap, ayaw / coeff * kStepGain);
        steer.yaw_step_deg = (dyaw >= 0.f) ? mag : -mag;
    }
    if (!pitch_done) {
        const float mag = std::min(cap, apitch / coeff * kStepGain);
        steer.pitch_step_deg = (dpitch >= 0.f) ? mag : -mag;
    }
    return false;
}

} // namespace

AntiFlashSteer AntiFlashTick(const AntiFlashCheats& cfg,
                             const std::unordered_map<uintptr_t, FItemData>& items,
                             const FSelfData& self,
                             const FCameraProjection& camera,
                             float screen_w,
                             float screen_h,
                             uint64_t now_ms) {
    std::lock_guard<std::mutex> lock(g_mtx);
    AntiFlashSteer steer{};

    // 统一出口:维护 engaged_prev, 生成 just_engaged / released 边沿。
    auto finish = [&](bool engaged) -> AntiFlashSteer {
        steer.engaged = engaged;
        steer.just_engaged = engaged && !g_rt.engaged_prev;
        steer.released = !engaged && g_rt.engaged_prev;
        g_rt.engaged_prev = engaged;
        if (!engaged) {
            steer.yaw_step_deg = 0.f;
            steer.pitch_step_deg = 0.f;
        }
        return steer;
    };

    if (!cfg.enabled || !self.bValid || !self.bCameraValid) {
        const bool was = g_rt.engaged_prev;
        if (g_rt.state != EAntiFlashState::Idle || was) {
            ResetLocked();
            g_rt.engaged_prev = was;  // 让 finish 能产生 released 边沿
        }
        return finish(false);
    }
    // ── 飞行跟踪:每帧都跑, 与状态机无关 ────────────────────────────
    // 必须在状态机之前、且不受 Turning/Holding 影响 —— 转身过程中如果停更采样,
    // 下一颗闪光弹的第一次差分就会跨越整个转身时长而失真。
    // 同时这里也是"手持 vs 已投掷"的唯一判据来源。
    PruneTracks(items, now_ms);
    // 本帧仍可触发的飞行中或事件后闪光弹。
    // 顺手把 hero 一起带下去: 下面 Idle 挑选时原来会对同一个 ClassName 再跑一遍
    // MatchFlashHero(对 kFlashHeroes 逐条 string::find 的线性扫描), 结果必然和
    // 这里一模一样。存下来即可, 省掉整整一轮子串扫描。
    // 容器本身改成复用: 本函数全程持 g_mtx 且不递归, 静态局部是安全的,
    // 稳态下不再每帧向堆申请一次。
    struct ThrowableFlash {
        uintptr_t addr;
        int hero;
    };
    static std::vector<ThrowableFlash> throwable;
    throwable.clear();
    for (const auto& kv : items) {
        const FItemData& it = kv.second;
        if (it.Address == 0) continue;
        if (static_cast<ESkillItemKind>(it.SkillKind) != ESkillItemKind::Flash) continue;
        const int hero = MatchFlashHero(it.ClassName);
        if (hero == 0) continue;
        FlashTrack& tk = g_tracks[it.Address];
        if (UpdateFlightState(it, hero, now_ms, tk)) {
            throwable.push_back(ThrowableFlash{it.Address, hero});
        }
    }

    // 完成一次背闪(到位/超时/卡死), 只清执行状态。3920 在触发当帧插入；
    // 若 Vyse 在执行期间又出现 Activated.Start，不能在这里把它重新覆盖为 handled。
    auto conclude = [&]() -> AntiFlashSteer {
        const bool was = g_rt.engaged_prev;
        g_rt = AntiFlashRuntime{};
        g_rt.engaged_prev = was;
        return finish(false);
    };

    // 卡死检测 @0x4104B3448: 残差在 0.5° 容差内没变小 → 记为"无进展";
    // 无进展持续超过 turnTimeout 就整体放弃。只在 Turning/Returning 生效。
    auto note_progress = [&](float residual, uint64_t budget_ms) -> bool {
        if (residual + kProgressEpsDeg < g_rt.best_residual_deg) {
            g_rt.best_residual_deg = residual;
            g_rt.last_progress_ms = now_ms;
            return true;
        }
        return g_rt.last_progress_ms == 0 ||
               (now_ms - g_rt.last_progress_ms) <= budget_ms;
    };

    // ── 状态机推进 ────────────────────────────────────────────────
    switch (g_rt.state) {
        case EAntiFlashState::Pending:
            // 新实现不再预先锁定 Pending：参考实现只在 timing 已到且当帧可见时
            // 激活。兼容热更新前遗留状态，退回 Idle 后按当帧数据重新挑选。
            g_rt = AntiFlashRuntime{};
            break;

        case EAntiFlashState::Turning: {
            const uint64_t budget = TurnTimeoutMs(cfg.return_delay);
            float residual = 0.f;
            const bool arrived =
                StepToward(g_rt.target_yaw, g_rt.target_pitch, self, cfg, steer, residual);
            // 超时是正常流程:转不到点就进保持, 不是放弃 (@0x4104B3994 B.LS)。
            const bool timed_out = (now_ms - g_rt.state_since_ms) > budget;
            if (arrived || timed_out) {
                steer.yaw_step_deg = 0.f;
                steer.pitch_step_deg = 0.f;
                EnterState(EAntiFlashState::Holding, now_ms);
                return finish(true);
            }
            if (!note_progress(residual, budget)) {
                return conclude();  // 推不动 → 整体放弃 (@0x4104B3B58)
            }
            return finish(true);
        }

        case EAntiFlashState::Holding: {
            const uint64_t hold_ms = static_cast<uint64_t>(std::max(0.f, cfg.return_delay));
            if (now_ms - g_rt.state_since_ms >= hold_ms) {
                EnterState(EAntiFlashState::Returning, now_ms);
                g_rt.best_residual_deg = std::numeric_limits<float>::max();
                g_rt.last_progress_ms = now_ms;
            }
            // 保持期注入 (0,0) 但仍接管:陀螺是持续量, 不写零会一直转
            // (ZEN @0x4104B8228 同样显式写零)。同时压住自瞄别把视角拽回去。
            return finish(true);
        }

        case EAntiFlashState::Returning: {
            const uint64_t budget = ReturnTimeoutMs(cfg.return_delay);
            float residual = 0.f;
            const bool arrived =
                StepToward(g_rt.origin_yaw, g_rt.origin_pitch, self, cfg, steer, residual);
            if (arrived || (now_ms - g_rt.state_since_ms) > budget) {
                return conclude();
            }
            if (!note_progress(residual, budget)) {
                return conclude();
            }
            return finish(true);
        }

        case EAntiFlashState::Idle:
        default:
            break;
    }

    // ── Idle: 在"已投掷且未处理"的闪光弹里挑一颗 ────────────────────
    // 注意候选来自上面的 throwable —— 手里没扔的不在其中(这是 ZEN 的语义)。
    // 同一帧多颗时按起飞时刻最早(同刻则 actor 地址小)挑选, 保证结果可复现。
    const FItemData* pick = nullptr;
    const FlashTrack* pick_track = nullptr;
    int pick_hero = 0;
    uint64_t pick_trigger_at_ms = 0;
    FWorldToScreenExResult pick_projection{};
    const HeroTimings timings = ResolveHeroTimings(cfg);
    for (const ThrowableFlash& cand : throwable) {
        auto item_it = items.find(cand.addr);
        if (item_it == items.end()) continue;
        const FItemData& item = item_it->second;
        auto tk_it = g_tracks.find(cand.addr);   // 上面刚建过, 用 find 避免误插入
        if (tk_it == g_tracks.end()) continue;
        const FlashTrack& tk = tk_it->second;

        // hero 在上面那轮已经算过且非 0, 这里直接用。
        const int hero = cand.hero;

        // §1 "不背队友": TeamSide 0=同队。unknown(-1) 按 ZEN 一样照躲。
        if (cfg.skip_team && item.TeamSide == 0) continue;

        // §2 健全距离上限(非游戏性距离门)。
        const Vector3 d = item.Position - self.CameraLocation;
        const float dist_sq = d.x * d.x + d.y * d.y + d.z * d.z;
        if (!std::isfinite(dist_sq) || dist_sq > kSaneDistSqUu) continue;

        uint64_t trigger_at_ms = 0;
        uint64_t window_end_ms = std::numeric_limits<uint64_t>::max();
        switch (hero) {
            case 1:
                if (!(timings.phoenix > 0.f)) continue;
                trigger_at_ms = tk.launch_ms + static_cast<uint64_t>(timings.phoenix);
                break;
            case 2:
                if (!(timings.breach > 0.f) || tk.breach_landed_ms < tk.launch_ms) continue;
                trigger_at_ms = tk.breach_landed_ms + static_cast<uint64_t>(timings.breach);
                break;
            case 3:
                if (!(timings.yoru > 0.f)) continue;
                trigger_at_ms = tk.launch_ms + static_cast<uint64_t>(timings.yoru);
                break;
            case 4: {
                // 【2026-08-23 修复】原来用 peak_speed 判 450..850 low band, 但
                // 20_SPEC §3 + 50_ §1.2 双证 450/850 是 **世界 Z 高度阈值**, 不是
                // 速度。50_ §1.2 里明确列 `0x43E10000|450.0|KO 高度 band 下界` +
                // `0x44548000|850.0|KO 高度 band 上界`, 并注明"S10 确实是世界 Z
                // 高度"。
                //
                // 用 peak_speed 判等于把中速投抛(peak 常在 450-850)全部错判为 Low,
                // 用 800ms 而不是 1400ms → 高抛闪光提前 600ms 转身, 用户体感"时机
                // 太早, 还没炸就转过去了"。改用 UpdateFlightState 里在 peak_speed
                // 时刻记录的 peak_z_height(近似"投出高度"), 与 spec 对齐。
                //
                // 老 anti_flash.cpp 原注释"xmmword_410DC3768 从 S15 更新"可能是逐
                // 指令追踪误判(同一段代码里 S15 复用作为多种量的寄存器), 以 spec
                // 双证的高度语义为准。
                const bool low_band =
                    tk.peak_z_height >= 450.f && tk.peak_z_height <= 850.f;
                const float base_timing = low_band ? timings.kayo_low : timings.kayo_high;
                if (!(base_timing > 0.f)) continue;
                trigger_at_ms = tk.launch_ms + static_cast<uint64_t>(base_timing);
                if (!low_band && timings.kayo_collision > 0.f &&
                    tk.kayo_collision_ms >= tk.launch_ms) {
                    trigger_at_ms = std::min(
                        trigger_at_ms,
                        tk.kayo_collision_ms +
                            static_cast<uint64_t>(timings.kayo_collision));
                }
                break;
            }
            case 5:
                if (!(timings.skye > 0.f) ||
                    tk.skye_activation_ms < tk.launch_ms) continue;
                trigger_at_ms = tk.skye_activation_ms +
                    static_cast<uint64_t>(timings.skye);
                break;
            case 6:
                if (!(timings.vyse > 0.f) ||
                    item.VyseActivationMs < tk.launch_ms) continue;
                trigger_at_ms = item.VyseActivationMs +
                    static_cast<uint64_t>(timings.vyse);
                window_end_ms = trigger_at_ms + kVyseWindowMs;
                break;
            default:
                continue;
        }

        // 原版在 timing 到点的当帧才进入下面的屏幕/LOS 触发门，不会先锁 Pending。
        if (now_ms < trigger_at_ms || now_ms >= window_end_ms) continue;

        // 【2026-07-31 逐指令核对: 消费时刻必须在 LOS/SkipTeam 之前】
        // ZEN @0x4104AC3F4 `FCMP S0,S8` / `B.HI` = elapsed >= timing 才继续,
        // 随后 @0x4104AC408 `ADRL X0,xmmword_410DC3920 ; BL sub_4104C09E8` 就把这颗
        // actor 插进"已处理"集, **再**才是 @0x4104AC41C `TBZ W25,#0`(LOS) 与
        // @0x4104AC420 的 SkipTeam。也就是说原版在 timing 到点那一帧无条件消费,
        // 挡住了就永远作废, 不会留着以后重试。
        //
        // Titan 原来把 MarkHandled 放在屏幕/LOS 门之后 -> 被墙挡住的那颗永远留在候选里。
        // 而下面的挑选规则是"launch_ms 最早者胜", 于是几秒后这颗陈旧闪光弹一旦重新
        // 进入视野, 就会抢在真正要闪你的新弹前面占住状态机(Turning/Holding/Returning
        // 期间不接受新目标) -> 新弹被整段吞掉。这正是"该转的时候不转"的一条真实成因。
        tk_it->second.handled = true;

        FWorldToScreenExResult projection{};
        if (!FlashCanAffectViewNow(item, self, camera, screen_w, screen_h, &projection)) {
            continue;
        }

        if (pick == nullptr || tk.launch_ms < pick_track->launch_ms ||
            (tk.launch_ms == pick_track->launch_ms && cand.addr < pick->Address)) {
            pick = &item;
            pick_track = &tk;
            pick_hero = hero;
            pick_trigger_at_ms = trigger_at_ms;
            pick_projection = projection;
        }
    }

    if (pick == nullptr) {
        return finish(false);
    }

    const FItemData& item = *pick;

    // §4.1 方向: 闪光弹在屏幕右半 → 往左转, 反之往右。
    //   ZEN 硬钉 1386.0f (2772x1240 的中心 X)。这里必须用 screen_w*0.5f,
    //   否则换分辨率就错 —— Titan 相对 ZEN 的必要偏离(§6)。
    //   候选已经通过当帧屏幕门，不再允许对背后点做镜像投影兜底。
    const float sign =
        (pick_projection.ScreenX >= screen_w * 0.5f) ? -1.0f : 1.0f;

    // §4.1 固定转身角, 不是算闪光弹方位角: targetYaw = sign*Angle + currentYaw
    g_rt.actor = item.Address;
    g_rt.hero_index = pick_hero;
    g_rt.origin_yaw = self.CameraYaw;
    g_rt.origin_pitch = self.CameraPitch;
    g_rt.target_yaw = NormalizeAngleDeg(sign * cfg.angle + self.CameraYaw);

    // §4.3 PitchRandom: float 截断为整数半径 → uniform_int(-n,+n) → 加 pitch, 钳 ±89。
    float pitch = self.CameraPitch;
    const int radius = static_cast<int>(cfg.pitch_random);  // FCVTZS 截断
    if (radius > 0) {
        std::uniform_int_distribution<int> dist(-radius, radius);
        pitch += static_cast<float>(dist(Rng()));
    }
    g_rt.target_pitch = std::clamp(pitch, -kPitchClampDeg, kPitchClampDeg);

    // 上面的候选门已经确认 timing 到点且此刻仍在屏幕内、无遮挡，直接转身。
    // FirstSeenMs 可能早在道具还拿在手里时就开始，不能作为任何英雄的时基。
    g_rt.trigger_at_ms = pick_trigger_at_ms;
    // 上面的候选循环已经在 timing 到点当帧就按 ZEN @0x4104AC408 的次序消费过了,
    // 这里再调一次只是幂等收尾(挑中的这颗必然已是 handled)。
    MarkHandled(item.Address);
    EnterState(EAntiFlashState::Turning, now_ms);
    g_rt.best_residual_deg = std::numeric_limits<float>::max();
    g_rt.last_progress_ms = now_ms;
    float residual = 0.f;
    StepToward(g_rt.target_yaw, g_rt.target_pitch, self, cfg, steer, residual);
    g_rt.best_residual_deg = residual;
    return finish(true);
}

void ResetAntiFlash() {
    std::lock_guard<std::mutex> lock(g_mtx);
    ResetLocked();
}

AntiFlashStatus GetAntiFlashStatus() {
    std::lock_guard<std::mutex> lock(g_mtx);
    AntiFlashStatus s{};
    s.state = g_rt.state;
    s.hero_index = g_rt.hero_index;
    s.target_yaw = g_rt.target_yaw;
    s.target_pitch = g_rt.target_pitch;
    s.origin_yaw = g_rt.origin_yaw;
    s.origin_pitch = g_rt.origin_pitch;
    s.state_since_ms = g_rt.state_since_ms;
    s.active = (g_rt.state == EAntiFlashState::Turning ||
                g_rt.state == EAntiFlashState::Holding ||
                g_rt.state == EAntiFlashState::Returning);
    return s;
}

bool AntiFlashActive() {
    std::lock_guard<std::mutex> lock(g_mtx);
    return g_rt.state == EAntiFlashState::Turning ||
           g_rt.state == EAntiFlashState::Holding ||
           g_rt.state == EAntiFlashState::Returning;
}

} // namespace titan::codv
