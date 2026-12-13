#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

// sub_4104B43C0 读取 AimPos:0头、1颈、2胸、3最近、4强制头。
enum class EAimBone : int {
    Head = 0,
    Neck = 1,
    Chest = 2,
    Nearest = 3,
    ForceHead = 4,
};

// Persisted aim bits retain head/neck/chest at 0/1/2. The remaining bits
// cover raw FBonePositions slots 2..14; trigger masks keep their own layout.
inline constexpr int kAimPartCount = 16;
inline constexpr int kAimPartsMask = (1 << kAimPartCount) - 1;
inline constexpr int kAimPartChest = 2;
inline constexpr int AimPartBoneSlot(int part) {
    return part < 0 || part >= kAimPartCount || part == kAimPartChest
        ? -1 : part < kAimPartChest ? part : part - 1;
}

enum class ECoverRenderMode { Physx, Offset };

enum class EBoxStyle { Full, Corner, Edge };

enum class EWeaponAimGroup {
    Pistol = 0,
    Shotgun = 1,
    SMG = 2,
    LMG = 3,
    Justice = 4,
    Guardian = 5,
    Rifle = 6,
    Sniper = 7,
    Other = 8,
};

constexpr size_t kWeaponAimGroupCount = 9;
using AimBone = EAimBone;
using CoverRenderMode = ECoverRenderMode;
using WeaponAimGroup = EWeaponAimGroup;

struct PlayerCheats {
    bool draw_bone          = true;
    float bone_thickness    = 1.5f;
    float bone_joint_radius = 1.7f;   // Optional non-head joint point radius.
    bool bone_head_solid    = false;
    bool bone_miss_hand_mode = false;
    bool bone_point_show    = false;
    bool draw_box           = true;
    EBoxStyle box_style     = EBoxStyle::Corner;
    float box_thickness     = 1.5f;
    bool draw_blood         = true;
    bool draw_armor         = true;
    bool draw_ammo          = false;
    bool draw_head_icon     = true;
    float head_icon_size    = 0.22f; // 特工头像直径相对框宽(仅 head_icon_fixed_size=false 时用)
    bool  head_icon_fixed_size = true; // true=固定像素大小,不随距离缩放
    float head_icon_px      = 24.f;  // 固定模式下的头像直径(像素)
    bool draw_weapon_icon   = true;
    bool draw_weapon_text   = false;
    bool draw_player_name   = true;
    bool draw_distance      = true;
    bool draw_snap_line     = true;
    bool draw_ai_label      = true;
    bool draw_spike_marker  = true;
    bool spike_carrier_red_name = true;
    bool draw_crouch_marker = false;
    int player_name_pos     = 0; // 0=top, 1=right, 2=bottom
    float player_name_size  = 14.f;
    int weapon_icon_pos     = 0; // 0=top, 1=right, 2=bottom
    float weapon_icon_size  = 1.0f;  // 相对框宽倍率(仅 weapon_icon_fixed_size=false 时用)
    bool  weapon_icon_fixed_size = true; // true=固定像素大小,不随距离缩放
    float weapon_icon_px    = 22.f;  // 固定模式下的图标高度(像素)
    int weapon_text_pos     = 1; // 0=top, 1=right, 2=bottom
    float weapon_text_size  = 13.f;
    int bar_position        = 0;
    int health_bar_position = 0;
    int armor_bar_position  = 2;
    float health_bar_thickness = 5.0f;
    float armor_bar_thickness  = 5.0f;
    float health_armor_gap     = 3.0f;
    // Visible uses cyan/white; covered uses crimson/pink. Health and armor keep
    // their green/blue meaning in both states instead of collapsing to yellow.
    std::array<float, 3> box_color = {0.180f, 0.880f, 0.820f};
    std::array<float, 3> bone_color = {0.960f, 0.980f, 1.000f};
    std::array<float, 3> snap_line_color = {0.180f, 0.880f, 0.820f};
    std::array<float, 3> health_color = {0.180f, 0.950f, 0.360f};
    std::array<float, 3> armor_color = {0.180f, 0.550f, 1.000f};
    std::array<float, 3> name_color = {1.000f, 1.000f, 1.000f};
    std::array<float, 3> ai_color = {0.720f, 0.560f, 1.000f};
    std::array<float, 3> weapon_color = {1.000f, 1.000f, 1.000f};
    std::array<float, 3> distance_color = {1.000f, 1.000f, 1.000f};
    std::array<float, 3> cover_box_color = {1.000f, 0.250f, 0.380f};
    std::array<float, 3> cover_bone_color = {1.000f, 0.550f, 0.720f};
    std::array<float, 3> cover_snap_line_color = {1.000f, 0.250f, 0.380f};
    std::array<float, 3> cover_health_color = {0.160f, 0.780f, 0.300f};
    std::array<float, 3> cover_armor_color = {0.140f, 0.450f, 0.920f};
    std::array<float, 3> cover_info_color = {1.000f, 0.720f, 0.780f};
    bool cover_color_enabled = true;
    ECoverRenderMode cover_render_mode = ECoverRenderMode::Physx;
};

