#include "runtime_config.h"
#include "aim_parts_codec.h"
#include "response_curve_codec.h"
#include "../state/cheat_state_schema.h"
#include "../runtime/aim_curve.h"

#include "Android_driver/kernel_driver.h"
#include "../radar/radar_settings.h"

#include <android/log.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cerrno>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace titan::codv {
namespace {

constexpr const char* kTitanRootPath = "/data/adb/WBC";
constexpr const char* kDefaultConfigPath = "/data/adb/WBC/wbc_config.json";
// Kept only for source compatibility with the retired migration helper below.
constexpr const char* kLegacyRootPath = "/data/adb/Titan";
constexpr const char* kLegacyConfigPath = "/data/adb/Titan/titan_config.json";

// 品牌改名前的历史落点。仅用于首次启动时把旧配置搬到新目录，之后不再读写。

} // namespace

namespace {

bool IsEnabledValue(const std::string& value) {
    return value == "enabled" || value == "on" || value == "true" || value == "1";
}

bool IsBothMove(const std::string& value) {
    return value == "both" || value == "all" || value == "3";
}

bool IsAutoMove(const std::string& value) {
    return value == "auto" || value == "automatic";
}

bool IsGyroMove(const std::string& value) {
    return value == "gyro" || IsBothMove(value) || IsAutoMove(value);
}

bool IsMoveEnabled(const std::string& value) {
    return IsGyroMove(value) || value == "orange_touch" || value == "write_touch" ||
           value == "driver_touch" || value == "kernel_touch" ||
           value == "system_touch" || value == "touch";
}

bool IsTouchMove(const std::string& value) {
    return value == "orange_touch" || value == "write_touch" ||
           value == "driver_touch" || value == "kernel_touch" ||
           value == "system_touch" || value == "touch" || IsBothMove(value) || IsAutoMove(value);
}

std::string NormalizeModeValue(std::string value) {
    for (char& ch : value) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return value;
}

EInputChannelMode ReadInputChannelModeValue(const std::string& raw,
                                            EInputChannelMode fallback) {
    const std::string value = NormalizeModeValue(raw);
    if (value == "disabled" || value == "off" || value == "false" || value == "0") {
        return EInputChannelMode::Disabled;
    }
    if (IsAutoMove(value)) {
        return EInputChannelMode::Auto;
    }
    if (IsBothMove(value)) {
        return EInputChannelMode::Both;
    }
    if (value == "gyro") {
        return EInputChannelMode::Gyro;
    }
    if (value == "write_touch" || value == "system_touch") {
        return EInputChannelMode::WriteTouch;
    }
    if (value == "orange_touch" || value == "driver_touch" ||
        value == "kernel_touch" || value == "touch") {
        return EInputChannelMode::DriverTouch;
    }
    return fallback;
}

bool InputModeAllowsGyro(EInputChannelMode mode) {
    return mode == EInputChannelMode::Auto ||
           mode == EInputChannelMode::Gyro ||
           mode == EInputChannelMode::Both;
}

bool InputModeAllowsTouch(EInputChannelMode mode) {
    return mode == EInputChannelMode::Auto ||
           mode == EInputChannelMode::DriverTouch ||
           mode == EInputChannelMode::WriteTouch ||
           mode == EInputChannelMode::Both;
}

EAimOutputChannel AimOutputFromInputMode(EInputChannelMode mode) {
    switch (mode) {
        case EInputChannelMode::Disabled:
            return EAimOutputChannel::Off;
        case EInputChannelMode::Gyro:
            return EAimOutputChannel::Gyro;
        case EInputChannelMode::DriverTouch:
        case EInputChannelMode::WriteTouch:
            return EAimOutputChannel::Touch;
        case EInputChannelMode::Auto:
        case EInputChannelMode::Both:
        default:
            return EAimOutputChannel::Both;
    }
}

// input.aim → gyro/touch aim 使能;input.recoil → recoil 使能。单一真源:此前同一公式被拷贝
// 两份(json.empty() 早返回路径 + 读完 JSON 后重推),任一处漏改就 desync。抽成一函数在两处
// 各调一次,读调用时 out.input.* 现值,保留"JSON 前默认 / JSON 后覆盖"两次求值语义。
void DeriveChannelEnablement(const TitanRuntimeConfig& runtime, CheatConfig& out) {
    if (!runtime.aim_enabled) {
        out.gyro.enabled = false;
        out.touch.enabled = false;
    } else {
        out.gyro.enabled =
            runtime.kernel_gyro_enabled && InputModeAllowsGyro(out.input.aim);
        out.touch.enabled =
            runtime.kernel_touch_enabled && InputModeAllowsTouch(out.input.aim);
    }
    out.gyro.recoil_control =
        runtime.kernel_gyro_enabled && InputModeAllowsGyro(out.input.recoil);
    out.touch.recoil_control =
        runtime.kernel_touch_enabled && InputModeAllowsTouch(out.input.recoil);
}

int TriggerClickModeFromInputMode(EInputChannelMode mode) {
    switch (mode) {
        case EInputChannelMode::WriteTouch:
            return 1;
        case EInputChannelMode::Disabled:
            return 2;
        case EInputChannelMode::Auto:
        case EInputChannelMode::Both:
        case EInputChannelMode::DriverTouch:
        case EInputChannelMode::Gyro:
        default:
            return 0;
    }
}

bool AimModeSupportsGyro(titan::driver::KernelDriverKind kind) {
    return titan::driver::KernelDriverHasKernelGyro(kind) ||
           titan::driver::KernelDriverUsesSystemGyroByDefault(kind);
}

bool DriverSupportsKernelTouch(titan::driver::KernelDriverKind kind) {
    return titan::driver::KernelDriverRequiresDedicatedTouch(kind);
}

bool DriverSupportsWriteTouch(titan::driver::KernelDriverKind kind) {
    return titan::driver::KernelDriverUsesSystemTouchByDefault(kind);
}

EInputChannelMode DefaultAimInputChannelForDriver(titan::driver::KernelDriverKind kind) {
    if (AimModeSupportsGyro(kind)) {
        return EInputChannelMode::Gyro;
    }
    if (DriverSupportsWriteTouch(kind)) {
        return EInputChannelMode::WriteTouch;
    }
    if (DriverSupportsKernelTouch(kind)) {
        return EInputChannelMode::DriverTouch;
    }
    return EInputChannelMode::Disabled;
}

EInputChannelMode DefaultTouchChannelForDriver(titan::driver::KernelDriverKind kind) {
    if (titan::driver::KernelDriverUsesSystemTouchByDefault(kind)) {
        return EInputChannelMode::WriteTouch;
    }
    return DriverSupportsKernelTouch(kind)
        ? EInputChannelMode::DriverTouch : EInputChannelMode::Disabled;
}

// Soft-remap：跨驱动保留用户通道；只在不兼容时转换 write_touch ↔ driver_touch。
// Auto/Both 原样保留（运行时再解析），避免保存/UI 路径把它们固化成驱动默认。
// 绝不能因为“驱动支持陀螺仪”就把 aim/recoil 强行改成 Gyro。
// kind==None：不做任何转换，防止驱动未配置时把 gyro 误改成 driver_touch 并写回磁盘。
EInputChannelMode SoftRemapInputChannel(EInputChannelMode mode,
                                        EChannelRole role,
                                        titan::driver::KernelDriverKind kind) {
    if (kind == titan::driver::KernelDriverKind::None) {
        return mode;
    }
    if (mode == EInputChannelMode::Disabled ||
        mode == EInputChannelMode::Auto ||
        mode == EInputChannelMode::Both) {
        return mode;
    }

    if (mode == EInputChannelMode::Gyro) {
        if (role == EChannelRole::Trigger) {
            // 扳机不走陀螺仪，落到当前驱动的触摸默认。
            return DefaultTouchChannelForDriver(kind);
        }
        if (AimModeSupportsGyro(kind)) {
            return EInputChannelMode::Gyro;
        }
        return DefaultAimInputChannelForDriver(kind);
    }

    if (mode == EInputChannelMode::DriverTouch) {
        if (DriverSupportsKernelTouch(kind)) {
            return EInputChannelMode::DriverTouch;
        }
        if (DriverSupportsWriteTouch(kind)) {
            return EInputChannelMode::WriteTouch;
        }
        return role == EChannelRole::Trigger
            ? DefaultTouchChannelForDriver(kind)
            : DefaultAimInputChannelForDriver(kind);
    }

    if (mode == EInputChannelMode::WriteTouch) {
        if (DriverSupportsWriteTouch(kind)) {
            return EInputChannelMode::WriteTouch;
        }
        if (DriverSupportsKernelTouch(kind)) {
            return EInputChannelMode::DriverTouch;
        }
        return role == EChannelRole::Trigger
            ? DefaultTouchChannelForDriver(kind)
            : DefaultAimInputChannelForDriver(kind);
    }

    return mode;
}

const char* InputChannelModeConfigName(EInputChannelMode mode) {
    switch (mode) {
        case EInputChannelMode::Disabled:
            return "disabled";
        case EInputChannelMode::Gyro:
            return "gyro";
        case EInputChannelMode::DriverTouch:
            return "driver_touch";
        case EInputChannelMode::WriteTouch:
            return "write_touch";
        case EInputChannelMode::Auto:
            return "auto";
        case EInputChannelMode::Both:
        default:
            return "both";
    }
}

// 仅做别名规范化（大小写/同义名 → 规范串），不按当前驱动 soft-remap。
// 驱动相关 remap 只在 ApplyRuntimeConfig / WriteRuntimeConfigSnapshot 做，
// 避免 Load 阶段驱动未就绪时把 gyro 改成 driver_touch。
std::string NormalizeAimMoveConfigValue(const std::string& raw) {
    const EInputChannelMode mode =
        ReadInputChannelModeValue(raw, EInputChannelMode::Gyro);
    return InputChannelModeConfigName(mode);
}

bool TryReadBoolConfigAny(const std::string& json,
                          std::initializer_list<std::string> keys,
                          bool& out) {
    for (const auto& key : keys) {
        const bool when_false = ReadBoolConfig(json, key.c_str(), false);
        const bool when_true = ReadBoolConfig(json, key.c_str(), true);
        if (when_false == when_true) {
            out = when_false;
            return true;
        }
    }
    return false;
}

std::string MoveModeFromLegacyChannels(bool gyro_on, bool touch_on) {
    if (gyro_on && touch_on) {
        return "both";
    }
    if (gyro_on) {
        return "gyro";
    }
    if (touch_on) {
        return "driver_touch";
    }
    return "disabled";
}

std::string LegacyAimMoveMode(const std::string& json) {
    bool legacy_gyro_aim = false;
    bool legacy_touch_aim = false;
    const bool has_legacy_gyro_aim = TryReadBoolConfigAny(
        json,
        {"native.gyro.enabled", "gyro.enabled", "GyroEnabled"},
        legacy_gyro_aim);
    const bool has_legacy_touch_aim = TryReadBoolConfigAny(
        json,
        {"native.touch.enabled", "touch.enabled", "TouchEnabled"},
        legacy_touch_aim);
    return MoveModeFromLegacyChannels(
        has_legacy_gyro_aim && legacy_gyro_aim,
        has_legacy_touch_aim && legacy_touch_aim);
}

const char* MoveModeConfigValue(EAimOutputChannel mode) {
    switch (mode) {
        case EAimOutputChannel::Touch: return "driver_touch";
        case EAimOutputChannel::Gyro: return "gyro";
        case EAimOutputChannel::Both: return "both";
        case EAimOutputChannel::Off:
        default: return "disabled";
    }
}

std::string LegacyTapMoveMode(const std::string& json) {
    const int click_mode = ReadClampedIntConfigAny(
        json,
        {"native.trigger.clickMode", "native.trigger.TriggerClickMode", "TriggerClickMode", "trigger_click_mode"},
        0,
        0,
        2);
    switch (click_mode) {
        case 0: return "driver_touch";
        case 1: return "write_touch";
        case 2:
        default: return "disabled";
    }
}

std::array<float, 3> ReadRgbConfig(const std::string& json,
                                   const char* key_prefix,
                                   const std::array<float, 3>& fallback) {
    std::array<float, 3> out = fallback;
    char key[96];
    std::snprintf(key, sizeof(key), "%sR", key_prefix);
    out[0] = std::clamp(ReadFloatConfig(json, key, out[0]), 0.0f, 1.0f);
    std::snprintf(key, sizeof(key), "%sG", key_prefix);
    out[1] = std::clamp(ReadFloatConfig(json, key, out[1]), 0.0f, 1.0f);
    std::snprintf(key, sizeof(key), "%sB", key_prefix);
    out[2] = std::clamp(ReadFloatConfig(json, key, out[2]), 0.0f, 1.0f);
    return out;
}

// 多前缀版：逐通道按 prefixes 从高优先级到低优先级找第一个命中即停。
// 与"按低到高顺序依次 ReadRgbConfig 覆盖"逐通道等价（后写赢 == 反序先命中赢），
// 但旧写法无论命不命中都要把每个前缀的 R/G/B 各扫一遍全文。
std::array<float, 3> ReadRgbConfigFirstOf(const std::string& json,
                                          const std::array<float, 3>& fallback,
                                          const char* const* prefixes,
                                          size_t prefix_count) {
    static constexpr char kChannelSuffix[3] = {'R', 'G', 'B'};
    // fallback 也要过 clamp：旧实现里规范键那一次 ReadRgbConfig 无论命不命中
    // 都会把当前值夹一遍，缺省色若越界过去也会被夹住。
    std::array<float, 3> out = {std::clamp(fallback[0], 0.0f, 1.0f),
                                std::clamp(fallback[1], 0.0f, 1.0f),
                                std::clamp(fallback[2], 0.0f, 1.0f)};
    for (size_t c = 0; c < 3; ++c) {
        for (size_t i = 0; i < prefix_count; ++i) {
            const char* prefix = prefixes[i];
            if (!prefix) continue;
            char key[96];
            std::snprintf(key, sizeof(key), "%s%c", prefix, kChannelSuffix[c]);
            float value = 0.0f;
            if (ReadFloatConfigOpt(json, key, value)) {
                out[c] = std::clamp(value, 0.0f, 1.0f);
                break;
            }
        }
    }
    return out;
}

bool TryParseAimBoneString(const std::string& value, EAimBone& out) {
    if (value == "head" || value == "Head") { out = EAimBone::Head; return true; }
    if (value == "neck" || value == "Neck") { out = EAimBone::Neck; return true; }
    if (value == "chest" || value == "Chest") { out = EAimBone::Chest; return true; }
    if (value == "nearest" || value == "Nearest") { out = EAimBone::Nearest; return true; }
    if (value == "forcehead" || value == "ForceHead" || value == "forceHead") {
        out = EAimBone::ForceHead; return true;
    }
    char* end = nullptr;
    const long raw = std::strtol(value.c_str(), &end, 10);
    if (end != value.c_str() && *end == '\0') {
        switch (raw) {
            case 0: out = EAimBone::Head; return true;
            case 1: out = EAimBone::Neck; return true;
            case 2: out = EAimBone::Chest; return true;
            case 3: out = EAimBone::Nearest; return true;
            case 4: out = EAimBone::ForceHead; return true;
            default: break;
        }
    }
    return false;
}

EAimBone ReadAimBoneIndexValue(int raw, EAimBone fallback) {
    switch (raw) {
        case 0: return EAimBone::Head;
        case 1: return EAimBone::Neck;
        case 2: return EAimBone::Chest;
        case 3: return EAimBone::Nearest;
        case 4: return EAimBone::ForceHead;
        default: return fallback;
    }
}

EAimBone ReadAimBoneConfigAny(const std::string& json,
                              std::initializer_list<std::string> keys,
                              EAimBone fallback) {
    for (const auto& key : keys) {
        std::string text;
        if (ReadStringConfigOpt(json, key.c_str(), text)) {
            EAimBone parsed = fallback;
            if (TryParseAimBoneString(text, parsed)) {
                return parsed;
            }
        }
        int raw = 0;
        if (ReadIntConfigOpt(json, key.c_str(), raw)) {
            return ReadAimBoneIndexValue(raw, fallback);
        }
    }
    return fallback;
}

EAimTriggerMode ReadAimTriggerModeValue(int raw, EAimTriggerMode fallback) {
    if (raw < 0 || raw > 5) return fallback;
    return static_cast<EAimTriggerMode>(raw);
}

// 缺省视为 1:老文件要么没写这个键,要么写的就是 1。
int ReadConfigSchemaVersion(const std::string& json) {
    int raw = 1;
    if (!ReadIntConfigOpt(json, "schemaVersion", raw) || raw < 1) return 1;
    return raw;
}

// schemaVersion<=1 时 aimTrigger 落盘的是 Titan 自造顺序:
//   0 Force / 1 FireOnly / 2 ScopeOnly / 3 ScopeOrFire / 4 ScopeAndFire / 5 CrouchOnly
// 新表(=ZEN LockMode 原生编号)见 cheat_state.h 的 EAimTriggerMode。落盘的是整数,
// 不迁移的话老用户存的"强锁(旧 0)"会静默变成"开火自瞄(新 0)" —— 不开火就完全不转,
// 正是用户报的"没锁人时候也转不动 / 开火时候陀螺仪转不动"。
// 旧 ScopeOrFire(3) / ScopeAndFire(4) 在 ZEN 里没有独立档位,一并并入最近的 ScopeOnly。
EAimTriggerMode MigrateLegacyAimTrigger(int raw, EAimTriggerMode fallback) {
    switch (raw) {
        case 0: return EAimTriggerMode::Force;        // 旧 Force
        case 1: return EAimTriggerMode::FireOnly;     // 旧 FireOnly
        case 2:                                       // 旧 ScopeOnly
        case 3:                                       // 旧 ScopeOrFire
        case 4: return EAimTriggerMode::ScopeOnly;    // 旧 ScopeAndFire
        case 5: return EAimTriggerMode::CrouchOnly;   // 旧 CrouchOnly
        default: return fallback;
    }
}

EAimTriggerMode ReadAimTriggerConfig(const std::string& json,
                                     const std::string& prefix,
                                     EAimTriggerMode fallback) {
    int raw = 0;
    // aimTrigger/AimTrigger 是 Titan 自己落盘的键,编号语义随 schemaVersion 变。
    if (ReadIntConfigOpt(json, (prefix + ".aimTrigger").c_str(), raw) ||
        ReadIntConfigOpt(json, (prefix + ".AimTrigger").c_str(), raw)) {
        if (ReadConfigSchemaVersion(json) < kTitanConfigAimTriggerSchema) {
            return MigrateLegacyAimTrigger(raw, fallback);
        }
        return ReadAimTriggerModeValue(raw, fallback);
    }
    // LockMode/lockMode 是 ZEN 原生键名(导入 ZEN 配置用),取值本来就是 ZEN 编号,
    // 任何 schemaVersion 下都不迁移。
    if (ReadIntConfigOpt(json, (prefix + ".LockMode").c_str(), raw) ||
        ReadIntConfigOpt(json, (prefix + ".lockMode").c_str(), raw)) {
        return ReadAimTriggerModeValue(raw, fallback);
    }
    return fallback;
}

EBoxStyle ReadBoxStyleValue(const std::string& value, EBoxStyle fallback) {
    if (value == "full" || value == "rect" || value == "0") return EBoxStyle::Full;
    if (value == "corner" || value == "corners" || value == "1") return EBoxStyle::Corner;
    if (value == "edge" || value == "side" || value == "2") return EBoxStyle::Edge;
    return fallback;
}

const char* TriggerGroupAliasKey(EWeaponAimGroup group) {
    switch (group) {
        case EWeaponAimGroup::Pistol: return "TrigPistol";
        case EWeaponAimGroup::Shotgun: return "TrigShotgun";
        case EWeaponAimGroup::SMG: return "TrigSMG";
        case EWeaponAimGroup::LMG: return "TrigLMG";
        case EWeaponAimGroup::Rifle: return "TrigRifle";
        case EWeaponAimGroup::Sniper: return "TrigSniper";
        case EWeaponAimGroup::Other: return "TrigOther";
        case EWeaponAimGroup::Justice:
        case EWeaponAimGroup::Guardian:
        default: return nullptr;
    }
}

const char* AimGroupAliasKey(EWeaponAimGroup group) {
    switch (group) {
        case EWeaponAimGroup::Pistol: return "AimPistol";
        case EWeaponAimGroup::Shotgun: return "AimShotgun";
        case EWeaponAimGroup::SMG: return "AimSMG";
        case EWeaponAimGroup::LMG: return "AimLMG";
        case EWeaponAimGroup::Rifle: return "AimRifle";
        case EWeaponAimGroup::Sniper: return "AimSniper";
        case EWeaponAimGroup::Other: return "AimOther";
        case EWeaponAimGroup::Justice:
        case EWeaponAimGroup::Guardian:
        default: return nullptr;
    }
}

template <typename T>
T ClampConfig(T value, T lo, T hi) {
    return std::max(lo, std::min(hi, value));
}

struct PlayerFieldReadVisitor {
    const std::string& json;
    const PlayerCheats& player;

    static std::string Path(const char* key) {
        std::string path = "native.visual.";
        path += key;
        return path;
    }

    template <class T, class Reader, class... Aliases>
    bool ReadFirst(T& out, const char* key, Reader reader, Aliases... aliases) const {
        const std::string path = Path(key);
        if (reader(json, path.c_str(), out)) return true;
        const std::array<const char*, sizeof...(Aliases)> keys{{aliases...}};
        for (const char* alias : keys) {
            if (alias && reader(json, alias, out)) return true;
        }
        return false;
    }

    template <class... Aliases>
    void Bool(bool& value, const char* key, Aliases... aliases) const {
        bool loaded = false;
        if (ReadFirst(loaded, key, ReadBoolConfigOpt, aliases...)) value = loaded;
    }

    template <class... Aliases>
    void Int(int& value, const char* key, int lo, int hi, Aliases... aliases) const {
        int loaded = value;
        ReadFirst(loaded, key, ReadIntConfigOpt, aliases...);
        value = ClampConfig(loaded, lo, hi);
    }

    template <class... Aliases>
    void Float(float& value, const char* key, float lo, float hi, Aliases... aliases) const {
        float loaded = value;
        ReadFirst(loaded, key, ReadFloatConfigOpt, aliases...);
        value = ClampConfig(loaded, lo, hi);
    }