struct WorldCheats {
    bool draw_spike                = true;
    bool draw_spike_drop           = false;
    bool draw_spike_status         = true;
    bool draw_spike_countdown      = true;
    // Native-owned Fuzz spike presentation. Negative coordinates mean auto.
    bool spike_icon               = false;
    bool spike_distance           = true;
    float spike_size               = 30.f;
    float spike_panel_scale        = 1.f;
    float spike_panel_x            = -1.f;
    float spike_panel_y            = -1.f;
    bool draw_throwable_projectile = false;
    bool draw_material             = true;
    bool draw_hack_pc              = false;
    bool draw_code_door            = false;
    bool debug_show_model          = false;
    bool debug_show_class          = false;
    int debug_model_refresh_ms     = 250;
};

struct MiscCheats {
    bool debug_info = false;
    bool enable_esp = true;
    bool show_overlay_minimap = false;
    int fps = 120;
    bool sniper_crosshair = false;
    bool dynamic_island = true;
    float dynamic_island_offset_y = 0.0f;
    bool early_warning = false;
    bool light_theme = false;
    int coordinate_decrypt_mode = 1; // 0=off, 1=existing recovery, 2=Top-Pro recovery
    int coord_range = 0;
};

struct RadarCheats {
    bool enabled = false;
    int send_hz = 60;
    int web_fps = 60;
    float radar_x = 400.0f;
    float radar_y = 400.0f;
    float radar_size = 100.0f;
    float radar_scale = 50.0f;
    bool small_map_mode = false;
    bool radar_agent_icon = false;
    float radar_icon_size = 14.0f;
};

struct RecoilWeaponCheats {
    bool enabled      = true;
    float strength    = 6.f;
    float delay_ms    = 0.f;
};

struct RecoilWeaponConfig {
    int ui_group = static_cast<int>(EWeaponAimGroup::Rifle);
    std::array<RecoilWeaponCheats, kWeaponAimGroupCount> groups{};
};

enum class EAimOutputChannel : int {
    Off   = 0,
    Touch = 1,
    Gyro  = 2,
    Both  = 3,
};

enum class EInputChannelMode : int {
    Auto        = 0,
    Disabled    = 1,
    Gyro        = 2,
    DriverTouch = 3,
    WriteTouch  = 4,
    Both        = 5,
};

struct InputChannelConfig {
    EInputChannelMode aim = EInputChannelMode::Gyro;
    EInputChannelMode recoil = EInputChannelMode::Auto;
    EInputChannelMode trigger = EInputChannelMode::DriverTouch;
};

// 编号 = ZEN AimConfig+0xC(LockMode)原生取值。权威出处是 _Z6AimBotPv 内的 switch
// @0x4f93a0(同一份逻辑在 0x4f95c0 / 0x4f9db8 各复制了一遍):
//   case 0 -> loc_4F96D8 : (WeaponState & ~2)==4                      = 开火
//   case 1 -> loc_4F96C8 : ZoomCameraStatus(var_C80)==0x100           = 开镜(纯开镜)
//   case 2               : 无条件 1                                   = 强锁
//   case 3 -> loc_4F96BC : g_CachedIsCrouching                        = 蹲锁
//   case 4 -> loc_4F96D4 : 不蹲直接 bail, 蹲了再落进 case 0 的开火判定 = 蹲且开火
//   case 5 @0x4f93f0     : 开火判定结果 | g_CachedIsCrouching          = 蹲或开火
//   default(>5)          : var_C3C 保持 0                             = 不自瞄
//
// 每个 case 体的收尾都是 `CSINC W9, W8, WZR, NE` ⇒ `结果 = 条件 ? 1 : W8`。曾经把 W8
// 误读成"开火闸门"、于是把 case 1 写成"开镜或开火"。W8 的真实来源在 0x4f9330..0x4f93a0:
//   0x4f9354 W8 = (cfg[+1]==1) ? read<uchar>(cfg+2) : 0     // AimProp / AimDestroyableProp
//   0x4f936c W10 = (var_C70 != 0)                           // var_C70 = read<int>(pawn+0x450)
//   0x4f9394 EOR W8,W8,#1 ; 0x4f939c AND W8,W10,W8          // W8 = 用技能道具 && !cfg[+2]
// 在该参考二进制里 pawn+0x450 是版本绑定的技能信号；当前 1.24 SDK 的同一偏移已经落入
// MovementModeChangedDelegate，Titan 不复用这个不可靠兜底。普通武器的 case 1 仍是纯开镜，
// 没有任何开火项。别再写回 ScopeOrFire。
//
// 旧版(schemaVersion 1)是 Titan 自造顺序 Force/FireOnly/ScopeOnly/ScopeOrFire/
// ScopeAndFire/CrouchOnly, 与本表不兼容; 落盘的是整数, 所以老配置必须迁移,
// 见 runtime_config.cpp 的 MigrateLegacyAimTrigger。
enum class EAimTriggerMode : int {
    FireOnly      = 0,
    ScopeOnly     = 1,
    Force         = 2,
    CrouchOnly    = 3,
    CrouchAndFire = 4,
    CrouchOrFire  = 5,
};

// 自瞄响应曲线：把线性硬 cap(scale = cap/length) 换成用户自定义的
// 输入→输出映射。t = length_px / cap_px（clamp 0..1），Curve(t) 是增益系数(0..1)。
// 默认 enabled=false，行为等价原线性 cap；开启后走 Lagrange 插值 min(order, node_count-1) 阶。
// 5 节点上限 = 4 阶多项式；order 上限 5 是留给未来加 6 点扩展。Runge 振荡由输出 clamp 兜。
constexpr int kAimCurveMaxNodes = 5;
struct AimResponseCurve {
    bool enabled = false;
    bool bezier = true;
    std::array<float, 4> bezier_handles{0.25f, 0.25f, 0.75f, 0.75f};
    int  order = 1;         // 1..5，实际使用 min(order, node_count-1)
    int  node_count = 2;    // 2..5
    // 节点归一化到 [0,1] × [0,1]；节点按 x 排序。UI 保证首末端点 x=0/x=1 且不删。
    // 默认线性 y=x：t=0 → 0，t=1 → 1，等价原硬 cap。
    float nodes_x[kAimCurveMaxNodes] = {0.0f, 1.0f, 0.0f, 0.0f, 0.0f};
    float nodes_y[kAimCurveMaxNodes] = {0.0f, 1.0f, 0.0f, 0.0f, 0.0f};
};