    // 旧实现：先把每个 alias 全读一遍(后写赢)，最后再读一遍规范键。命不命中都扫，
    // 一个 3 别名的颜色字段固定 = 3 前缀 × 3 通道 = 9 次全文扫描。改成按优先级
    // (规范键 > 靠后的 alias > 靠前的 alias) 逐通道命中即停，语义完全一致。
    template <class... Aliases>
    void Rgb(std::array<float, 3>& value,
             const char* key,
             std::array<float, 3> PlayerCheats::* fallback,
             Aliases... aliases) const {
        const std::string path = Path(key);
        const std::array<const char*, sizeof...(Aliases) + 1> prefixes{
            {path.c_str(), aliases...}};
        // aliases 里靠后的优先级更高：翻转成 {canonical, aliasN, ..., alias1}。
        std::array<const char*, sizeof...(Aliases) + 1> ordered{};
        ordered[0] = prefixes[0];
        for (size_t i = 1; i < prefixes.size(); ++i) {
            ordered[i] = prefixes[prefixes.size() - i];
        }
        value = ReadRgbConfigFirstOf(json, player.*fallback, ordered.data(), ordered.size());
    }

    template <class... Aliases>
    void BoxStyle(EBoxStyle& value, const char* key, Aliases... aliases) const {
        std::string loaded;
        if (ReadFirst(loaded, key, ReadStringConfigOpt, aliases...)) {
            value = ReadBoxStyleValue(loaded, value);
        }
    }

    template <class T, class... Metadata>
    void Deferred(T&, const char*, Metadata...) const {
    }
};

// 手感参数护栏:部分正值字段读到 0/负值视为未设置,回落 fallback。
// AimSpeed 出厂 40 为合法默认;仅 0/负/NaN 才回落,不得把用户显式 1.0 抬走。
float ReadPositiveFloatConfigAny(const std::string& json,
                                 std::initializer_list<std::string> keys,
                                 float fallback,
                                 float lo,
                                 float hi) {
    const float value = ReadFloatConfigAny(json, keys, fallback);
    if (!(value > 0.001f)) {
        return fallback;
    }
    return ClampConfig(value, lo, hi);
}

// Zenith AimSpeed: UI 1~200 step0.1;算法 floor 0.1。仅 0/负/NaN 回落默认。
float SanitizeAimSpeedConfig(float value, float fallback) {
    if (!(value > 0.001f) || !std::isfinite(value)) {
        return fallback;
    }
    return ClampConfig(value, 0.1f, 200.0f);
}

// Zenith GyroSensitivity: UI 10~400;滑条后若 <=9 强制写回 10。
int SanitizeGyroSensitivityConfig(int value, int fallback) {
    if (value < 1) {
        return fallback;
    }
    if (value < 10) {
        return 10;
    }
    return ClampConfig(value, 10, 400);
}

void ReadTriggerConfig(const std::string& json, const std::string& prefix, TriggerCheats& trigger) {
    trigger.enabled = ReadBoolConfigAny(json, {prefix + ".enabled", prefix + ".Enabled"}, trigger.enabled);
    trigger.auto_trigger = ReadBoolConfigAny(json, {prefix + ".autoTrigger", prefix + ".AutoTrigger"}, trigger.auto_trigger);
    trigger.magnetic_trigger = ReadBoolConfigAny(json, {prefix + ".magneticTrigger", prefix + ".MagneticTrigger"}, trigger.magnetic_trigger);
    trigger.release_to_fire = ReadBoolConfigAny(json, {prefix + ".releaseToFire", prefix + ".ReleaseToFire"}, trigger.release_to_fire);
    trigger.stop_trigger = ReadBoolConfigAny(json, {prefix + ".stopTrigger", prefix + ".StopTrigger"}, trigger.stop_trigger);
    trigger.no_spread_trigger = ReadBoolConfigAny(json, {prefix + ".noSpreadTrigger", prefix + ".NoSpreadTrigger"}, trigger.no_spread_trigger);
    trigger.head_trigger = ReadBoolConfigAny(json, {prefix + ".headTrigger", prefix + ".HeadTrigger"}, trigger.head_trigger);
    trigger.click_mode = ReadClampedIntConfigAny(json, {prefix + ".clickMode", prefix + ".TriggerClickMode", prefix + ".trigger_click_mode"}, trigger.click_mode, 0, 2);
    trigger.trigger_radius_percent = ReadClampedFloatConfigAny(json, {prefix + ".hitRadius", prefix + ".TriggerRadius"}, trigger.trigger_radius_percent, 1.0f, 100.0f);
    trigger.head_radius_px = ReadClampedFloatConfigAny(json, {prefix + ".headRadius", prefix + ".HeadTriggerRadius"}, trigger.head_radius_px, 1.0f, 500.0f);
    trigger.trigger_delay_ms = static_cast<uint32_t>(ReadClampedIntConfigAny(json, {prefix + ".delayMs", prefix + ".TriggerDelay"}, static_cast<int>(trigger.trigger_delay_ms), 0, 5000));
    trigger.fire_time_ms = static_cast<uint32_t>(ReadClampedIntConfigAny(json, {prefix + ".fireTimeMs", prefix + ".FireDuration"}, static_cast<int>(trigger.fire_time_ms), 1, 5000));
    trigger.fire_interval_ms = static_cast<uint32_t>(ReadClampedIntConfigAny(json, {prefix + ".fireIntervalMs", prefix + ".FireInterval"}, static_cast<int>(trigger.fire_interval_ms), 1, 5000));
    trigger.trigger_bone = ReadAimBoneConfigAny(
        json,
        {prefix + ".aimBone", prefix + ".AimBone", prefix + ".triggerBone", prefix + ".TriggerBone"},
        trigger.trigger_bone);
    trigger.trigger_parts = ReadClampedIntConfigAny(json, {prefix + ".triggerParts", prefix + ".TriggerParts"}, trigger.trigger_parts, 0, 15);
    int legacy_parts = 0;
    if (ReadIntConfigOpt(json, (prefix + ".triggerParts").c_str(), legacy_parts) ||
        ReadIntConfigOpt(json, (prefix + ".TriggerParts").c_str(), legacy_parts)) trigger.bone_mask = -1;
    trigger.bone_mask = ReadClampedIntConfigAny(json, {prefix + ".boneMask"}, trigger.bone_mask, -1, 0x7fff);
}

void ReadAimConfig(const std::string& json, const std::string& prefix, AimWeaponCheats& aim) {
    aim.enabled = ReadBoolConfigAny(json, {prefix + ".enabled", prefix + ".Enabled"}, aim.enabled);
    aim.range = ReadPositiveFloatConfigAny(json, {prefix + ".range", prefix + ".AimRadius"}, aim.range, 10.0f, 320.0f);
    aim.max_aim_distance = ReadPositiveFloatConfigAny(json, {prefix + ".maxDistance", prefix + ".MaxAimDistance"}, aim.max_aim_distance, 1.0f, 500.0f);
    aim.aim_destroyable_props = ReadBoolConfigAny(json, {prefix + ".aimDestroyableProps", prefix + ".AimDestroyableProp"}, aim.aim_destroyable_props);
    const bool legacy_aim_ball = ReadBoolConfigAny(json, {prefix + ".aimBall", prefix + ".AimBall"}, false);
    aim.aim_iso_ball = ReadBoolConfigAny(json, {prefix + ".aimIsoBall", prefix + ".AimIsoBall"}, legacy_aim_ball || aim.aim_iso_ball);
    aim.aim_ultimate_item = ReadBoolConfigAny(json,
        {prefix + ".aimUltimateItem", prefix + ".AimUltimateItem"}, aim.aim_ultimate_item);
    aim.aim_bone = ReadAimBoneConfigAny(
        json,
        {prefix + ".aimBone", prefix + ".AimBone", prefix + ".AimPos"},
        aim.aim_bone);
    ReadAimPartsConfig(json, prefix, aim);
    {
        // AimSpeed 出厂 40。仅 0/负回落;legacy strength*response
        // 仅在明确调过(fold 明显偏离 1 与旧默认 1.204)时折叠进 aim_speed。
        const float raw_speed = ReadFloatConfigAny(
            json,
            {prefix + ".aimSpeed", prefix + ".AimSpeed"},
            aim.aim_speed);
        float migrated = SanitizeAimSpeedConfig(raw_speed, aim.aim_speed);
        const bool has_legacy_strength =
            ReadFloatConfig(json, (prefix + ".strength").c_str(), -1.0f) >= 0.0f;
        const bool has_legacy_response =
            ReadFloatConfig(json, (prefix + ".response").c_str(), -1.0f) >= 0.0f;
        if (has_legacy_strength || has_legacy_response) {
            const float legacy_strength = ClampConfig(
                ReadFloatConfig(json, (prefix + ".strength").c_str(), 1.0f), 0.10f, 8.0f);
            const float legacy_response = ClampConfig(
                ReadFloatConfig(json, (prefix + ".response").c_str(), 1.0f), 0.10f, 2.50f);
            const float legacy_fold = legacy_strength * legacy_response;
            if (legacy_fold > 0.001f && legacy_fold <= 8.0f &&
                std::fabs(legacy_fold - 1.0f) > 0.001f &&
                std::fabs(legacy_fold - 1.204f) > 0.001f) {
                migrated = ClampConfig(migrated * legacy_fold, 0.1f, 200.0f);
            }
        }
        aim.aim_speed = SanitizeAimSpeedConfig(migrated, aim.aim_speed);
    }
    // 对方 UI 腰射/开镜 0~500;0 在运行时 cap 会 floor 到 0.1。
    aim.hip_radius = ReadClampedFloatConfigAny(
        json, {prefix + ".hipRadius", prefix + ".HipRadius"}, aim.hip_radius, 0.0f, 500.0f);
    aim.scope_radius = ReadClampedFloatConfigAny(
        json, {prefix + ".scopeRadius", prefix + ".ScopeRadius"}, aim.scope_radius, 0.0f, 500.0f);
    // 霰弹枪专属距离门 UI 0~30m;0=不启用该门。
    aim.shotgun_max_dist = ReadClampedFloatConfigAny(
        json,
        {prefix + ".shotgunMaxDist", prefix + ".ShotgunMaxDist"},
        aim.shotgun_max_dist,
        0.0f,
        30.0f);
    aim.shotgun_full_circle = ReadBoolConfigAny(
        json,
        {prefix + ".shotgunFullCircle", prefix + ".ShotgunFullCircle"},
        aim.shotgun_full_circle);
    aim.aim_target_priority = ReadClampedIntConfigAny(
        json,
        {prefix + ".aimTargetPriority", prefix + ".AimTargetPriority"},
        aim.aim_target_priority,
        0,
        1);
    // 对方 Predict UI 0~3;0=不预判。
    aim.predict = ReadClampedFloatConfigAny(
        json, {prefix + ".predict", prefix + ".Predict"}, aim.predict, 0.0f, 3.0f);
    // 对方 SwitchDelay UI 0~1000ms。
    aim.switch_delay_ms = ReadClampedFloatConfigAny(
        json,
        {prefix + ".switchDelay", prefix + ".SwitchDelay"},
        aim.switch_delay_ms,
        0.0f,
        1000.0f);
    aim.target_dropout_grace_ms = ReadClampedFloatConfigAny(
        json,
        {prefix + ".targetDropoutGrace", prefix + ".TargetDropoutGrace"},
        aim.target_dropout_grace_ms,
        0.0f,
        500.0f);
    aim.box_aim = ReadBoolConfigAny(
        json, {prefix + ".boxAim", prefix + ".BoxAim"}, aim.box_aim);
    aim.cover_no_aim = ReadBoolConfigAny(json,
        {prefix + ".coverNoAim", prefix + ".CoverNoAim"}, aim.cover_no_aim);
    aim.aim_trigger = ReadAimTriggerConfig(json, prefix, aim.aim_trigger);
    aim.show_aim_circle = ReadBoolConfigAny(json,
        {prefix + ".showAimCircle", prefix + ".ShowAimCircle"}, aim.show_aim_circle);
    aim.stop_aim         = ReadBoolConfigAny(json, {prefix + ".stopAim", prefix + ".StopAim"}, aim.stop_aim);
    aim.draw_reticle     = ReadBoolConfigAny(json, {prefix + ".reticle", prefix + ".Reticle"}, aim.draw_reticle);
    aim.draw_crosshair   = ReadBoolConfigAny(json, {prefix + ".crosshair", prefix + ".Crosshair"}, aim.draw_crosshair);
    aim.draw_reticleline = ReadBoolConfigAny(json, {prefix + ".reticleline", prefix + ".Reticleline"}, aim.draw_reticleline);
    // 响应曲线：老配置里没有则整段用默认(线性 y=x + enabled=false)。
    ReadResponseCurveConfig(json, prefix + ".responseCurve", aim.response_curve);
}

void ReadRecoilGroupConfig(const std::string& json, const std::string& prefix, RecoilWeaponCheats& recoil) {
    recoil.enabled = ReadBoolConfigAny(json, {prefix + ".enabled", prefix + ".RecoilEnabled"}, recoil.enabled);
    // 上限 30 与 control_runtime.cpp 的 kRecoilStrengthMax 对齐(6=1.0× 中性档)。
    recoil.strength = ReadClampedFloatConfigAny(json, {prefix + ".strength", prefix + ".RecoilStrength"}, recoil.strength, 0.0f, 30.0f);
    recoil.delay_ms = ReadClampedFloatConfigAny(json, {prefix + ".delayMs", prefix + ".RecoilDelay"}, recoil.delay_ms, 0.0f, 500.0f);
}

constexpr bool kTitanPhysxBridgeLinked = true;

} // namespace