struct AimWeaponCheats {
    bool enabled = true;
    float range = 100.f;
    EAimBone aim_bone = EAimBone::Head;
    int aim_parts = -1; // -1: legacy aim_bone; otherwise kAimPartCount bits; 0: none.
    float max_aim_distance = 90.f;
    bool aim_destroyable_props = false;
    bool aim_iso_ball = false;
    bool aim_ultimate_item = false;
    // 自瞄平滑(UI) = Zenith AimSpeed。陀螺路径=像素圆形 cap;触摸路径=err/max(200-AimSpeed,1)。
    // 对方 UI 1~200 step0.1。ZEN 新装默认 30，但 Titan 历史默认与已有调参基线是 40；
    // 不能因参考实现的出厂 seed 静默把本项目拉力降低 25%。
    // 该构造函数把常量池 xmmword_C8030 = (150.0, 100.0, 30.0, 1.0) 整块 STR/STUR 到每个
    // WeaponAimConfig 的 +0x10(证据: [X0,#0xBC]=172+16, [X0,#0xF0]=224+16, [X0,#0x1C0]=432+16
    // 等 7 处), 即 HipRadius=150 / ScopeRadius=100 / AimSpeed=30 / Predict=1.0。
    // 该值用于核对参考实现；Titan 的兼容 seed 仍保留为 40，见下方字段默认值。
    float aim_speed   = 40.0f;
    float hip_radius  = 150.f;
    float scope_radius = 100.f;
    // 参考实现只在"360°+霰弹枪"分支读这个距离门;0=不启用该门。
    // 普通自瞄与其它枪械组一律走像素 FOV(hip/scope_radius)。
    float shotgun_max_dist = 0.0f;
    // 霰弹枪组的 360°自瞄位;运行态有效值 = 全局开关 || 本位。
    bool shotgun_full_circle = false;
    // Zenith AimTargetPriority: 0=准星/屏幕距离优先,1=世界距离优先。
    // 360°自瞄生效时强制走世界距离优先。
    int aim_target_priority = 0;
    // Predict 出厂 1.0 —— xmmword_C8030 的第 4 个 lane(见上)。默认 0 = 全枪出厂不预判,
    // 移动目标一律打在身后, 是"硬锁锁空气"的一部分。UI 量程 0~3 两边一致, 数值可直接照搬。
    float predict     = 1.0f;
    float switch_delay_ms = 0.0f;
    // Brief read failures should pause output instead of handing the lock to
    // another candidate. Zero disables the grace period.
    float target_dropout_grace_ms = 250.0f;
    // Require the aim center to be inside the ESP player box before acquiring.
    bool box_aim = false;
    // per-group output_channel 已删除:陀螺/触摸由 gyro/touch.enabled + 驱动就绪决定
    // (对齐 ZEN,无"每组输出通道"概念)。EAimOutputChannel 枚举仍用于 master-off 判定与 UI。
    // aim_trigger 出厂 = ZEN LockMode 默认值 0(开火)。Config::Config() 只对每组 base+16
    // 写那一个 Q 寄存器, +0xC(LockMode)所在的整块由 memset 清零 ⇒ 默认 FireOnly。
    // Fresh configs acquire immediately. Conditional fire/ADS/crouch modes
    // remain available as explicit per-group choices.
    EAimTriggerMode aim_trigger = EAimTriggerMode::Force;
    bool show_aim_circle  = true;
    // ZEN StopAim(cfg+7)默认 false。为 true 时 0x4f6770 那道闸门要求本机平面速度 < 1.0
    // 才放行自瞄 —— 出厂开着等于"一走动就没有自瞄", 正是"自瞄手感不佳/不好用"的头号来源。
    bool stop_aim         = false;
    bool draw_reticle     = false;
    bool draw_crosshair   = false;
    bool draw_reticleline = false;
    bool   cover_no_aim    = true;
    // 每组独立的响应曲线（跟 aim_speed 一致的组独立粒度）。默认线性 y=x + enabled=false。
    AimResponseCurve response_curve{};
};

struct AimWeaponConfig {
    bool use_group_config = true;
    int ui_group = static_cast<int>(EWeaponAimGroup::Rifle);
    std::array<AimWeaponCheats, kWeaponAimGroupCount> groups{};
    // 对方 GyroSensitivity UI 10~400,BSS 默认 100;公式 100/sens。
    int gyro_sensitivity = 100;
    // 对方 AimMoveMultiplier / GyroSpeed UI 0.5~4.0,默认 1.0。
    float global_aim_mult = 1.0f;
};

struct GyroCheats {
    bool enabled             = true;
    float range              = 100.f;
    // 历史 seed 曾为 strength*response≈1.204;与每枪 AimSpeed 的 Titan 兼容默认一致为 40。
    float aim_speed          = 40.0f;
    EAimBone aim_bone         = EAimBone::Head;
    float max_aim_distance   = 90.f;
    bool fire_only_gyro      = true;
    bool recoil_control      = true;
    // Inverse gyro responses are opt-in for fresh configurations.
    bool invert_gyro_x       = false;
    bool invert_gyro_y       = false;
    int gyro_orientation     = 2;
    bool gyro_auto_orient    = true;
    bool gyro_swap_xy        = false;
};

struct TouchCheats {
    bool enabled             = true;
    bool show_touch_point    = false;
    bool hide_touch_range_circle = false;
    bool invert_x            = false;
    bool invert_y            = false;
    float touch_x            = 700.f;
    float touch_y            = 1700.f;
    float touch_size         = 18.f;
    float touch_range        = 200.f;
    float aim_speed          = 16.f;
    bool fire_only_touch     = true;
    bool recoil_control      = true;
    bool recoil_only         = true;  // 没有自瞄目标但开火时，仍允许触摸压枪独立工作。
    float max_step           = 18.f;   // 每帧最大移动步长，旧固定 6px 太软。
    float filter_strength    = 0.0f;   // 0=直拉/无滤波，1=强滤波。
};

struct TriggerCheats {
    bool enabled              = false;
    bool auto_trigger         = true;
    bool magnetic_trigger     = false;
    bool release_to_fire      = false; // 命中释放时点射
    // ZEN StopTrigger(TriggerConfig+0x19) @0x4f9d10: 读 root(pawn+0x198)+0x158 的速度,
    // sqrt(x²+y²) < 1.0 才允许扳机 —— 语义是"移动时停扳机", 不是"丢失命中立即释放"。
    // 默认 false(Config::Config() 里整块清零)。
    bool stop_trigger         = false; // 移动时停扳机(本机平面速度 >= 1.0 即封锁)
    bool no_spread_trigger    = false; // 狙击枪开镜稳定后再允许自动开火
    bool head_trigger         = true;  // 头部圆半径优先
    int click_mode            = 0;     // 0=内核驱动触摸，1=写入触摸，2=禁用
    float fire_x              = 2450.f;
    float fire_y              = 3300.f;
    float fire_random_radius  = 50.f;  // 开火点随机圆扰动
    float trigger_radius_percent = 28.f;
    float head_radius_px      = 28.f;  // 保留全局 HeadTriggerRadius 配置，不参与当前命中算法
    uint32_t trigger_delay_ms = 0;
    uint32_t fire_time_ms     = 90; // 扳机按住窗口；45ms 经常早于 pawn+RecoilBaseData 刷新。
    uint32_t fire_interval_ms = 45; // 两次扳机点击之间的节奏间隔
    EAimBone trigger_bone     = EAimBone::Head;
    // sub_4104B6640:bit0头、bit1颈、bit2骨盆、bit3全部15骨骼。
    int trigger_parts         = 1;
    int bone_mask             = -1; // -1: legacy trigger_parts; otherwise one bit per existing bone slot.
};