const char* DefaultRuntimeConfigPath() {
    return kDefaultConfigPath;
}

const char* TitanRootPath() {
    return kTitanRootPath;
}

namespace {

bool PathExists(const char* path) {
    struct stat st {};
    return path && path[0] && ::stat(path, &st) == 0;
}

bool EnsureDirectoryTree(const char* path) {
    if (!path || !path[0]) {
        return false;
    }
    std::string dir(path);
    if (dir.back() == '/') {
        dir.pop_back();
    }
    size_t cursor = 1;
    bool ok = true;
    while (cursor <= dir.size()) {
        if (cursor == dir.size() || dir[cursor] == '/') {
            const std::string partial = dir.substr(0, cursor);
            if (!partial.empty() && ::mkdir(partial.c_str(), 0755) != 0 &&
                errno != EEXIST) {
                __android_log_print(ANDROID_LOG_WARN, "TitanConfig",
                                    "mkdir %s failed errno=%d", partial.c_str(), errno);
                ok = false;
            }
        }
        if (cursor == dir.size()) {
            break;
        }
        ++cursor;
    }
    return ok;
}

// 把旧品牌落点的单个文件搬到新目录。新文件已存在时保持不动（新配置优先）。
// 只复制不删除：旧目录留着，万一回滚到老版本用户配置仍在。
void MigrateLegacyFile(const std::string& legacy_path, const std::string& new_path) {
    if (PathExists(new_path.c_str()) || !PathExists(legacy_path.c_str())) {
        return;
    }
    std::string body;
    if (!LoadTextFile(legacy_path.c_str(), body) || body.empty()) {
        return;
    }
    EnsureParentDirectoryExists(new_path.c_str());
    FILE* f = std::fopen(new_path.c_str(), "wb");
    if (!f) {
        __android_log_print(ANDROID_LOG_WARN, "TitanConfig",
                            "migrate %s -> %s failed errno=%d",
                            legacy_path.c_str(), new_path.c_str(), errno);
        return;
    }
    std::fwrite(body.data(), 1, body.size(), f);
    std::fclose(f);
    ::chmod(new_path.c_str(), 0644);
    __android_log_print(ANDROID_LOG_INFO, "TitanConfig",
                        "migrated legacy config %s -> %s",
                        legacy_path.c_str(), new_path.c_str());
}

// 品牌改名一次性迁移：/data/adb/Titan/* -> /data/adb/WBC/*。
// 新目录已有同名文件即跳过，所以重复调用是幂等的。
void MigrateLegacyBrandRoot() {
    static constexpr const char* kMigratedRelPaths[] = {
        "CFG.json",
        "prefs.json",
        "loader_identity.json",
        "loader_identity_avatar.png",
        "helper/helper.json",
    };
    const auto migrateRoot = [&](const char* root, const char* config) {
        if (!PathExists(root)) return;
        MigrateLegacyFile(config, kDefaultConfigPath);
        MigrateLegacyFile(std::string(config) + ".bak",
                          std::string(kDefaultConfigPath) + ".bak");
        for (const char* rel : kMigratedRelPaths) {
            MigrateLegacyFile(std::string(root) + "/" + rel,
                              std::string(kTitanRootPath) + "/" + rel);
        }
    };
    migrateRoot(kLegacyRootPath, kLegacyConfigPath);
}

bool WriteDefaultFileIfMissing(const char* path, const char* body) {
    if (PathExists(path)) {
        return true;
    }
    EnsureParentDirectoryExists(path);
    FILE* f = std::fopen(path, "wb");
    if (!f) {
        __android_log_print(ANDROID_LOG_WARN, "TitanConfig",
                            "create %s failed errno=%d", path, errno);
        return false;
    }
    std::fputs(body ? body : "", f);
    std::fclose(f);
    ::chmod(path, 0644);
    return true;
}

} // namespace

EInputChannelMode NormalizeInputChannelForRole(EInputChannelMode mode,
                                               EChannelRole role,
                                               titan::driver::KernelDriverKind kind) {
    return SoftRemapInputChannel(mode, role, kind);
}

EInputChannelMode NormalizeInputChannelForRole(EInputChannelMode mode, EChannelRole role) {
    return NormalizeInputChannelForRole(
        mode, role, titan::driver::GetKernelDriverConfig().kind);
}

EInputChannelMode NormalizeAimInputChannel(EInputChannelMode mode) {
    return NormalizeInputChannelForRole(mode, EChannelRole::Aim);
}

EInputChannelMode NormalizeRecoilInputChannel(EInputChannelMode mode) {
    return NormalizeInputChannelForRole(mode, EChannelRole::Recoil);
}

EInputChannelMode NormalizeTriggerInputChannel(EInputChannelMode mode) {
    return NormalizeInputChannelForRole(mode, EChannelRole::Trigger);
}

bool EnsureTitanResourceContract() {
    bool ok = true;
    ok = EnsureDirectoryTree(kTitanRootPath) && ok;
    ok = EnsureDirectoryTree("/data/adb/WBC/skin") && ok;
    // One canonical root configuration. UI, helper and identity sections are
    // optional and are updated in-place by their respective owners.
    ok = WriteDefaultFileIfMissing(
             "/data/adb/WBC/wbc_config.json",
             "{\n"
             "  \"schemaVersion\": 4,\n"
             "  \"source\": \"WBC\",\n"
             "  \"native\": { \"resourceContract\": 1 },\n"
             "  \"ui\": { \"schemaVersion\": 1, \"DpiMult\": 1.0, \"menuScale\": 100.0, \"LastModule\": 0, \"LastPage\": 0, \"AutoSave\": true, \"SidePanelOpen\": false },\n"
             "  \"helpers\": [],\n"
             "  \"identity\": { \"schemaVersion\": 1, \"name\": \"WBC\", \"selected_source_path\": \"\" }\n"
             "}\n") && ok;
    const char* obsolete[] = {
        "/data/adb/WBC/CFG.json", "/data/adb/WBC/prefs.json",
        "/data/adb/WBC/helper/helper.json", "/data/adb/WBC/loader_identity.json",
        "/data/adb/WBC/loader_identity_avatar.png",
        "/data/adb/Titan/titan_config.json", "/data/adb/Titan/CFG.json",
        "/data/adb/Titan/prefs.json", "/data/adb/Titan/helper/helper.json",
        "/data/adb/Titan/loader_identity.json", "/data/adb/Titan/loader_identity_avatar.png",
    };
    for (const char* path : obsolete) std::remove(path);
    rmdir("/data/adb/Titan/helper");
    rmdir("/data/adb/Titan");
    if (!ok) {
        __android_log_print(ANDROID_LOG_WARN,
                            "TitanConfig",
                            "resource contract partial root=%s",
                            kTitanRootPath);
    }
    return ok;
}