inline int AimPartsFromBone(EAimBone bone) {
    switch (bone) {
        case EAimBone::Neck: return 2;
        case EAimBone::Chest: return 4;
        case EAimBone::Nearest: return 7;
        default: return 1;
    }
}
inline int SelectedAimParts(const AimWeaponCheats& config) {
    return config.aim_parts < 0 ? AimPartsFromBone(config.aim_bone) : config.aim_parts & kAimPartsMask;
}
inline void SetSelectedAimParts(AimWeaponCheats& config, int parts) {
    parts &= kAimPartsMask;
    config.aim_parts = parts;
    config.aim_bone = parts == 1 ? EAimBone::Head : parts == 2 ? EAimBone::Neck :
                      parts == 4 ? EAimBone::Chest : EAimBone::Nearest;
}
inline EAimBone SelectedAimBone(const AimWeaponCheats& config) {
    switch (SelectedAimParts(config)) {
        case 1: return config.aim_bone == EAimBone::ForceHead ? EAimBone::ForceHead : EAimBone::Head;
        case 2: return EAimBone::Neck;
        case 4: return EAimBone::Chest;
        default: return EAimBone::Nearest;
    }
}
inline int SelectedTriggerBones(const TriggerCheats& config) {
    return config.bone_mask < 0 ? ((config.trigger_parts & 8) ? 0x7fff : config.trigger_parts & 7)
                                : config.bone_mask & 0x7fff;
}
inline void SetSelectedTriggerBones(TriggerCheats& config, int mask) {
    config.bone_mask = mask & 0x7fff;
    config.trigger_parts = config.bone_mask == 0x7fff ? 8 : config.bone_mask & 7;
}

struct TriggerWeaponConfig {
    bool use_group_config = true;
    int ui_group = static_cast<int>(EWeaponAimGroup::Rifle);
    std::array<TriggerCheats, kWeaponAimGroupCount> groups{};
};

struct PhysxCheats {
    bool enabled = false;
    bool use_line_of_sight = false;
    bool debug_hint = false;
    int refresh_interval_ms = 100;
    // Debug: render every triangle in DynamicLoad + HeightField + DynamicRigid
    // BVH as ImGui line segments in the overlay. Use for eyeballing whether a
    // specific building actually made it into the physics scene.
    bool draw_debug_mesh = false;
    float debug_mesh_radius_cm = 20000.f;  // 200 m — large buildings need room for AABB test
    // 动态遮挡层(技能烟墙 + 赛博笼)。这层不进 embree BVH, 是每帧从技能 actor
    // 重建的解析几何, 挂在 physx_trace_scene 之后 —— 见 visibility/dynamic_occluder.cpp。
    // 默认开、悬浮窗不给开关: 对方那边它就是掩体判定的固有组成部分, 关掉只会让
    // 烟里的敌人一直显示成"掩体前"。留字段只为出问题时能从 JSON 关掉。
    bool dynamic_smoke = true;
};

struct SkillCheats {
    bool destroyable = false;
    bool flash = false;
    bool damage = false;
    bool utility = false;
    bool smoke = false;
    bool iso_ball = false;
    bool exp_ball = false;
    bool pickup_weapon = false;
    float text_size = 18.f;
    std::array<float, 3> destroyable_enemy_color = {1.000f, 0.314f, 0.314f};
    std::array<float, 3> destroyable_team_color = {0.333f, 0.784f, 1.000f};
    std::array<float, 3> flash_enemy_color = {1.000f, 0.878f, 0.235f};
    std::array<float, 3> flash_team_color = {0.400f, 0.850f, 1.000f};
    std::array<float, 3> damage_enemy_color = {1.000f, 0.471f, 0.118f};
    std::array<float, 3> damage_team_color = {0.420f, 0.850f, 0.350f};
    std::array<float, 3> utility_enemy_color = {0.635f, 0.420f, 1.000f};
    std::array<float, 3> utility_team_color = {0.380f, 0.800f, 1.000f};
    std::array<float, 3> smoke_enemy_color = {0.706f, 0.706f, 0.706f};
    std::array<float, 3> smoke_team_color = {0.450f, 0.750f, 0.950f};
    std::array<float, 3> iso_ball_enemy_color = {0.780f, 0.420f, 1.000f};
    std::array<float, 3> iso_ball_team_color = {0.420f, 0.850f, 1.000f};
    std::array<float, 3> exp_ball_enemy_color = {0.000f, 0.860f, 1.000f};
    std::array<float, 3> exp_ball_team_color = {0.350f, 0.950f, 1.000f};
    std::array<float, 3> pickup_weapon_color = {1.000f, 0.900f, 0.620f};
};