TitanRuntimeConfig LoadRuntimeConfig() {
    TitanRuntimeConfig cfg{};

    std::string json;
    const std::string backup_path = std::string(kDefaultConfigPath) + ".bak";
    bool loaded_from_backup = false;
    if (!LoadTextFile(kDefaultConfigPath, json) ||
        json.empty() || !IsCompleteJsonObject(json)) {
        json.clear();
        if (LoadTextFile(backup_path.c_str(), json) &&
            !json.empty() && IsCompleteJsonObject(json)) {
            loaded_from_backup = true;
        }
    }
    if (json.empty() || !IsCompleteJsonObject(json)) {
        __android_log_print(ANDROID_LOG_WARN,
                            "TitanConfig",
                            "live and backup config are unavailable or malformed");
        return cfg;
    }
    if (loaded_from_backup) {
        __android_log_print(ANDROID_LOG_WARN,
                            "TitanConfig",
                            "live config unavailable or malformed; loaded backup %s",
                            backup_path.c_str());
    }
    const std::string model = ReadStringConfigAny(json, {"native.model", "model"}, "enabled");
    cfg.esp_enabled = ReadBoolConfig(
        json,
        "native.misc.enableEsp",
        IsEnabledValue(model));
    const std::string move_marker = "__missing__";
    std::string aim_move = NormalizeModeValue(
        ReadStringConfigAny(json, {"native.touch.aimMove", "aimMove"}, move_marker.c_str()));
    std::string recoil_move = NormalizeModeValue(
        ReadStringConfigAny(json, {"native.touch.recoilMove", "recoilMove"}, move_marker.c_str()));
    const std::string tap_mode = NormalizeModeValue(
        ReadStringConfigAny(json, {"native.touch.tapMode", "tapMode"}, move_marker.c_str()));
    const bool has_move_config =
        aim_move != move_marker ||
        recoil_move != move_marker ||
        tap_mode != move_marker;
    std::string resolved_tap_mode = tap_mode;
    if (!has_move_config || aim_move == move_marker) {
        aim_move = LegacyAimMoveMode(json);
    }
    aim_move = NormalizeAimMoveConfigValue(aim_move);
    if (recoil_move == move_marker) {
        recoil_move = "auto";
    }
    if (!has_move_config || resolved_tap_mode == move_marker) {
        resolved_tap_mode = LegacyTapMoveMode(json);
    }
    cfg.aim_move_mode = aim_move;
    cfg.recoil_move_mode = recoil_move;
    cfg.tap_mode = resolved_tap_mode;

    cfg.aim_enabled = IsEnabledValue(model) && IsMoveEnabled(aim_move);
    if (has_move_config) {
        cfg.kernel_touch_enabled =
            IsTouchMove(cfg.aim_move_mode) ||
            IsTouchMove(cfg.recoil_move_mode) ||
            IsTouchMove(cfg.tap_mode);
        cfg.kernel_gyro_enabled =
            IsGyroMove(cfg.aim_move_mode) ||
            IsGyroMove(cfg.recoil_move_mode) ||
            IsGyroMove(cfg.tap_mode);
    } else {
        cfg.kernel_touch_enabled =
            IsTouchMove(cfg.aim_move_mode) ||
            IsTouchMove(cfg.recoil_move_mode) ||
            IsTouchMove(cfg.tap_mode) ||
            ReadBoolConfig(json, "native.driver.enableTouch", false);
        cfg.kernel_gyro_enabled =
            IsGyroMove(cfg.aim_move_mode) ||
            IsGyroMove(cfg.recoil_move_mode) ||
            IsGyroMove(cfg.tap_mode) ||
            ReadBoolConfig(json, "native.driver.enableGyro", true);
    }
    cfg.cover_color_enabled = ReadBoolConfigAny(json, {"native.coverColor", "coverColor"}, IsEnabledValue(model));
    // 搬到最后再 move：整份配置 JSON 有几十 KB，以前在函数中段做的是一次全量
    // 拷贝，而 json 本身在 return 后就没人要了。上面所有读取都还在用 json，
    // 所以只能放这里。前面的畸形/缺失分支照旧留 raw_json 为空。
    cfg.raw_json = std::move(json);
    return cfg;
}

void ApplyRuntimeConfig(const TitanRuntimeConfig& runtime, CheatConfig& out) {
    const std::string& json = runtime.raw_json;

    out.misc.enable_esp = runtime.esp_enabled;
    out.input.aim = NormalizeAimInputChannel(
        ReadInputChannelModeValue(runtime.aim_move_mode, out.input.aim));
    out.input.recoil = NormalizeRecoilInputChannel(
        ReadInputChannelModeValue(runtime.recoil_move_mode, out.input.recoil));
    out.input.trigger = NormalizeTriggerInputChannel(
        ReadInputChannelModeValue(runtime.tap_mode, out.input.trigger));

    out.player.draw_box = runtime.draw_box;
    out.player.draw_bone = runtime.draw_bone;
    out.player.draw_blood = runtime.draw_health;
    out.player.draw_armor = runtime.draw_armor;
    out.player.draw_ammo = runtime.draw_ammo;
    out.player.draw_head_icon = runtime.draw_head_icon;
    out.player.draw_weapon_icon = runtime.draw_weapon_icon;
    out.player.draw_weapon_text = runtime.draw_weapon_text;
    out.player.draw_player_name = runtime.draw_player_name;
    out.player.draw_ai_label = runtime.draw_ai_label;
    out.player.draw_distance = runtime.draw_distance;
    out.player.cover_color_enabled = runtime.cover_color_enabled;
    // PhysX is now the single cover engine. Local WBCMAP/PXSC data is only an
    // acceleration source; a missing/rejected file falls back inside the
    // bridge to live DynamicRigid + HeightField + range extraction.
    const bool physx_available = kTitanPhysxBridgeLinked;
    out.player.cover_render_mode = physx_available ? ECoverRenderMode::Physx : ECoverRenderMode::Offset;
    out.physx.enabled = physx_available;
    out.physx.use_line_of_sight = physx_available;
    out.physx.debug_hint = ReadBoolConfig(json, "native.physx.debugHint", out.physx.debug_hint);
    out.physx.refresh_interval_ms = ClampConfig(
        ReadIntConfig(
            json,
            "native.physx.refreshIntervalMs",
            out.physx.refresh_interval_ms),
        kPhysxRefreshIntervalMinMs,
        kPhysxRefreshIntervalMaxMs);
    out.physx.draw_debug_mesh = ReadBoolConfigAny(
        json,
        {"native.physx.drawDebugMesh", "physx.drawDebugMesh"},
        out.physx.draw_debug_mesh);
    out.physx.debug_mesh_radius_cm = ClampConfig(
        ReadFloatConfig(json, "native.physx.debugMeshRadiusCm", out.physx.debug_mesh_radius_cm),
        500.f, 30000.f);
    // 动态遮挡层挂在 physx_trace_scene 之后, PhysX 没起来就无从谈起。
    out.physx.dynamic_smoke =
        physx_available &&
        ReadBoolConfigAny(
            json,
            {"native.physx.dynamicSmoke", "physx.dynamicSmoke"},
            out.physx.dynamic_smoke);
    static bool s_logged_physx_fallback = false;
    if (!kTitanPhysxBridgeLinked && !s_logged_physx_fallback) {
        s_logged_physx_fallback = true;
        __android_log_print(ANDROID_LOG_WARN,
                            "TitanCODV",
                            "PhysX cover requested, but Titan PhysX bridge is not linked; cover rendering falls back to offset RecentlyRendered");
    }

    out.world.draw_material = false;
    out.world.draw_spike = false;
    if (json.empty()) {
        out.world.draw_spike_drop = false;
        out.world.draw_spike_status = false;
        out.world.draw_throwable_projectile = false;
        out.world.draw_hack_pc = false;
        out.world.draw_code_door = false;
        out.skill.destroyable = false;
        out.skill.flash = false;
        out.skill.damage = false;
        out.skill.utility = false;
        out.skill.smoke = false;
        out.skill.iso_ball = false;
        out.skill.exp_ball = false;
        out.skill.pickup_weapon = false;
        out.anti_flash.enabled = false;
    }

    // 陀螺/触摸使能派生(单一真源,见 DeriveChannelEnablement)。此处基于 JSON 前的默认
    // input.*,供下面 json.empty() 早返回路径使用;读完 JSON 后会再调一次刷新。
    DeriveChannelEnablement(runtime, out);
    if (json.empty()) {
        return;
    }

    int visual_schema = 0;
    ReadIntConfigOpt(json, "native.visual.schema", visual_schema);

    schema::VisitPlayerConfigFields(out.player, PlayerFieldReadVisitor{json, out.player});

    int legacy_bar_position = 0;
    const bool has_legacy_bar_position =
        ReadIntConfigOpt(json, "native.visual.barPosition", legacy_bar_position) ||
        ReadIntConfigOpt(json, "BarPosition", legacy_bar_position);
    if (has_legacy_bar_position) {
        out.player.bar_position = std::clamp(legacy_bar_position, 0, 3);
    } else {
        out.player.bar_position = 0;
    }

    const bool migrate_legacy_visual_defaults =
        visual_schema < 3 &&
        (!has_legacy_bar_position || out.player.bar_position == 0) &&
        out.player.box_style == EBoxStyle::Full &&
        out.player.bone_head_solid &&
        out.player.bone_thickness >= 1.99f &&
        out.player.bone_thickness <= 2.01f;
    if (migrate_legacy_visual_defaults) {
        out.player.box_style = EBoxStyle::Corner;
        out.player.bone_head_solid = false;
        out.player.bone_point_show = false;
        out.player.bone_thickness = 1.5f;
    }

    int health_bar_position = 0;
    const bool has_health_bar_position =
        ReadIntConfigOpt(json, "native.visual.healthBarPosition", health_bar_position) ||
        ReadIntConfigOpt(json, "native.visual.HealthBarPosition", health_bar_position) ||
        ReadIntConfigOpt(json, "HealthBarPosition", health_bar_position);
    if (has_health_bar_position) {
        out.player.health_bar_position = std::clamp(health_bar_position, 0, 3);
    } else if (has_legacy_bar_position) {
        out.player.health_bar_position = out.player.bar_position;
    } else {
        out.player.health_bar_position = 0;
    }

    int armor_bar_position = 2;
    const bool has_armor_bar_position =
        ReadIntConfigOpt(json, "native.visual.armorBarPosition", armor_bar_position) ||
        ReadIntConfigOpt(json, "native.visual.ArmorBarPosition", armor_bar_position) ||
        ReadIntConfigOpt(json, "ArmorBarPosition", armor_bar_position);
    if (has_armor_bar_position) {
        out.player.armor_bar_position = std::clamp(armor_bar_position, 0, 3);
    } else if (has_legacy_bar_position) {
        out.player.armor_bar_position = migrate_legacy_visual_defaults ? 2 : out.player.bar_position;
    } else {
        out.player.armor_bar_position = 2;
    }
    if (migrate_legacy_visual_defaults) {
        out.player.health_bar_position = 0;
        out.player.armor_bar_position = 2;
    }
    if (migrate_legacy_visual_defaults &&
        out.player.health_bar_thickness >= 5.99f && out.player.health_bar_thickness <= 6.01f &&
        out.player.armor_bar_thickness >= 3.99f && out.player.armor_bar_thickness <= 4.01f) {
        out.player.health_bar_thickness = 5.0f;
        out.player.armor_bar_thickness = 5.0f;
    }

    auto color_near = [](const std::array<float, 3>& color, float r, float g, float b) {
        constexpr float kEpsilon = 0.025f;
        return std::abs(color[0] - r) <= kEpsilon &&
               std::abs(color[1] - g) <= kEpsilon &&
               std::abs(color[2] - b) <= kEpsilon;
    };
    const bool legacy_visible_palette =
        color_near(out.player.box_color, 0.980f, 0.220f, 0.360f) &&
        color_near(out.player.bone_color, 0.980f, 0.220f, 0.360f);
    const bool legacy_cover_palette =
        color_near(out.player.cover_box_color, 1.000f, 0.588f, 0.157f) &&
        color_near(out.player.cover_bone_color, 1.000f, 0.471f, 0.157f);
    if (visual_schema < 3 && (legacy_visible_palette || legacy_cover_palette)) {
        const PlayerCheats defaults{};
        out.player.box_color = defaults.box_color;
        out.player.bone_color = defaults.bone_color;
        out.player.snap_line_color = defaults.snap_line_color;
        out.player.health_color = defaults.health_color;
        out.player.armor_color = defaults.armor_color;
        out.player.name_color = defaults.name_color;
        out.player.ai_color = defaults.ai_color;
        out.player.weapon_color = defaults.weapon_color;
        out.player.distance_color = defaults.distance_color;
        out.player.cover_box_color = defaults.cover_box_color;
        out.player.cover_bone_color = defaults.cover_bone_color;
        out.player.cover_snap_line_color = defaults.cover_snap_line_color;
        out.player.cover_health_color = defaults.cover_health_color;
        out.player.cover_armor_color = defaults.cover_armor_color;
        out.player.cover_info_color = defaults.cover_info_color;
    }

    out.world.draw_spike = ReadBoolConfigAny(json, {"native.world.spike", "native.world.container"}, out.world.draw_spike);
    out.world.draw_spike_drop = ReadBoolConfig(json, "native.world.spikeDrop", out.world.draw_spike_drop);
    out.world.draw_spike_status = ReadBoolConfig(json, "native.world.spikeStatus", out.world.draw_spike_status);
    out.world.draw_spike_countdown = ReadBoolConfig(json, "native.world.spikeCountdown", out.world.draw_spike_countdown);
    out.world.spike_icon = ReadBoolConfig(json, "native.world.spikeIcon", out.world.spike_icon);
    out.world.spike_distance = ReadBoolConfig(json, "native.world.spikeDistance", out.world.spike_distance);
    out.world.spike_size = ReadClampedFloatConfigAny(json, {"native.world.spikeSize"}, out.world.spike_size, 8.f, 60.f);
    out.world.spike_panel_scale = ReadClampedFloatConfigAny(json, {"native.world.spikePanelScale"}, out.world.spike_panel_scale, .85f, 1.35f);
    out.world.spike_panel_x = ReadClampedFloatConfigAny(json, {"native.world.spikePanelX"}, out.world.spike_panel_x, -1.f, 16384.f);
    out.world.spike_panel_y = ReadClampedFloatConfigAny(json, {"native.world.spikePanelY"}, out.world.spike_panel_y, -1.f, 16384.f);
    out.world.draw_throwable_projectile = ReadBoolConfig(json, "native.world.throwableProjectile", out.world.draw_throwable_projectile);
    out.world.draw_hack_pc = ReadBoolConfig(json, "native.world.hackPc", out.world.draw_hack_pc);
    out.world.draw_code_door = ReadBoolConfig(json, "native.world.codeDoor", out.world.draw_code_door);

    out.skill.destroyable = ReadBoolConfig(json, "native.skill.destroyable", out.skill.destroyable);
    out.skill.flash = ReadBoolConfig(json, "native.skill.flash", out.skill.flash);
    out.skill.damage = ReadBoolConfig(json, "native.skill.damage", out.skill.damage);
    out.skill.utility = ReadBoolConfig(json, "native.skill.utility", out.skill.utility);
    out.skill.smoke = ReadBoolConfig(json, "native.skill.smoke", out.skill.smoke);
    out.skill.iso_ball = ReadBoolConfig(json, "native.skill.isoBall", out.skill.iso_ball);
    out.skill.exp_ball = ReadBoolConfig(json, "native.skill.expBall", out.skill.exp_ball);
    out.skill.pickup_weapon = ReadBoolConfig(json, "native.skill.pickupWeapon", out.skill.pickup_weapon);
    out.skill.text_size = ClampConfig(ReadFloatConfig(json, "native.skill.textSize", out.skill.text_size), 8.0f, 32.0f);
    out.skill.destroyable_enemy_color = ReadRgbConfig(json, "native.skill.destroyableEnemyColor", out.skill.destroyable_enemy_color);
    out.skill.destroyable_team_color = ReadRgbConfig(json, "native.skill.destroyableTeamColor", out.skill.destroyable_team_color);
    out.skill.flash_enemy_color = ReadRgbConfig(json, "native.skill.flashEnemyColor", out.skill.flash_enemy_color);
    out.skill.flash_team_color = ReadRgbConfig(json, "native.skill.flashTeamColor", out.skill.flash_team_color);
    out.skill.damage_enemy_color = ReadRgbConfig(json, "native.skill.damageEnemyColor", out.skill.damage_enemy_color);
    out.skill.damage_team_color = ReadRgbConfig(json, "native.skill.damageTeamColor", out.skill.damage_team_color);
    out.skill.utility_enemy_color = ReadRgbConfig(json, "native.skill.utilityEnemyColor", out.skill.utility_enemy_color);
    out.skill.utility_team_color = ReadRgbConfig(json, "native.skill.utilityTeamColor", out.skill.utility_team_color);
    out.skill.smoke_enemy_color = ReadRgbConfig(json, "native.skill.smokeEnemyColor", out.skill.smoke_enemy_color);
    out.skill.smoke_team_color = ReadRgbConfig(json, "native.skill.smokeTeamColor", out.skill.smoke_team_color);
    out.skill.iso_ball_enemy_color = ReadRgbConfig(json, "native.skill.isoBallEnemyColor", out.skill.iso_ball_enemy_color);
    out.skill.iso_ball_team_color = ReadRgbConfig(json, "native.skill.isoBallTeamColor", out.skill.iso_ball_team_color);
    out.skill.exp_ball_enemy_color = ReadRgbConfig(json, "native.skill.expBallEnemyColor", out.skill.exp_ball_enemy_color);
    out.skill.exp_ball_team_color = ReadRgbConfig(json, "native.skill.expBallTeamColor", out.skill.exp_ball_team_color);
    out.skill.pickup_weapon_color = ReadRgbConfig(json, "native.skill.pickupWeaponColor", out.skill.pickup_weapon_color);

    // 背闪(AntiFlash)。键名与悬浮窗 UI 对应, 上下限取自 ZEN 菜单滑条范围
    // (docs/antiflash/03_evidence_menu_ui.md)。timing 允许 0 —— ZEN 用 0 表示
    // 该英雄关闭(滑条显示 OFF), 故走 ClampConfig 而非 ReadPositiveFloat*。
    out.anti_flash.enabled = ReadBoolConfig(json, "native.antiflash.enabled", out.anti_flash.enabled);
    out.anti_flash.skip_team = ReadBoolConfig(json, "native.antiflash.skipTeam", out.anti_flash.skip_team);
    out.anti_flash.angle = ReadPositiveFloatConfigAny(
        json, {"native.antiflash.angle"}, out.anti_flash.angle, 90.0f, 180.0f);
    out.anti_flash.speed = ReadPositiveFloatConfigAny(
        json, {"native.antiflash.speed"}, out.anti_flash.speed, 1.0f, 10.0f);
    out.anti_flash.return_delay = ReadPositiveFloatConfigAny(
        json, {"native.antiflash.returnDelay"}, out.anti_flash.return_delay, 50.0f, 2000.0f);
    out.anti_flash.pitch_random = ClampConfig(
        ReadFloatConfig(json, "native.antiflash.pitchRandom", out.anti_flash.pitch_random), 0.0f, 35.0f);
    out.anti_flash.custom_timing = ReadBoolConfig(json, "native.antiflash.customTiming", out.anti_flash.custom_timing);
    out.anti_flash.phoenix_timing = ClampConfig(
        ReadFloatConfig(json, "native.antiflash.phoenixTiming", out.anti_flash.phoenix_timing), 0.0f, 1500.0f);
    out.anti_flash.breach_timing = ClampConfig(
        ReadFloatConfig(json, "native.antiflash.breachTiming", out.anti_flash.breach_timing), 0.0f, 1500.0f);
    out.anti_flash.yoru_timing = ClampConfig(
        ReadFloatConfig(json, "native.antiflash.yoruTiming", out.anti_flash.yoru_timing), 0.0f, 1500.0f);
    out.anti_flash.kayo_low_timing = ClampConfig(
        ReadFloatConfig(json, "native.antiflash.kayoLowTiming", out.anti_flash.kayo_low_timing), 0.0f, 1500.0f);
    out.anti_flash.kayo_high_timing = ClampConfig(
        ReadFloatConfig(json, "native.antiflash.kayoHighTiming", out.anti_flash.kayo_high_timing), 0.0f, 2500.0f);
    out.anti_flash.kayo_collision_timing = ClampConfig(
        ReadFloatConfig(json, "native.antiflash.kayoCollisionTiming", out.anti_flash.kayo_collision_timing), 0.0f, 1000.0f);
    out.anti_flash.skye_timing = ClampConfig(
        ReadFloatConfig(json, "native.antiflash.skyeTiming", out.anti_flash.skye_timing), 0.0f, 500.0f);
    out.anti_flash.vyse_timing = ClampConfig(
        ReadFloatConfig(json, "native.antiflash.vyseTiming", out.anti_flash.vyse_timing), 0.0f, 1500.0f);

    // native.gyro.enabled 由 DeriveChannelEnablement 单源派生（aim_enabled + kernel_gyro_enabled
    // + InputModeAllowsGyro(input.aim)），下方 Derive 会无条件覆盖，故此处不再读 JSON——
    // 保留会成为误导性死写，诱使后人重引双份派生 desync。
    out.gyro.fire_only_gyro = true;
    out.gyro.range = ClampConfig(ReadFloatConfig(json, "native.gyro.range", out.gyro.range), 10.0f, 240.0f);
    {
        const float raw_gyro_speed = ReadFloatConfigAny(
            json,
            {"native.gyro.aimSpeed", "native.gyro.GyroSpeed", "GyroSpeed"},
            out.gyro.aim_speed);
        float migrated = SanitizeAimSpeedConfig(raw_gyro_speed, out.gyro.aim_speed);
        const bool has_legacy = ReadFloatConfig(json, "native.gyro.strength", -1.0f) >= 0.0f ||
                                ReadFloatConfig(json, "native.gyro.response", -1.0f) >= 0.0f;
        if (has_legacy) {
            const float gs = ClampConfig(ReadFloatConfig(json, "native.gyro.strength", 2.15f), 0.10f, 8.0f);
            const float gr = ClampConfig(ReadFloatConfig(json, "native.gyro.response", 0.56f), 0.10f, 2.50f);
            const float fold = gs * gr;
            // 旧默认 2.15*0.56≈1.204 不覆盖;仅用户显式调过的 fold 才写入。
            if (fold > 0.001f && std::fabs(fold - 1.0f) > 0.001f &&
                std::fabs(fold - 1.204f) > 0.001f) {
                migrated = SanitizeAimSpeedConfig(fold, out.gyro.aim_speed);
            }
        }
        out.gyro.aim_speed = migrated;
    }
    out.gyro.max_aim_distance = ClampConfig(ReadFloatConfig(json, "native.gyro.maxDistance", out.gyro.max_aim_distance), 1.0f, 500.0f);
    out.gyro.gyro_auto_orient = ReadBoolConfig(json, "native.gyro.autoOrient", out.gyro.gyro_auto_orient);
    out.gyro.gyro_orientation = ClampConfig(ReadIntConfig(json, "native.gyro.orientation", out.gyro.gyro_orientation), 0, 3);
    out.gyro.invert_gyro_x = ReadBoolConfigAny(
        json,
        {"native.gyro.flipX", "native.gyro.GyroFlipX", "GyroFlipX"},
        out.gyro.invert_gyro_x);
    out.gyro.invert_gyro_y = ReadBoolConfigAny(
        json,
        {"native.gyro.flipY", "native.gyro.GyroFlipY", "GyroFlipY"},
        out.gyro.invert_gyro_y);
    out.gyro.gyro_swap_xy = ReadBoolConfig(json, "native.gyro.swapXY", out.gyro.gyro_swap_xy);
    out.gyro.aim_bone = ReadAimBoneConfigAny(
        json,
        {"native.gyro.aimBone", "native.gyro.AimBone", "native.gyro.AimPos"},
        out.gyro.aim_bone);

    out.aim_weapon.use_group_config = ReadBoolConfig(json, "native.aim.useWeaponConfig", out.aim_weapon.use_group_config);
    out.aim_weapon.ui_group = ClampConfig(
        ReadIntConfig(json, "native.aim.uiGroup", out.aim_weapon.ui_group),
        0,
        static_cast<int>(kWeaponAimGroupCount - 1));
    // Zenith: GyroSensitivity 10~400(UI 后处理 <=9→10);AimMoveMultiplier 0.5~4。
    out.aim_weapon.gyro_sensitivity = SanitizeGyroSensitivityConfig(
        ReadIntConfigAny(json,
                         {"native.aim.gyroSensitivity", "native.aim.GyroSensitivity", "GyroSensitivity"},
                         out.aim_weapon.gyro_sensitivity),
        out.aim_weapon.gyro_sensitivity);
    out.aim_weapon.global_aim_mult = ReadClampedFloatConfigAny(
        json,
        {"native.aim.globalMult", "native.aim.AimMoveMultiplier", "AimMoveMultiplier"},
        out.aim_weapon.global_aim_mult,
        0.5f,
        4.0f);
    out.show_aim_circle = ReadBoolConfigAny(
        json, {"native.showAimCircle", "showAimCircle"}, out.show_aim_circle);
    out.aim_circle_gun_only = ReadBoolConfigAny(
        json, {"native.aimCircleGunOnly", "aimCircleGunOnly"}, out.aim_circle_gun_only);
    out.show_center_dot = ReadBoolConfigAny(
        json, {"native.showCenterDot", "showCenterDot"}, out.show_center_dot);
    out.show_trigger_circle = ReadBoolConfigAny(
        json, {"native.showTriggerCircle", "showTriggerCircle"}, out.show_trigger_circle);
    for (size_t i = 0; i < kWeaponAimGroupCount; ++i) {
        const auto group = static_cast<EWeaponAimGroup>(i);
        out.aim_weapon.groups[i] = AimWeaponConfigFromGyro(out.gyro);
        if (group == EWeaponAimGroup::Other) {
            // Character ultimates are an opt-in route. ReadAimConfig below can
            // still enable it when the saved "大招" toggle is explicitly on.
            out.aim_weapon.groups[i].enabled = false;
        }
        out.aim_weapon.groups[i].aim_destroyable_props = false;
        out.aim_weapon.groups[i].aim_iso_ball = false;
        out.aim_weapon.groups[i].aim_ultimate_item =
            (group == EWeaponAimGroup::Other);
        // 出厂自瞄方式:只有狙击枪走开镜自瞄(拉栓枪本来就是开镜才开枪),
        // 其余枪组一律开火自瞄。种子放在 ReadAimConfig 之前,存过的值照样覆盖。
        out.aim_weapon.groups[i].aim_trigger = EAimTriggerMode::Force;
        if (group == EWeaponAimGroup::Guardian) {
            ReadAimConfig(json,
                          "native.aim.groups.JusticeGuardian",
                          out.aim_weapon.groups[i]);
        }
        ReadAimConfig(json,
                      std::string("native.aim.groups.") + WeaponAimGroupKey(group),
                      out.aim_weapon.groups[i]);
        if (const char* alias = AimGroupAliasKey(group)) {
            out.aim_weapon.groups[i].enabled =
                ReadBoolConfig(json, alias, out.aim_weapon.groups[i].enabled);
        }
    }
    // NormalizeAimTriggerToFire:老文件里各枪组存的都是"开镜自瞄"(那是旧出厂值),
    // 光改上面的种子对已有配置没有任何效果。这里把 schema<3 的文件归一一次:
    // 非狙击枪的开镜 → 开火,狙击枪不动。写盘时 schemaVersion 会盖成 3(见
    // runtime_config_store.cpp),所以只跑这一次,之后手动选的开镜原样保留。
    if (ReadConfigSchemaVersion(json) < kTitanConfigAimFireDefaultSchema) {
        for (size_t i = 0; i < kWeaponAimGroupCount; ++i) {
            if (static_cast<EWeaponAimGroup>(i) == EWeaponAimGroup::Sniper) continue;
            if (out.aim_weapon.groups[i].aim_trigger == EAimTriggerMode::ScopeOnly) {
                out.aim_weapon.groups[i].aim_trigger = EAimTriggerMode::FireOnly;
            }
        }
    }
    // Product default is now immediate strong lock. Only migrate the two old
    // factory input-gated modes; crouch/combined modes remain deliberate.
    if (ReadConfigSchemaVersion(json) < kTitanConfigAimForceDefaultSchema) {
        for (auto& aim_group : out.aim_weapon.groups) {
            if (aim_group.aim_trigger == EAimTriggerMode::FireOnly ||
                aim_group.aim_trigger == EAimTriggerMode::ScopeOnly) {
                aim_group.aim_trigger = EAimTriggerMode::Force;
            }
        }
    }
    // master-aim-off,或 input.aim==Disabled(→ AimOutputFromInputMode==Off)时,清掉所有组的
    // per-group aim enabled(master-off 短路,保留)。output_channel 字段已删除:陀螺/触摸由
    // cfg.gyro/touch.enabled + 驱动就绪决定(见 aim_gate.cpp ComputeAimGate),对齐 ZEN 无"每组输出通道"。
    const bool aim_globally_off =
        !runtime.aim_enabled ||
        AimOutputFromInputMode(out.input.aim) == EAimOutputChannel::Off;
    if (aim_globally_off) {
        for (auto& aim_group : out.aim_weapon.groups) {
            aim_group.enabled = false;
        }
    }

    out.gyro.recoil_control = ReadBoolConfigAny(
        json,
        {"native.recoil.enabled", "native.recoil.RecoilEnabled", "RecoilEnabled"},
        out.gyro.recoil_control);
    // native.touch.enabled 同理由 DeriveChannelEnablement 单源派生，Derive 会无条件覆盖，
    // 此处不再读 JSON（避免误导性死写重引双份派生 desync）。
    out.touch.show_touch_point = ReadBoolConfig(json, "native.touch.showTouchPoint", out.touch.show_touch_point);
    out.touch.hide_touch_range_circle = ReadBoolConfig(json, "native.touch.hideTouchRangeCircle",
        ReadBoolConfig(json, "hideTouchRangeCircle", out.touch.hide_touch_range_circle));
    out.touch.invert_x = ReadBoolConfig(json, "native.touch.flipX", out.touch.invert_x);
    out.touch.invert_y = ReadBoolConfig(json, "native.touch.flipY", out.touch.invert_y);
    // 嵌套 ReadFloatConfig 的"默认值"是实参，无论外层键命不命中都会先被求值 ——
    // 一次读实际是 3 次全文扫描。*Any 版命中即返回，语义完全一致(靠前的键优先，
    // 解析失败才继续往后)。
    out.touch.touch_x = ReadClampedFloatConfigAny(
        json, {"native.touch.locationX", "native.touch.TouchLocationX", "TouchLocationX"},
        out.touch.touch_x, 0.0f, 5000.0f);
    out.touch.touch_y = ReadClampedFloatConfigAny(
        json, {"native.touch.locationY", "native.touch.TouchLocationY", "TouchLocationY"},
        out.touch.touch_y, 0.0f, 5000.0f);
    out.touch.touch_size = ReadClampedFloatConfigAny(
        json, {"native.touch.touchSize", "native.touch.TouchSize", "TouchSize"},
        out.touch.touch_size, 1.0f, 120.0f);
    out.touch.touch_range = ReadClampedFloatConfigAny(
        json, {"native.touch.aimSize", "native.touch.TouchAimSize", "TouchAimSize"},
        out.touch.touch_range, 20.0f, 1000.0f);
    out.touch.aim_speed = ClampConfig(ReadFloatConfig(json, "native.touch.aimSpeed", out.touch.aim_speed), 0.1f, 100.0f);
    out.touch.fire_only_touch = true;
    out.touch.recoil_control = ReadBoolConfig(json, "native.touch.recoilEnabled", out.touch.recoil_control);
    out.touch.recoil_only = ReadBoolConfig(json, "native.touch.recoilOnly", out.touch.recoil_only);
    out.touch.max_step = ClampConfig(ReadFloatConfig(json, "native.touch.maxStep", out.touch.max_step), 1.0f, 80.0f);
    out.touch.filter_strength = ClampConfig(ReadFloatConfig(json, "native.touch.filter", out.touch.filter_strength), 0.0f, 1.0f);

    // JSON 读完(input.aim/recoil 已从 JSON 覆盖)后重新派生陀螺/触摸使能。单一真源。
    DeriveChannelEnablement(runtime, out);
    out.trigger.auto_trigger = ReadBoolConfigAny(json, {"native.trigger.autoTrigger", "native.trigger.AutoTrigger", "AutoTrigger"}, out.trigger.auto_trigger);
    out.trigger.magnetic_trigger = ReadBoolConfigAny(json, {"native.trigger.magneticTrigger", "native.trigger.MagneticTrigger", "MagneticTrigger"}, out.trigger.magnetic_trigger);
    out.trigger.release_to_fire = ReadBoolConfigAny(json, {"native.trigger.releaseToFire", "native.trigger.ReleaseToFire", "ReleaseToFire"}, out.trigger.release_to_fire);
    out.trigger.stop_trigger = ReadBoolConfigAny(json, {"native.trigger.stopTrigger", "native.trigger.StopTrigger", "StopTrigger"}, out.trigger.stop_trigger);
    out.trigger.head_trigger = ReadBoolConfigAny(json, {"native.trigger.headTrigger", "native.trigger.HeadTrigger", "HeadTrigger"}, out.trigger.head_trigger);
    out.trigger.click_mode = TriggerClickModeFromInputMode(out.input.trigger);
    out.trigger.fire_x = ClampConfig(ReadFloatConfig(json, "native.trigger.fireX", out.trigger.fire_x), 0.0f, 5000.0f);
    out.trigger.fire_y = ClampConfig(ReadFloatConfig(json, "native.trigger.fireY", out.trigger.fire_y), 0.0f, 5000.0f);
    out.trigger.fire_random_radius = ClampConfig(ReadFloatConfig(json, "native.trigger.fireRandomRadius", out.trigger.fire_random_radius), 0.0f, 500.0f);
    out.trigger.trigger_radius_percent = ReadClampedFloatConfigAny(
        json, {"native.trigger.hitRadius", "native.trigger.TriggerRadius", "TriggerRadius"},
        out.trigger.trigger_radius_percent, 1.0f, 100.0f);
    out.trigger.head_radius_px = ReadClampedFloatConfigAny(
        json, {"native.trigger.headRadius", "native.trigger.HeadTriggerRadius", "HeadTriggerRadius"},
        out.trigger.head_radius_px, 1.0f, 500.0f);
    out.trigger.trigger_delay_ms = static_cast<uint32_t>(ReadClampedIntConfigAny(
        json, {"native.trigger.delayMs", "native.trigger.TriggerDelay", "TriggerDelay"},
        static_cast<int>(out.trigger.trigger_delay_ms), 0, 5000));
    out.trigger.fire_time_ms = static_cast<uint32_t>(ReadClampedIntConfigAny(
        json, {"native.trigger.fireTimeMs", "native.trigger.FireDuration", "FireDuration"},
        static_cast<int>(out.trigger.fire_time_ms), 1, 5000));
    out.trigger.fire_interval_ms = static_cast<uint32_t>(ReadClampedIntConfigAny(
        json, {"native.trigger.fireIntervalMs", "native.trigger.FireInterval", "FireInterval"},
        static_cast<int>(out.trigger.fire_interval_ms), 1, 5000));
    out.trigger.trigger_bone = ReadAimBoneConfigAny(
        json,
        {"native.trigger.aimBone", "native.trigger.AimBone", "native.trigger.triggerBone", "native.trigger.TriggerBone"},
        out.trigger.trigger_bone);
    out.trigger.trigger_parts = ReadClampedIntConfigAny(
        json, {"native.trigger.triggerParts", "native.trigger.TriggerParts", "TriggerParts"},
        out.trigger.trigger_parts, 0, 15);
    out.trigger.bone_mask = ReadClampedIntConfigAny(json, {"native.trigger.boneMask"}, -1, -1, 0x7fff);
    out.trigger_weapon.use_group_config = ReadBoolConfig(json, "native.trigger.useWeaponConfig", out.trigger_weapon.use_group_config);
    out.trigger_weapon.ui_group = ClampConfig(
        ReadIntConfig(json, "native.trigger.uiGroup", out.trigger_weapon.ui_group),
        0,
        static_cast<int>(kWeaponAimGroupCount - 1));
    for (size_t i = 0; i < kWeaponAimGroupCount; ++i) {
        const auto group = static_cast<EWeaponAimGroup>(i);
        out.trigger_weapon.groups[i] = out.trigger;
        if (group == EWeaponAimGroup::Guardian) {
            ReadTriggerConfig(json,
                              "native.trigger.groups.JusticeGuardian",
                              out.trigger_weapon.groups[i]);
        }
        ReadTriggerConfig(json,
                          std::string("native.trigger.groups.") + WeaponAimGroupKey(group),
                          out.trigger_weapon.groups[i]);
        if (const char* alias = TriggerGroupAliasKey(group)) {
            ReadTriggerConfig(json, alias, out.trigger_weapon.groups[i]);
            out.trigger_weapon.groups[i].enabled =
                ReadBoolConfig(json, alias, out.trigger_weapon.groups[i].enabled);
        }
        // Canonical selections must survive a retained legacy alias section.
        out.trigger_weapon.groups[i].bone_mask = ReadClampedIntConfigAny(json,
            {std::string("native.trigger.groups.") + WeaponAimGroupKey(group) + ".boneMask"},
            out.trigger_weapon.groups[i].bone_mask, -1, 0x7fff);
    }

    out.recoil_weapon.ui_group = ClampConfig(
        ReadIntConfig(json, "native.recoil.uiGroup", out.recoil_weapon.ui_group),
        0,
        static_cast<int>(kWeaponAimGroupCount - 1));
    for (size_t i = 0; i < kWeaponAimGroupCount; ++i) {
        const auto group = static_cast<EWeaponAimGroup>(i);
        const std::string prefix = std::string("native.recoil.groups.") + WeaponAimGroupKey(group);
        out.recoil_weapon.groups[i] = RecoilWeaponCheats{};
        if (group == EWeaponAimGroup::Guardian) {
            ReadRecoilGroupConfig(json,
                                  "native.recoil.groups.JusticeGuardian",
                                  out.recoil_weapon.groups[i]);
        }
        ReadRecoilGroupConfig(json, prefix, out.recoil_weapon.groups[i]);
    }

    out.misc.show_overlay_minimap = ReadBoolConfig(json, "native.misc.showOverlayMinimap", out.misc.show_overlay_minimap);

    out.radar.enabled = ReadBoolConfig(json, "native.radar.enabled", out.radar.enabled);
    out.radar.send_hz = ClampConfig(
        ReadIntConfig(json, "native.radar.sendHz", out.radar.send_hz),
        titan::radar::kSendHzMin,
        titan::radar::kSendHzMax);
    out.radar.web_fps = ClampConfig(
        ReadIntConfig(json, "native.radar.webFps", out.radar.web_fps),
        titan::radar::kWebFpsMin,
        titan::radar::kWebFpsMax);
    out.radar.radar_x = ClampConfig(
        ReadFloatConfig(json, "native.radar.radarX", out.radar.radar_x),
        titan::radar::kRadarXMin,
        titan::radar::kRadarXMax);
    out.radar.radar_y = ClampConfig(
        ReadFloatConfig(json, "native.radar.radarY", out.radar.radar_y),
        titan::radar::kRadarYMin,
        titan::radar::kRadarYMax);
    out.radar.radar_size = ClampConfig(
        ReadFloatConfig(json, "native.radar.radarSize", out.radar.radar_size),
        titan::radar::kRadarSizeMin,
        titan::radar::kRadarSizeMax);
    out.radar.radar_scale = ClampConfig(
        ReadFloatConfig(json, "native.radar.radarScale", out.radar.radar_scale),
        titan::radar::kRadarScaleMin,
        titan::radar::kRadarScaleMax);
    out.radar.small_map_mode = ReadBoolConfig(
        json, "native.radar.smallMap", out.radar.small_map_mode);
    out.radar.radar_agent_icon = ReadBoolConfig(
        json, "native.radar.radarAgentIcon", out.radar.radar_agent_icon);
    out.radar.radar_icon_size = ClampConfig(
        ReadFloatConfig(json, "native.radar.radarIconSize", out.radar.radar_icon_size),
        titan::radar::kRadarIconSizeMin,
        titan::radar::kRadarIconSizeMax);

    out.misc.fps = ReadClampedIntConfigAny(json, {"native.misc.fps", "FPS"}, out.misc.fps, 1, 240);
    out.misc.sniper_crosshair = ReadBoolConfigAny(json, {"native.misc.sniperCrosshair", "Sniper"}, out.misc.sniper_crosshair);
    out.misc.dynamic_island = ReadBoolConfigAny(json, {"native.misc.dynamicIsland", "DynamicIsland"}, out.misc.dynamic_island);
    out.misc.dynamic_island_offset_y = ReadClampedFloatConfigAny(
        json, {"native.misc.dynamicIslandOffsetY", "DynamicIslandOffsetY"},
        out.misc.dynamic_island_offset_y, -120.0f, 240.0f);
    out.misc.early_warning = ReadBoolConfigAny(json, {"native.misc.earlyWarning", "EarlyWarning"}, out.misc.early_warning);
    int coordinate_decrypt_mode = out.misc.coordinate_decrypt_mode;
    if (!ReadIntConfigOpt(json, "native.misc.coordinateDecryptMode", coordinate_decrypt_mode)) {
        bool coordinate_decrypt_enabled = true;
        if (ReadBoolConfigOpt(json, "native.misc.coordinateDecrypt", coordinate_decrypt_enabled) ||
            ReadBoolConfigOpt(json, "CoordinateDecrypt", coordinate_decrypt_enabled)) {
            coordinate_decrypt_mode = coordinate_decrypt_enabled ? 1 : 0;
        }
    }
    // The old mode 3 was renamed to mode 1. Mode 2 is now a distinct provider.
    if (coordinate_decrypt_mode == 3) coordinate_decrypt_mode = 1;
    out.misc.coordinate_decrypt_mode = ClampConfig(coordinate_decrypt_mode, 0, 2);
    out.misc.coord_range = ReadClampedIntConfigAny(json, {"native.misc.coordRange", "CoordRange"}, out.misc.coord_range, 0, 1);

    auto& sc = out.weapon_sc;
    sc.sc10103 = ReadClampedFloatConfigAny(json, {"native.weaponSc.sc10103", "SC10103"}, sc.sc10103, -2.0f, 2.0f);
    sc.sc10201 = ReadClampedFloatConfigAny(json, {"native.weaponSc.sc10201", "SC10201"}, sc.sc10201, -2.0f, 2.0f);
    sc.sc10202 = ReadClampedFloatConfigAny(json, {"native.weaponSc.sc10202", "SC10202"}, sc.sc10202, -2.0f, 2.0f);
    sc.sc10401 = ReadClampedFloatConfigAny(json, {"native.weaponSc.sc10401", "SC10401"}, sc.sc10401, -2.0f, 2.0f);
    sc.sc10403 = ReadClampedFloatConfigAny(json, {"native.weaponSc.sc10403", "SC10403"}, sc.sc10403, -2.0f, 2.0f);
    sc.sc10404 = ReadClampedFloatConfigAny(json, {"native.weaponSc.sc10404", "SC10404"}, sc.sc10404, -2.0f, 2.0f);
    sc.sc10601 = ReadClampedFloatConfigAny(json, {"native.weaponSc.sc10601", "SC10601"}, sc.sc10601, -2.0f, 2.0f);
    sc.sc10602 = ReadClampedFloatConfigAny(json, {"native.weaponSc.sc10602", "SC10602"}, sc.sc10602, -2.0f, 2.0f);
    sc.sc10105 = ReadClampedFloatConfigAny(json, {"native.weaponSc.sc10105", "SC10105"}, sc.sc10105, -2.0f, 2.0f);
    sc.sc10402 = ReadClampedFloatConfigAny(json, {"native.weaponSc.sc10402", "SC10402"}, sc.sc10402, -2.0f, 2.0f);
}

} // namespace titan::codv