// 背闪(AntiFlash):检测敌方闪光弹 → 按英雄延迟 → 转身背对 → 保持 → 回正。
// 1:1 对齐 ZEN 配置块 base 0x410DC05B0 + 0x9C..0xD8(见 docs/antiflash/20_SPEC_consolidated.md)。
// 默认值取自 ZEN 默认链 sub_410466D7C 的 128-bit 常量存储(0x410083370 / 0x410083830)。
struct AntiFlashCheats {
    bool  enabled = false;         // +0x9C "背闪开关"
    bool  skip_team = false;       // +0x9D "不背队友" 只躲敌方闪
    float angle = 90.f;            // +0xA0 转身角度(度)
    float speed = 10.f;            // +0xA4 陀螺步长上限倍率(越大越快)
    float return_delay = 100.f;    // +0xA8 保持时长(ms)后回正
    float pitch_random = 35.f;     // +0xAC pitch 随机半径(度)
    bool  custom_timing = false;   // +0xB5 关=用内置常量,开=用下面 8 条

    // 每英雄延迟(ms)。ZEN 菜单无 per-hero checkbox:值为 0 即该英雄关闭(滑条显示 OFF)。
    float phoenix_timing = 500.f;  // +0xB8 不死鸟
    float breach_timing = 300.f;   // +0xBC 铁壁
    float yoru_timing = 500.f;     // +0xC0 夜露
    float kayo_low_timing = 800.f; // +0xC4 KO低抛
    float kayo_high_timing = 1400.f;      // +0xC8 KO高抛
    float kayo_collision_timing = 700.f;  // +0xCC KO碰后
    float skye_timing = 100.f;     // +0xD0 斯凯
    // ZEN 两条默认链在此分歧(配置默认 100 / 运行时内置 200)。CustomTiming 默认关 →
    // 实际生效的是运行时内置那条,故取 200。
    float vyse_timing = 200.f;     // +0xD8 维斯
};

struct WeaponSensCorrection {
    float sc10103 = 0.0f;  // 手枪
    float sc10201 = 0.0f;  // 蜂刺
    float sc10202 = 0.0f;  // 骇灵
    float sc10401 = 0.0f;  // 狂徒
    float sc10403 = 0.0f;  // 幻影
    float sc10404 = 0.0f;  // 獠犬
    float sc10601 = 0.0f;  // 战神
    float sc10602 = 0.0f;  // 奥丁
    float sc10105 = 0.0f;  // 鬼魅
    float sc10402 = 0.0f;  // 戍卫
};

struct CheatConfig {
    PlayerCheats player;
    WorldCheats  world;
    MiscCheats   misc;
    RadarCheats  radar;
    InputChannelConfig input;
    AimWeaponConfig aim_weapon;
    GyroCheats   gyro;
    TouchCheats  touch;
    TriggerCheats trigger;
    TriggerWeaponConfig trigger_weapon;
    RecoilWeaponConfig recoil_weapon;
    PhysxCheats physx;
    SkillCheats skill;
    AntiFlashCheats anti_flash;
    WeaponSensCorrection weapon_sc;
    bool  show_aim_circle = true;
    bool  aim_circle_gun_only = true;  // 仅持枪时显示自瞄圈（近战/技能武器不显示）
    bool  show_center_dot = false;     // 屏幕中心准星点（独立于自瞄圈的开关）
    // 扳机判定圈：判定范围按目标距离缩放，圈半径由运行态发布（当前最近目标的实际
    // 判定半径），所以只有场上有目标时才画得出来。默认开，方便直观调「判定范围」。
    bool  show_trigger_circle = true;
};

inline bool AnyTriggerGroupEnabled(const CheatConfig& cfg)
{
    if (!cfg.trigger_weapon.use_group_config) {
        return cfg.trigger.enabled;
    }
    return std::any_of(
        cfg.trigger_weapon.groups.begin(),
        cfg.trigger_weapon.groups.end(),
        [](const TriggerCheats& trigger) { return trigger.enabled; });
}

// One gate shared by reader, PhysX lifecycle and LOS cache pumping.  The
// backend is not kept alive merely because the config object defaults to
// PhysX: it is needed only by ESP cover coloring, an active cover-aware aim or
// trigger path, or anti-flash.
inline bool NeedsPhysxLineOfSight(const CheatConfig& cfg)
{
    if (cfg.misc.enable_esp && cfg.player.cover_color_enabled) {
        return true;
    }
    const bool output_enabled = cfg.gyro.enabled || cfg.touch.enabled;
    if (output_enabled) {
        for (const auto& aim : cfg.aim_weapon.groups) {
            if (aim.enabled && aim.cover_no_aim) return true;
        }
    }
    if (AnyTriggerGroupEnabled(cfg)) {
        for (const auto& aim : cfg.aim_weapon.groups) {
            if (aim.cover_no_aim) return true;
        }
    }
    return cfg.anti_flash.enabled;
}

const char* WeaponAimGroupKey(EWeaponAimGroup group);
const char* WeaponAimGroupDisplayName(EWeaponAimGroup group);
EWeaponAimGroup ResolveWeaponAimGroup(int weapon_id);

// 持械分类结果:对齐 ZEN AimBot 的单数字梯子(weapon id → group,未知→skip)。Titan 把
// "是枪 / 已知非自瞄近战 / 读不到"三态收进一次分类,取代过去 IsRuntimeGunWeaponId 白名单 +
// IsKnownNonAimHeldItemId 黑名单 + ResolveWeaponAimGroup 三张平行表(白名单已验证与梯子逐 id 等价)。
enum class EHeldWeaponKind : uint8_t {
    Gun,          // 命中武器组梯子 → 正常自瞄
    // 确读到的非火器 id(火器波段 101xx-106xx 之外):刀 / spike / 爆能器 / 各种技能与大招道具。
    // fail-closed 挡角色自瞄;白名单人物大招由 held_ultimate_weapon_mode 单独放行。
    KnownNonAim,
    Unknown,      // 读不到 id(WeaponId==0 天堂读失败)/ 垃圾读 / 波段内未登记的新枪,fail-open
};

struct HeldWeaponClass {
    EWeaponAimGroup group = EWeaponAimGroup::Other;  // Gun → 梯子结果;其它 → Other
    EHeldWeaponKind kind  = EHeldWeaponKind::Unknown;
};

// 唯一持械分类入口。先走武器梯子;梯子未命中时按火器波段判定:波段外的合理 id = 确读到的
// 非火器(近战 / 技能 / 大招道具)→ KnownNonAim,其余(读失败 / 垃圾 / 波段内新枪)→ Unknown。
HeldWeaponClass ClassifyHeldWeapon(int weapon_id);

// 建帧武器分组的 fail-open 路由:Gun 用真实组,未知 / 非自瞄近战 → 默认枪械组 Rifle,让陀螺
// 力路径在读不到 id 时保持在线(刻意偏离 ZEN 的"未知→清空")。大招走独立信号,不经过这里。
EWeaponAimGroup ResolveFrameAimGroup(const HeldWeaponClass& held);
AimWeaponCheats AimWeaponConfigFromGyro(const GyroCheats& gyro);
const AimWeaponCheats& GetAimGroupConfig(const CheatConfig& config, EWeaponAimGroup group);
AimWeaponCheats GetActiveAimConfig(const CheatConfig& config, int weapon_id);
const RecoilWeaponCheats& GetRecoilGroupConfig(const CheatConfig& config, EWeaponAimGroup group);
RecoilWeaponCheats GetActiveRecoilConfig(const CheatConfig& config, int weapon_id);
TriggerCheats MergeTriggerConfigForGroup(const TriggerCheats& base, const TriggerCheats& group);
const TriggerCheats& GetTriggerGroupConfig(const CheatConfig& config, EWeaponAimGroup group);
TriggerCheats GetActiveTriggerConfig(const CheatConfig& config, int weapon_id);
bool CheatConfigEquals(const CheatConfig& lhs, const CheatConfig& rhs);
