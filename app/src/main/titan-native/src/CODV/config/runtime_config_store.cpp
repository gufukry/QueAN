#include "runtime_config_store.h"

#include "runtime_config.h"
#include "aim_parts_codec.h"
#include "response_curve_codec.h"
#include "json_writer.h"
#include "runtime_snapshot_merge.h"
#include "../state/cheat_state_schema.h"
#include "Android_driver/kernel_driver.h"

#include <android/log.h>
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <signal.h>
#include <string>
#include <utility>

namespace titan::codv {
namespace {

const char* InputChannelModeName(EInputChannelMode mode) {
    switch (mode) {
        case EInputChannelMode::Auto:
            return "auto";
        case EInputChannelMode::Disabled:
            return "disabled";
        case EInputChannelMode::Gyro:
            return "gyro";
        case EInputChannelMode::DriverTouch:
            return "driver_touch";
        case EInputChannelMode::WriteTouch:
            return "write_touch";
        case EInputChannelMode::Both:
            return "both";
        default:
            return "disabled";
    }
}

// 保存路径：只 soft-remap 不兼容通道，写入用户真实选择。
// 禁止把 aim/recoil 因“驱动支持陀螺”而强制写成 gyro。
EInputChannelMode SavedAimChannel(const CheatConfig& cfg, titan::driver::KernelDriverKind kind) {
    return NormalizeInputChannelForRole(cfg.input.aim, EChannelRole::Aim, kind);
}

EInputChannelMode SavedRecoilChannel(const CheatConfig& cfg, titan::driver::KernelDriverKind kind) {
    return NormalizeInputChannelForRole(cfg.input.recoil, EChannelRole::Recoil, kind);
}

EInputChannelMode SavedTriggerChannel(const CheatConfig& cfg, titan::driver::KernelDriverKind kind) {
    return NormalizeInputChannelForRole(cfg.input.trigger, EChannelRole::Trigger, kind);
}

const char* AimMoveConfigValue(const CheatConfig& cfg, titan::driver::KernelDriverKind kind) {
    return InputChannelModeName(SavedAimChannel(cfg, kind));
}

const char* RecoilMoveConfigValue(const CheatConfig& cfg, titan::driver::KernelDriverKind kind) {
    return InputChannelModeName(SavedRecoilChannel(cfg, kind));
}

const char* TapModeConfigValue(const CheatConfig& cfg, titan::driver::KernelDriverKind kind) {
    return InputChannelModeName(SavedTriggerChannel(cfg, kind));
}

bool ChannelUsesTouch(EInputChannelMode mode) {
    return mode == EInputChannelMode::DriverTouch ||
           mode == EInputChannelMode::WriteTouch ||
           mode == EInputChannelMode::Auto ||
           mode == EInputChannelMode::Both;
}

bool ChannelUsesGyro(EInputChannelMode mode) {
    return mode == EInputChannelMode::Gyro ||
           mode == EInputChannelMode::Auto ||
           mode == EInputChannelMode::Both;
}

bool FlushSyncClose(FILE* f) {
    if (!f) {
        return false;
    }
    bool ok = std::fflush(f) == 0;
    ok = (std::ferror(f) == 0) && ok;
    if (ok) {
        const int fd = fileno(f);
        if (fd >= 0) {
            ::fsync(fd);  // best-effort：即便失败也继续关闭
        }
    }
    ok = (std::fclose(f) == 0) && ok;
    return ok;
}

enum class ConfigFileReadState {
    Missing,
    Valid,
    Malformed,
    ReadError,
};

const char* ConfigFileReadStateName(ConfigFileReadState state) {
    switch (state) {
        case ConfigFileReadState::Missing: return "missing";
        case ConfigFileReadState::Valid: return "valid";
        case ConfigFileReadState::Malformed: return "malformed";
        case ConfigFileReadState::ReadError: return "read-error";
        default: return "unknown";
    }
}

ConfigFileReadState ReadConfigFileState(const char* path, std::string& json) {
    json.clear();
    if (!path || !path[0]) {
        return ConfigFileReadState::ReadError;
    }

    struct stat st {};
    if (::stat(path, &st) != 0) {
        return errno == ENOENT ? ConfigFileReadState::Missing
                               : ConfigFileReadState::ReadError;
    }
    if (!S_ISREG(st.st_mode)) {
        return ConfigFileReadState::ReadError;
    }
    if (!LoadTextFile(path, json)) {
        return st.st_size == 0 ? ConfigFileReadState::Malformed
                               : ConfigFileReadState::ReadError;
    }
    return IsCompleteJsonObject(json) ? ConfigFileReadState::Valid
                                      : ConfigFileReadState::Malformed;
}

// Return a raw top-level JSON value while preserving sections owned by the
// launcher/UI. This intentionally stays a small structural scanner because
// the native config reader does not depend on a full JSON DOM library.
std::string ExtractTopLevelJsonValue(const std::string& json, const char* key) {
    if (!key || !key[0]) return {};
    const std::string needle = std::string("\"") + key + "\"";
    const size_t key_pos = json.find(needle);
    if (key_pos == std::string::npos) return {};
    size_t value_pos = json.find(':', key_pos + needle.size());
    if (value_pos == std::string::npos) return {};
    while (++value_pos < json.size() &&
           (json[value_pos] == ' ' || json[value_pos] == '\t' ||
            json[value_pos] == '\r' || json[value_pos] == '\n')) {}
    if (value_pos >= json.size()) return {};

    const char first = json[value_pos];
    if (first != '{' && first != '[') {
        if (first == '"') {
            bool escaped = false;
            for (size_t i = value_pos + 1; i < json.size(); ++i) {
                const char c = json[i];
                if (escaped) { escaped = false; continue; }
                if (c == '\\') { escaped = true; continue; }
                if (c == '"') return json.substr(value_pos, i - value_pos + 1);
            }
        }
        size_t end = json.find_first_of(",}\n\r", value_pos);
        if (end == std::string::npos) end = json.size();
        return json.substr(value_pos, end - value_pos);
    }

    const char open = first;
    const char close = first == '{' ? '}' : ']';
    int depth = 0;
    bool quoted = false;
    bool escaped = false;
    for (size_t i = value_pos; i < json.size(); ++i) {
        const char c = json[i];
        if (quoted) {
            if (escaped) escaped = false;
            else if (c == '\\') escaped = true;
            else if (c == '"') quoted = false;
            continue;
        }
        if (c == '"') quoted = true;
        else if (c == open) ++depth;
        else if (c == close && --depth == 0) return json.substr(value_pos, i - value_pos + 1);
    }
    return {};
}
std::string ReplaceTopLevelJsonObject(const std::string& json,
                                      const char* key,
                                      const std::string& object) {
    const std::string needle = std::string("\"") + key + "\"";
    const size_t key_pos = json.find(needle);
    if (key_pos != std::string::npos) {
        size_t value_pos = json.find(':', key_pos + needle.size());
        if (value_pos != std::string::npos) {
            while (++value_pos < json.size() &&
                   (json[value_pos] == ' ' || json[value_pos] == '\t' ||
                    json[value_pos] == '\r' || json[value_pos] == '\n')) {}
            if (value_pos < json.size() && json[value_pos] == '{') {
                int depth = 0;
                bool quoted = false;
                bool escaped = false;
                size_t end = value_pos;
                for (; end < json.size(); ++end) {
                    const char c = json[end];
                    if (quoted) {
                        if (escaped) escaped = false;
                        else if (c == '\\') escaped = true;
                        else if (c == '"') quoted = false;
                        continue;
                    }
                    if (c == '"') quoted = true;
                    else if (c == '{') ++depth;
                    else if (c == '}' && --depth == 0) { ++end; break; }
                }
                if (end > value_pos && end <= json.size()) {
                    return json.substr(0, value_pos) + object + json.substr(end);
                }
            }
        }
    }

    const size_t end = json.find_last_of('}');
    if (end == std::string::npos) {
        return std::string("{\n  \"") + key + "\": " + object + "\n}\n";
    }
    std::string out = json.substr(0, end);
    const size_t first = out.find_first_not_of(" \t\r\n{");
    if (first != std::string::npos && out.back() != '{') out += ',';
    out += "\n  \"" + std::string(key) + "\": " + object + "\n";
    out += json.substr(end);
    return out;
}

bool ReplaceWithHardLinkAtomically(const char* source, const std::string& destination) {
    const std::string temp = destination + ".tmp";
    (void)std::remove(temp.c_str());
    if (::link(source, temp.c_str()) != 0) {
        return false;
    }
    if (::rename(temp.c_str(), destination.c_str()) == 0) {
        // POSIX permits rename(old, new) to be a no-op when both names already
        // reference the same inode, leaving the temporary hard link behind.
        (void)std::remove(temp.c_str());
        return true;
    }
    const int rename_errno = errno;
    (void)std::remove(temp.c_str());
    errno = rename_errno;
    return false;
}

class ScopedConfigWriteLock {
public:
    explicit ScopedConfigWriteLock(std::string path)
        : path_(std::move(path)),
          owner_path_(path_ + "/owner"),
          token_(MakeOwnerToken()) {
        constexpr int kRetryCount = 60;
        constexpr useconds_t kRetryDelayUs = 50 * 1000;
        constexpr time_t kStaleAfterSeconds = 30;
        for (int attempt = 0; attempt < kRetryCount; ++attempt) {
            if (::mkdir(path_.c_str(), 0700) == 0) {
                FILE* owner = std::fopen(owner_path_.c_str(), "wb");
                if (!owner) {
                    (void)::rmdir(path_.c_str());
                    return;
                }
                std::fputs(token_.c_str(), owner);
                if (!FlushSyncClose(owner)) {
                    (void)std::remove(owner_path_.c_str());
                    (void)::rmdir(path_.c_str());
                    return;
                }
                locked_ = true;
                return;
            }
            if (errno != EEXIST) {
                return;
            }
            struct stat st {};
            const time_t now = ::time(nullptr);
            if (::stat(path_.c_str(), &st) == 0 && now > 0 && st.st_mtime > 0 &&
                now - st.st_mtime >= kStaleAfterSeconds && !OwnerProcessMayBeAlive()) {
                const std::string stale_path = path_ + ".stale." + token_;
                if (::rename(path_.c_str(), stale_path.c_str()) == 0) {
                    (void)std::remove((stale_path + "/owner").c_str());
                    (void)::rmdir(stale_path.c_str());
                }
                continue;
            }
            ::usleep(kRetryDelayUs);
        }
    }

    ~ScopedConfigWriteLock() {
        if (locked_) {
            std::string current_owner;
            if (LoadTextFile(owner_path_.c_str(), current_owner) && current_owner == token_) {
                (void)std::remove(owner_path_.c_str());
                (void)::rmdir(path_.c_str());
            }
        }
    }

    ScopedConfigWriteLock(const ScopedConfigWriteLock&) = delete;
    ScopedConfigWriteLock& operator=(const ScopedConfigWriteLock&) = delete;

    bool locked() const { return locked_; }

private:
    static std::string MakeOwnerToken() {
        struct timespec ts {};
        (void)::clock_gettime(CLOCK_MONOTONIC, &ts);
        char token[96];
        std::snprintf(token,
                      sizeof(token),
                      "%ld_%lld_%ld",
                      static_cast<long>(::getpid()),
                      static_cast<long long>(ts.tv_sec),
                      ts.tv_nsec);
        return token;
    }

    bool OwnerProcessMayBeAlive() const {
        std::string owner;
        if (!LoadTextFile(owner_path_.c_str(), owner) || owner.empty()) {
            return false;
        }
        char* end = nullptr;
        errno = 0;
        const long owner_pid = std::strtol(owner.c_str(), &end, 10);
        if (end == owner.c_str() || owner_pid <= 0 || (*end != '_' && *end != '\0')) {
            return false;
        }
        if (::kill(static_cast<pid_t>(owner_pid), 0) == 0) {
            return true;
        }
        return errno != ESRCH;
    }

    std::string path_;
    std::string owner_path_;
    std::string token_;
    bool locked_ = false;
};

const char* AimBoneName(EAimBone bone) {
    switch (bone) {
        case EAimBone::Neck: return "neck";
        case EAimBone::Chest: return "chest";
        case EAimBone::Nearest: return "nearest";
        case EAimBone::ForceHead: return "forcehead";
        case EAimBone::Head:
        default: return "head";
    }
}

void WriteTriggerConfig(FILE* f, const char* indent, const TriggerCheats& t, bool comma) {
    JW::Bool (f, indent, "enabled",           t.enabled,           true);
    JW::Bool (f, indent, "autoTrigger",       t.auto_trigger,      true);
    JW::Bool (f, indent, "magneticTrigger",   t.magnetic_trigger,  true);
    JW::Bool (f, indent, "releaseToFire",     t.release_to_fire,   true);
    JW::Bool (f, indent, "stopTrigger",       t.stop_trigger,      true);
    JW::Bool (f, indent, "noSpreadTrigger",   t.no_spread_trigger, true);
    JW::Bool (f, indent, "headTrigger",       t.head_trigger,      true);
    JW::Str  (f, indent, "aimBone",           AimBoneName(t.trigger_bone),    true);
    JW::Float(f, indent, "hitRadius",         t.trigger_radius_percent, true);
    JW::Float(f, indent, "headRadius",        t.head_radius_px,    true);
    JW::UInt (f, indent, "delayMs",           t.trigger_delay_ms,  true);
    JW::UInt (f, indent, "fireTimeMs",        t.fire_time_ms,      true);
    JW::UInt (f, indent, "fireIntervalMs",    t.fire_interval_ms,  true);
    JW::Int(f, indent, "boneMask", SelectedTriggerBones(t), true);
    JW::Int  (f, indent, "triggerParts",      t.trigger_parts,     comma);
}

void WriteAimConfig(FILE* f, const char* indent, const AimWeaponCheats& a, bool comma) {
    JW::Bool (f, indent, "enabled",             a.enabled,                          true);
    JW::Float(f, indent, "range",               a.range,                            true);
    JW::Float(f, indent, "maxDistance",         a.max_aim_distance,                 true);
    JW::Str  (f, indent, "aimBone",             AimBoneName(a.aim_bone),            true);
    WriteAimPartsConfig(f, indent, a);
    JW::Bool (f, indent, "aimDestroyableProps", a.aim_destroyable_props,            true);
    JW::Bool (f, indent, "aimIsoBall",          a.aim_iso_ball,                     true);
    JW::Bool (f, indent, "aimUltimateItem",     a.aim_ultimate_item,                true);
    JW::Float(f, indent, "aimSpeed",            a.aim_speed,                        true);
    JW::Float(f, indent, "hipRadius",           a.hip_radius,                       true);
    JW::Float(f, indent, "scopeRadius",         a.scope_radius,                     true);
    JW::Float(f, indent, "shotgunMaxDist",      a.shotgun_max_dist,                 true);
    JW::Bool (f, indent, "shotgunFullCircle",   a.shotgun_full_circle,              true);
    JW::Int  (f, indent, "aimTargetPriority",   a.aim_target_priority,              true);
    JW::Float(f, indent, "predict",             a.predict,                          true);
    JW::Float(f, indent, "switchDelay",         a.switch_delay_ms,                  true);
    JW::Float(f, indent, "targetDropoutGrace",  a.target_dropout_grace_ms,           true);
    JW::Bool (f, indent, "boxAim",              a.box_aim,                           true);
    JW::Int  (f, indent, "aimTrigger",          static_cast<int>(a.aim_trigger),    true);
    JW::Bool (f, indent, "showAimCircle",       a.show_aim_circle,                  true);
    JW::Bool (f, indent, "stopAim",             a.stop_aim,                         true);
    JW::Bool (f, indent, "reticle",             a.draw_reticle,                     true);
    JW::Bool (f, indent, "crosshair",           a.draw_crosshair,                   true);
    JW::Bool (f, indent, "reticleline",         a.draw_reticleline,                 true);
    JW::Bool (f, indent, "coverNoAim",          a.cover_no_aim,                     true);
    // 响应曲线：嵌套 object。节点用扁平 x0/y0..x4/y4 便于用 ReadFloatConfig 单值读取。
    WriteResponseCurveConfig(f, indent, a.response_curve, comma);
}

void WriteRecoilGroupConfig(FILE* f, const char* indent, const RecoilWeaponCheats& r, bool comma) {
    JW::Bool (f, indent, "enabled",       r.enabled,        true);
    JW::Float(f, indent, "strength",      r.strength,       true);
    JW::Float(f, indent, "delayMs",       r.delay_ms,       comma);
}

const char* BoxStyleName(EBoxStyle style) {
    switch (style) {
        case EBoxStyle::Corner: return "corner";
        case EBoxStyle::Edge: return "edge";
        case EBoxStyle::Full:
        default: return "full";
    }
}

struct PlayerFieldWriteVisitor {
    FILE* file;
    const char* indent;
    size_t index = 0;

    bool comma() {
        return ++index < titan::codv::schema::kPlayerFieldCount;
    }

    void operator()(bool value, const char* key) {
        JW::Bool(file, indent, key, value, comma());
    }

    void operator()(int value, const char* key) {
        JW::Int(file, indent, key, value, comma());
    }

    void operator()(float value, const char* key) {
        JW::Float(file, indent, key, value, comma());
    }

    void operator()(const std::array<float, 3>& value, const char* key) {
        JW::Rgb(file, indent, key, value, comma());
    }

    void operator()(EBoxStyle value, const char* key) {
        JW::Str(file, indent, key, BoxStyleName(value), comma());
    }
};

struct LauncherOwnedConfig {
    std::string source = "app/src/main/titan-native";
    std::string renderer = "opengl";
    std::string background = "foreground";
    std::string model;
    std::string recording = "allow";
    std::string aim_move = "gyro";
    std::string recoil_move = "auto";
    std::string tap_mode = "driver_touch";
    bool has_driver = false;
    std::string driver_owner = "app-launcher";
    std::string driver_kind;
    bool driver_use_system_touch = false;
    bool driver_use_system_gyro = false;
    int driver_touch_method = 0;
    int driver_touch_slot = 7;
    int driver_gyro_method = 0;
    bool driver_enable_touch = false;
    bool driver_enable_gyro = true;
    bool skip_screenshot = false;
    bool mirror_display = false;
    bool radar_enabled = false;
};

void FillRuntimeDriverConfig(LauncherOwnedConfig& out) {
    const titan::driver::KernelDriverConfig current =
        titan::driver::GetKernelDriverConfig();
    if (current.kind == titan::driver::KernelDriverKind::None) {
        return;
    }
    out.has_driver = true;
    out.driver_owner = "runtime";
    out.driver_kind = titan::driver::DriverKindName(current.kind);
    out.driver_use_system_touch = current.use_system_touch;
    out.driver_use_system_gyro = current.use_system_gyro;
    out.driver_touch_method = current.touch_method;
    out.driver_touch_slot = current.touch_slot;
    out.driver_gyro_method = current.gyro_method;
    out.driver_enable_touch = current.enable_touch;
    out.driver_enable_gyro = current.enable_gyro;
}

titan::driver::KernelDriverKind SaveRouteDriverKind(const LauncherOwnedConfig& launcher_cfg) {
    if (launcher_cfg.has_driver) {
        titan::driver::KernelDriverConfig persisted{};
        if (titan::driver::TryParseDriverKindString(launcher_cfg.driver_kind, persisted)) {
            return persisted.kind;
        }
    }
    return titan::driver::GetKernelDriverConfig().kind;
}

void WriteJsonStringValue(FILE* f, const std::string& value) {
    std::fputc('"', f);
    for (const char ch : value) {
        switch (ch) {
            case '"': std::fputs("\\\"", f); break;
            case '\\': std::fputs("\\\\", f); break;
            case '\b': std::fputs("\\b", f); break;
            case '\f': std::fputs("\\f", f); break;
            case '\n': std::fputs("\\n", f); break;
            case '\r': std::fputs("\\r", f); break;
            case '\t': std::fputs("\\t", f); break;
            default:
                if (static_cast<unsigned char>(ch) < 0x20) {
                    std::fprintf(f, "\\u%04x", static_cast<unsigned char>(ch));
                } else {
                    std::fputc(ch, f);
                }
                break;
        }
    }
    std::fputc('"', f);
}

bool ResolveLauncherOwnedConfigJson(const char* live_path,
                                    std::string& json,
                                    ConfigFileReadState& live_state) {
    live_state = ReadConfigFileState(live_path, json);
    if (live_state == ConfigFileReadState::Valid) {
        return true;
    }
    const std::string backup_path = std::string(live_path ? live_path : "") + ".bak";
    if (live_state == ConfigFileReadState::ReadError) {
        __android_log_print(ANDROID_LOG_ERROR,
                            "TitanConfig",
                            "refusing config write: live=%s backup=not-read",
                            ConfigFileReadStateName(live_state));
        return false;
    }

    std::string backup_json;
    const ConfigFileReadState backup_state =
        ReadConfigFileState(backup_path.c_str(), backup_json);
    if (backup_state == ConfigFileReadState::Valid) {
        json = std::move(backup_json);
        __android_log_print(ANDROID_LOG_WARN,
                            "TitanConfig",
                            "using backup launcher config live=%s backup=%s",
                            ConfigFileReadStateName(live_state),
                            backup_path.c_str());
        return true;
    }
    if (live_state == ConfigFileReadState::Missing &&
        backup_state == ConfigFileReadState::Missing) {
        json.clear();
        return true;
    }

    __android_log_print(ANDROID_LOG_ERROR,
                        "TitanConfig",
                        "refusing config write: no valid config source live=%s backup=%s",
                        ConfigFileReadStateName(live_state),
                        ConfigFileReadStateName(backup_state));
    return false;
}

LauncherOwnedConfig ReadLauncherOwnedConfig(const std::string& json, const CheatConfig& cfg) {
    LauncherOwnedConfig out{};
    out.model = (cfg.gyro.enabled || cfg.touch.enabled) ? "enabled" : "disabled";
    FillRuntimeDriverConfig(out);

    if (json.empty()) {
        return out;
    }
    out.source = ReadStringConfig(json, "source", out.source.c_str());
    out.renderer = ReadStringConfigAny(json, {"native.renderer", "renderer"}, out.renderer.c_str());
    out.background = ReadStringConfigAny(json, {"native.background", "background"}, out.background.c_str());
    out.model = ReadStringConfigAny(json, {"native.model", "model"}, out.model.c_str());
    out.recording = ReadStringConfigAny(json, {"native.recording", "recording"}, out.recording.c_str());
    out.aim_move = ReadStringConfigAny(json, {"native.touch.aimMove", "aimMove"}, out.aim_move.c_str());
    out.recoil_move = ReadStringConfigAny(json, {"native.touch.recoilMove", "recoilMove"}, out.recoil_move.c_str());
    out.tap_mode = ReadStringConfigAny(json, {"native.touch.tapMode", "tapMode"}, out.tap_mode.c_str());
    const std::string disk_driver_kind = ReadStringConfig(json, "native.driver.kind", "");
    titan::driver::KernelDriverConfig parsed_driver{};
    if (!disk_driver_kind.empty() &&
        titan::driver::TryParseDriverKindString(disk_driver_kind, parsed_driver)) {
        out.has_driver = true;
        out.driver_kind = disk_driver_kind;
        out.driver_owner = ReadStringConfig(json, "native.driver.owner", out.driver_owner.c_str());
        out.driver_use_system_touch =
            ReadBoolConfig(json, "native.driver.useSystemTouch", out.driver_use_system_touch);
        out.driver_use_system_gyro =
            ReadBoolConfig(json, "native.driver.useSystemGyro", out.driver_use_system_gyro);
        out.driver_touch_method = ReadIntConfig(json, "native.driver.touchMethod", out.driver_touch_method);
        out.driver_touch_slot = ReadIntConfig(json, "native.driver.touchSlot", out.driver_touch_slot);
        out.driver_gyro_method = ReadIntConfig(json, "native.driver.gyroMethod", out.driver_gyro_method);
        out.driver_enable_touch = ReadBoolConfig(json, "native.driver.enableTouch", out.driver_enable_touch);
        out.driver_enable_gyro = ReadBoolConfig(json, "native.driver.enableGyro", out.driver_enable_gyro);
    }
    out.skip_screenshot = ReadBoolConfigAny(
        json,
        {"native.surface.skipScreenshot", "skipScreenshot"},
        out.recording == "block");
    out.mirror_display = ReadBoolConfigAny(
        json,
        {"native.surface.mirrorDisplay", "mirrorDisplay"},
        out.mirror_display);
    out.radar_enabled = ReadBoolConfig(
        json,
        "native.radar.enabled",
        out.radar_enabled);
    return out;
}

} // namespace

bool UpdateRuntimeConfigTopLevelObject(const char* key,
                                       const std::string& object_json) {
    if (!key || !key[0] || !IsCompleteJsonObject(object_json)) {
        __android_log_print(ANDROID_LOG_ERROR,
                            "TitanConfig",
                            "refusing top-level update: invalid key/object");
        return false;
    }
    for (const char* p = key; *p; ++p) {
        const bool valid = (*p >= 'a' && *p <= 'z') ||
                           (*p >= 'A' && *p <= 'Z') ||
                           (*p >= '0' && *p <= '9') || *p == '_';
        if (!valid) {
            __android_log_print(ANDROID_LOG_ERROR,
                                "TitanConfig",
                                "refusing top-level update: unsafe key=%s",
                                key);
            return false;
        }
    }

    const char* effective_path = DefaultRuntimeConfigPath();
    EnsureParentDirectoryExists(effective_path);
    ::chmod(TitanRootPath(), 0755);

    ScopedConfigWriteLock config_lock(std::string(effective_path) + ".write.lock");
    if (!config_lock.locked()) {
        __android_log_print(ANDROID_LOG_ERROR,
                            "TitanConfig",
                            "top-level update lock timed out path=%s",
                            effective_path);
        return false;
    }

    std::string root_json;
    ConfigFileReadState live_config_state = ConfigFileReadState::ReadError;
    if (!ResolveLauncherOwnedConfigJson(effective_path, root_json, live_config_state)) {
        return false;
    }
    if (root_json.empty()) root_json = "{}\n";

    const std::string merged = ReplaceTopLevelJsonObject(root_json, key, object_json);
    if (!IsCompleteJsonObject(merged)) {
        __android_log_print(ANDROID_LOG_ERROR,
                            "TitanConfig",
                            "refusing top-level update: merged root is incomplete key=%s",
                            key);
        return false;
    }

    const std::string tmp_path = std::string(effective_path) + ".tmp";
    FILE* f = std::fopen(tmp_path.c_str(), "wb");
    if (!f) {
        const int open_errno = errno;
        __android_log_print(ANDROID_LOG_ERROR,
                            "TitanConfig",
                            "top-level tmp open failed path=%s errno=%d(%s)",
                            tmp_path.c_str(), open_errno, std::strerror(open_errno));
        return false;
    }
    const bool wrote_all =
        std::fwrite(merged.data(), 1, merged.size(), f) == merged.size();
    const bool closed_cleanly = FlushSyncClose(f);
    if (!wrote_all || !closed_cleanly) {
        const int write_errno = errno;
        __android_log_print(ANDROID_LOG_ERROR,
                            "TitanConfig",
                            "top-level tmp write failed path=%s errno=%d(%s)",
                            tmp_path.c_str(), write_errno, std::strerror(write_errno));
        (void)std::remove(tmp_path.c_str());
        return false;
    }

    ::chmod(tmp_path.c_str(), 0644);
    const std::string bak_path = std::string(effective_path) + ".bak";
    if (live_config_state == ConfigFileReadState::Valid) {
        if (!ReplaceWithHardLinkAtomically(effective_path, bak_path)) {
            const int backup_errno = errno;
            __android_log_print(ANDROID_LOG_WARN,
                                "TitanConfig",
                                "top-level backup rotate failed errno=%d(%s)",
                                backup_errno, std::strerror(backup_errno));
        }
    } else if (live_config_state == ConfigFileReadState::Malformed) {
        const std::string corrupt_path = std::string(effective_path) + ".corrupt";
        (void)ReplaceWithHardLinkAtomically(effective_path, corrupt_path);
    }

    if (::rename(tmp_path.c_str(), effective_path) == 0) {
        ::chmod(effective_path, 0644);
        return true;
    }

    const int rename_errno = errno;
    __android_log_print(ANDROID_LOG_ERROR,
                        "TitanConfig",
                        "top-level rename %s -> %s failed errno=%d(%s)",
                        tmp_path.c_str(), effective_path, rename_errno,
                        std::strerror(rename_errno));
    (void)std::remove(tmp_path.c_str());
    return false;
}

bool WriteRuntimeConfigSnapshot(const CheatConfig& cfg) {
    const char* effective_path = DefaultRuntimeConfigPath();
    EnsureParentDirectoryExists(effective_path);
    ::chmod(TitanRootPath(), 0755);

    // APK 与 native 都会对唯一 JSON 做 read-modify-write。进程内 mutex 无法阻止
    // 两个进程互相覆盖，因此使用双方共享的原子 mkdir 锁覆盖“读取旧字段到 rename”全程。
    ScopedConfigWriteLock config_lock(std::string(effective_path) + ".write.lock");
    if (!config_lock.locked()) {
        __android_log_print(ANDROID_LOG_ERROR,
                            "TitanConfig",
                            "config write lock timed out path=%s",
                            effective_path);
        return false;
    }

    std::string launcher_json;
    ConfigFileReadState live_config_state = ConfigFileReadState::ReadError;
    if (!ResolveLauncherOwnedConfigJson(effective_path, launcher_json, live_config_state)) {
        return false;
    }
    LauncherOwnedConfig launcher_cfg = ReadLauncherOwnedConfig(launcher_json, cfg);
    const std::string preserved_ui = ExtractTopLevelJsonValue(launcher_json, "ui");
    const std::string preserved_helpers = ExtractTopLevelJsonValue(launcher_json, "helpers");
    const std::string preserved_identity = ExtractTopLevelJsonValue(launcher_json, "identity");
    const titan::driver::KernelDriverKind save_route_kind = SaveRouteDriverKind(launcher_cfg);
    // 与即将写出的 aim/recoil/tap 对齐 enable 标志，避免换通道后热路径 enable 仍是旧值。
    if (launcher_cfg.has_driver) {
        const EInputChannelMode aim_ch = SavedAimChannel(cfg, save_route_kind);
        const EInputChannelMode recoil_ch = SavedRecoilChannel(cfg, save_route_kind);
        const EInputChannelMode trigger_ch = SavedTriggerChannel(cfg, save_route_kind);
        launcher_cfg.driver_enable_touch =
            ChannelUsesTouch(aim_ch) || ChannelUsesTouch(recoil_ch) || ChannelUsesTouch(trigger_ch);
        launcher_cfg.driver_enable_gyro =
            ChannelUsesGyro(aim_ch) || ChannelUsesGyro(recoil_ch);
    }

    // 只走 tmp+rename：禁止对 live 文件 fopen("wb")，否则崩溃会留下空/半截 JSON，
    // 随后 APK prepare 若再覆盖就会表现为“配置全回默认”。
    const std::string tmp_path = std::string(effective_path) + ".tmp";
    FILE* f = std::fopen(tmp_path.c_str(), "wb");
    if (!f) {
        const int open_errno = errno;
        __android_log_print(ANDROID_LOG_ERROR,
                            "TitanConfig",
                            "config tmp open failed path=%s errno=%d(%s); refusing live truncate",
                            tmp_path.c_str(), open_errno, std::strerror(open_errno));
        return false;
    }

    std::fprintf(f, "{\n");
    // 必须与 aimTrigger 的编号一起写:落盘的是新编号就必须标 2,否则下次加载
    // 会被 MigrateLegacyAimTrigger 再迁移一次(强锁→开火自瞄)。
    std::fprintf(f, "  \"schemaVersion\": %d,\n", titan::codv::kTitanConfigSchemaVersion);
    std::fprintf(f, "  \"source\": ");
    WriteJsonStringValue(f, launcher_cfg.source);
    std::fprintf(f, ",\n");
    JW::BeginObject(f, "  ", "native");

    const char* I4 = "    ";    // 二级缩进
    const char* I6 = "      ";  // 三级缩进

    std::fprintf(f, "%s\"renderer\": ",   I4); WriteJsonStringValue(f, launcher_cfg.renderer);   std::fprintf(f, ",\n");
    std::fprintf(f, "%s\"background\": ", I4); WriteJsonStringValue(f, launcher_cfg.background); std::fprintf(f, ",\n");
    std::fprintf(f, "%s\"model\": ",      I4); WriteJsonStringValue(f, launcher_cfg.model);      std::fprintf(f, ",\n");
    std::fprintf(f, "%s\"recording\": ",  I4); WriteJsonStringValue(f, launcher_cfg.recording);  std::fprintf(f, ",\n");
    JW::Bool(f, I4, "coverColor", cfg.player.cover_color_enabled, true);

    JW::BeginObject(f, I4, "visual");
    JW::Int  (f, I6, "schema",               3,                               true);
    titan::codv::schema::VisitPlayerFields(
        static_cast<const PlayerCheats&>(cfg.player),
        PlayerFieldWriteVisitor{f, I6});
    JW::EndObject(f, I4, true);

    JW::BeginObject(f, I4, "world");
    JW::Bool(f, I6, "spike",               cfg.world.draw_spike,               true);
    JW::Bool(f, I6, "spikeDrop",           cfg.world.draw_spike_drop,          true);
    JW::Bool(f, I6, "spikeStatus",         cfg.world.draw_spike_status,        true);
    JW::Bool(f, I6, "spikeCountdown",      cfg.world.draw_spike_countdown,     true);
    JW::Bool(f, I6, "spikeIcon",           cfg.world.spike_icon,               true);
    JW::Bool(f, I6, "spikeDistance",       cfg.world.spike_distance,           true);
    JW::Float(f, I6, "spikeSize",          cfg.world.spike_size,               true);
    JW::Float(f, I6, "spikePanelScale",    cfg.world.spike_panel_scale,        true);
    JW::Float(f, I6, "spikePanelX",        cfg.world.spike_panel_x,            true);
    JW::Float(f, I6, "spikePanelY",        cfg.world.spike_panel_y,            true);
    JW::Bool(f, I6, "throwableProjectile", cfg.world.draw_throwable_projectile,true);
    JW::Bool(f, I6, "hackPc",              cfg.world.draw_hack_pc,             true);
    JW::Bool(f, I6, "codeDoor",            cfg.world.draw_code_door,           false);
    JW::EndObject(f, I4, true);

    JW::BeginObject(f, I4, "skill");
    JW::Bool (f, I6, "destroyable",   cfg.skill.destroyable,   true);
    JW::Bool (f, I6, "flash",         cfg.skill.flash,         true);
    JW::Bool (f, I6, "damage",        cfg.skill.damage,        true);
    JW::Bool (f, I6, "utility",       cfg.skill.utility,       true);
    JW::Bool (f, I6, "smoke",         cfg.skill.smoke,         true);
    JW::Bool (f, I6, "pickupWeapon",  cfg.skill.pickup_weapon, true);
    JW::Bool (f, I6, "isoBall",       cfg.skill.iso_ball,      true);
    JW::Bool (f, I6, "expBall",       cfg.skill.exp_ball,      true);
    JW::Float(f, I6, "textSize",      cfg.skill.text_size,     true);
    JW::Rgb  (f, I6, "destroyableEnemyColor", cfg.skill.destroyable_enemy_color, true);
    JW::Rgb  (f, I6, "destroyableTeamColor",  cfg.skill.destroyable_team_color,  true);
    JW::Rgb  (f, I6, "flashEnemyColor",       cfg.skill.flash_enemy_color,       true);
    JW::Rgb  (f, I6, "flashTeamColor",        cfg.skill.flash_team_color,        true);
    JW::Rgb  (f, I6, "damageEnemyColor",      cfg.skill.damage_enemy_color,      true);
    JW::Rgb  (f, I6, "damageTeamColor",       cfg.skill.damage_team_color,       true);
    JW::Rgb  (f, I6, "utilityEnemyColor",     cfg.skill.utility_enemy_color,     true);
    JW::Rgb  (f, I6, "utilityTeamColor",      cfg.skill.utility_team_color,      true);
    JW::Rgb  (f, I6, "smokeEnemyColor",       cfg.skill.smoke_enemy_color,       true);
    JW::Rgb  (f, I6, "smokeTeamColor",        cfg.skill.smoke_team_color,        true);
    JW::Rgb  (f, I6, "isoBallEnemyColor",     cfg.skill.iso_ball_enemy_color,    true);
    JW::Rgb  (f, I6, "isoBallTeamColor",      cfg.skill.iso_ball_team_color,     true);
    JW::Rgb  (f, I6, "expBallEnemyColor",     cfg.skill.exp_ball_enemy_color,    true);
    JW::Rgb  (f, I6, "expBallTeamColor",      cfg.skill.exp_ball_team_color,     true);
    JW::Rgb  (f, I6, "pickupWeaponColor",     cfg.skill.pickup_weapon_color,     false);
    JW::EndObject(f, I4, true);
    JW::BeginObject(f, I4, "antiflash");
    JW::Bool (f, I6, "enabled",             cfg.anti_flash.enabled,               true);
    JW::Bool (f, I6, "skipTeam",            cfg.anti_flash.skip_team,             true);
    JW::Float(f, I6, "angle",               cfg.anti_flash.angle,                 true);
    JW::Float(f, I6, "speed",               cfg.anti_flash.speed,                 true);
    JW::Float(f, I6, "returnDelay",         cfg.anti_flash.return_delay,          true);
    JW::Float(f, I6, "pitchRandom",         cfg.anti_flash.pitch_random,          true);
    JW::Bool (f, I6, "customTiming",        cfg.anti_flash.custom_timing,         true);
    JW::Float(f, I6, "phoenixTiming",       cfg.anti_flash.phoenix_timing,        true);
    JW::Float(f, I6, "breachTiming",        cfg.anti_flash.breach_timing,         true);
    JW::Float(f, I6, "yoruTiming",          cfg.anti_flash.yoru_timing,           true);
    JW::Float(f, I6, "kayoLowTiming",       cfg.anti_flash.kayo_low_timing,       true);
    JW::Float(f, I6, "kayoHighTiming",      cfg.anti_flash.kayo_high_timing,      true);
    JW::Float(f, I6, "kayoCollisionTiming", cfg.anti_flash.kayo_collision_timing, true);
    JW::Float(f, I6, "skyeTiming",          cfg.anti_flash.skye_timing,           true);
    JW::Float(f, I6, "vyseTiming",          cfg.anti_flash.vyse_timing,           false);
    JW::EndObject(f, I4, true);
    JW::BeginObject(f, I4, "aim");
    JW::Bool (f, I6, "useWeaponConfig", cfg.aim_weapon.use_group_config, true);
    JW::Int  (f, I6, "uiGroup",         cfg.aim_weapon.ui_group,          true);
    JW::Int  (f, I6, "gyroSensitivity", cfg.aim_weapon.gyro_sensitivity,  true);
    JW::Float(f, I6, "globalMult",      cfg.aim_weapon.global_aim_mult,   true);
    std::fprintf(f, "%s\"groups\": {\n", I6);
    for (size_t i = 0; i < kWeaponAimGroupCount; ++i) {
        const auto group = static_cast<EWeaponAimGroup>(i);
        std::fprintf(f, "        \"%s\": {\n", WeaponAimGroupKey(group));
        WriteAimConfig(f, "          ", cfg.aim_weapon.groups[i], false);
        std::fprintf(f, "        }%s\n", i + 1 < kWeaponAimGroupCount ? "," : "");
    }
    std::fprintf(f, "%s}\n", I6);
    JW::EndObject(f, I4, true);

    JW::BeginObject(f, I4, "gyro");
    JW::Bool (f, I6, "enabled",             cfg.gyro.enabled,             true);
    JW::Float(f, I6, "range",               cfg.gyro.range,               true);
    JW::Float(f, I6, "aimSpeed",            cfg.gyro.aim_speed,           true);
    JW::Float(f, I6, "maxDistance",         cfg.gyro.max_aim_distance,    true);
    JW::Str  (f, I6, "aimBone",             AimBoneName(cfg.gyro.aim_bone), true);
    JW::Bool (f, I6, "autoOrient",          cfg.gyro.gyro_auto_orient,    true);
    JW::Int  (f, I6, "orientation",         cfg.gyro.gyro_orientation,    true);
    JW::Bool (f, I6, "flipX",               cfg.gyro.invert_gyro_x,       true);
    JW::Bool (f, I6, "flipY",               cfg.gyro.invert_gyro_y,       true);
    JW::Bool (f, I6, "swapXY",              cfg.gyro.gyro_swap_xy,        false);
    JW::EndObject(f, I4, true);

    JW::BeginObject(f, I4, "touch");
    JW::Str  (f, I6, "aimMove",         AimMoveConfigValue(cfg, save_route_kind),   true);
    JW::Str  (f, I6, "recoilMove",      RecoilMoveConfigValue(cfg, save_route_kind),true);
    JW::Str  (f, I6, "tapMode",         TapModeConfigValue(cfg, save_route_kind), true);
    JW::Bool (f, I6, "enabled",         cfg.touch.enabled,           true);
    JW::Float(f, I6, "locationX",       cfg.touch.touch_x,           true);
    JW::Float(f, I6, "locationY",       cfg.touch.touch_y,           true);
    JW::Bool (f, I6, "showTouchPoint",  cfg.touch.show_touch_point,  true);
    JW::Bool (f, I6, "hideTouchRangeCircle", cfg.touch.hide_touch_range_circle, true);
    JW::Float(f, I6, "touchSize",       cfg.touch.touch_size,        true);
    JW::Float(f, I6, "aimSize",         cfg.touch.touch_range,       true);
    JW::Bool (f, I6, "flipX",           cfg.touch.invert_x,          true);
    JW::Bool (f, I6, "flipY",           cfg.touch.invert_y,          true);
    JW::Float(f, I6, "aimSpeed",        cfg.touch.aim_speed,         true);
    JW::Bool (f, I6, "recoilEnabled",   cfg.touch.recoil_control,    true);
    JW::Bool (f, I6, "recoilOnly",      cfg.touch.recoil_only,       true);
    JW::Float(f, I6, "maxStep",         cfg.touch.max_step,          true);
    JW::Float(f, I6, "filter",          cfg.touch.filter_strength,   false);
    JW::EndObject(f, I4, true);
    JW::BeginObject(f, I4, "trigger");
    JW::Bool (f, I6, "autoTrigger",        cfg.trigger.auto_trigger,        true);
    JW::Bool (f, I6, "magneticTrigger",    cfg.trigger.magnetic_trigger,    true);
    JW::Bool (f, I6, "releaseToFire",      cfg.trigger.release_to_fire,     true);
    JW::Bool (f, I6, "stopTrigger",        cfg.trigger.stop_trigger,        true);
    JW::Bool (f, I6, "headTrigger",        cfg.trigger.head_trigger,        true);
    JW::Str  (f, I6, "aimBone",            AimBoneName(cfg.trigger.trigger_bone), true);
    JW::Float(f, I6, "fireX",              cfg.trigger.fire_x,              true);
    JW::Float(f, I6, "fireY",              cfg.trigger.fire_y,              true);
    JW::Float(f, I6, "fireRandomRadius",   cfg.trigger.fire_random_radius,  true);
    JW::Float(f, I6, "hitRadius",          cfg.trigger.trigger_radius_percent, true);
    JW::Float(f, I6, "headRadius",         cfg.trigger.head_radius_px,      true);
    JW::UInt (f, I6, "delayMs",            cfg.trigger.trigger_delay_ms,    true);
    JW::UInt (f, I6, "fireTimeMs",         cfg.trigger.fire_time_ms,        true);
    JW::UInt (f, I6, "fireIntervalMs",     cfg.trigger.fire_interval_ms,    true);
    JW::Int  (f, I6, "triggerParts",       cfg.trigger.trigger_parts,       true);
    JW::Int(f, I6, "boneMask", SelectedTriggerBones(cfg.trigger), true);
    JW::Bool (f, I6, "useWeaponConfig",    cfg.trigger_weapon.use_group_config, true);
    JW::Int  (f, I6, "uiGroup",            cfg.trigger_weapon.ui_group,     true);
    std::fprintf(f, "%s\"groups\": {\n", I6);
    for (size_t i = 0; i < kWeaponAimGroupCount; ++i) {
        const auto group = static_cast<EWeaponAimGroup>(i);
        std::fprintf(f, "        \"%s\": {\n", WeaponAimGroupKey(group));
        WriteTriggerConfig(f, "          ", cfg.trigger_weapon.groups[i], false);
        std::fprintf(f, "        }%s\n", i + 1 < kWeaponAimGroupCount ? "," : "");
    }
    std::fprintf(f, "%s}\n", I6);
    JW::EndObject(f, I4, true);

    JW::BeginObject(f, I4, "recoil");
    JW::Bool (f, I6, "enabled",    cfg.gyro.recoil_control,      true);
    JW::Int  (f, I6, "uiGroup",    cfg.recoil_weapon.ui_group,   true);
    std::fprintf(f, "%s\"groups\": {\n", I6);
    for (size_t i = 0; i < kWeaponAimGroupCount; ++i) {
        const auto group = static_cast<EWeaponAimGroup>(i);
        std::fprintf(f, "        \"%s\": {\n", WeaponAimGroupKey(group));
        WriteRecoilGroupConfig(f, "          ", cfg.recoil_weapon.groups[i], false);
        std::fprintf(f, "        }%s\n", i + 1 < kWeaponAimGroupCount ? "," : "");
    }
    std::fprintf(f, "%s}\n", I6);
    JW::EndObject(f, I4, true);

    JW::Str(f, I4, "coverMode",
            cfg.player.cover_render_mode == ECoverRenderMode::Physx ? "physx" : "offset", true);

    JW::BeginObject(f, I4, "physx");
    JW::Bool(f, I6, "enabled",           cfg.physx.enabled,             true);
    JW::Bool(f, I6, "useLineOfSight",    cfg.physx.use_line_of_sight,   true);
    JW::Bool(f, I6, "debugHint",         cfg.physx.debug_hint,          true);
    JW::Int (f, I6, "refreshIntervalMs",
             std::clamp(cfg.physx.refresh_interval_ms,
                        kPhysxRefreshIntervalMinMs,
                        kPhysxRefreshIntervalMaxMs),
             true);
    JW::Bool(f, I6, "drawDebugMesh",     cfg.physx.draw_debug_mesh,     true);
    JW::Bool(f, I6, "dynamicSmoke",      cfg.physx.dynamic_smoke,       true);
    JW::Float(f, I6, "debugMeshRadiusCm", cfg.physx.debug_mesh_radius_cm, false);
    JW::EndObject(f, I4, true);

    if (launcher_cfg.has_driver) {
        JW::BeginObject(f, I4, "driver");
        JW::Str (f, I6, "owner",          launcher_cfg.driver_owner.c_str(),      true);
        JW::Str (f, I6, "kind",           launcher_cfg.driver_kind.c_str(),       true);
        JW::Bool(f, I6, "useSystemTouch", launcher_cfg.driver_use_system_touch,   true);
        JW::Bool(f, I6, "useSystemGyro",  launcher_cfg.driver_use_system_gyro,    true);
        JW::Int (f, I6, "touchMethod",    launcher_cfg.driver_touch_method,       true);
        JW::Int (f, I6, "touchSlot",      launcher_cfg.driver_touch_slot,         true);
        JW::Int (f, I6, "gyroMethod",     launcher_cfg.driver_gyro_method,        true);
        JW::Bool(f, I6, "enableTouch",    launcher_cfg.driver_enable_touch,       true);
        JW::Bool(f, I6, "enableGyro",     launcher_cfg.driver_enable_gyro,        false);
        JW::EndObject(f, I4, true);
    }

    JW::Bool(f, I4, "showAimCircle",     cfg.show_aim_circle,     true);
    JW::Bool(f, I4, "aimCircleGunOnly",  cfg.aim_circle_gun_only, true);
    JW::Bool(f, I4, "showCenterDot",     cfg.show_center_dot,     true);
    JW::Bool(f, I4, "showTriggerCircle", cfg.show_trigger_circle, true);

    JW::BeginObject(f, I4, "surface");
    JW::Bool(f, I6, "skipScreenshot", launcher_cfg.skip_screenshot, true);
    JW::Bool(f, I6, "mirrorDisplay",  launcher_cfg.mirror_display,  false);
    JW::EndObject(f, I4, true);

    JW::BeginObject(f, I4, "radar");
    JW::Bool (f, I6, "enabled",        cfg.radar.enabled,          true);
    JW::Int  (f, I6, "sendHz",         cfg.radar.send_hz,          true);
    JW::Int  (f, I6, "webFps",         cfg.radar.web_fps,          true);
    JW::Float(f, I6, "radarX",         cfg.radar.radar_x,          true);
    JW::Float(f, I6, "radarY",         cfg.radar.radar_y,          true);
    JW::Float(f, I6, "radarSize",      cfg.radar.radar_size,       true);
    JW::Float(f, I6, "radarScale",     cfg.radar.radar_scale,      true);
    JW::Bool (f, I6, "smallMap",       cfg.radar.small_map_mode,   true);
    JW::Bool (f, I6, "radarAgentIcon", cfg.radar.radar_agent_icon, true);
    JW::Float(f, I6, "radarIconSize",  cfg.radar.radar_icon_size,  false);
    JW::EndObject(f, I4, true);

    JW::BeginObject(f, I4, "misc");
    JW::Bool (f, I6, "enableEsp",          cfg.misc.enable_esp,             true);
    JW::Bool (f, I6, "showOverlayMinimap", cfg.misc.show_overlay_minimap, true);
    JW::Int  (f, I6, "fps",                std::clamp(cfg.misc.fps, 1, 240), true);
    JW::Bool (f, I6, "sniperCrosshair",    cfg.misc.sniper_crosshair,     true);
    JW::Bool (f, I6, "dynamicIsland",      cfg.misc.dynamic_island,       true);
    JW::Float(f, I6, "dynamicIslandOffsetY",
              std::clamp(cfg.misc.dynamic_island_offset_y, -120.0f, 240.0f),
              true);
    JW::Bool (f, I6, "earlyWarning",       cfg.misc.early_warning,        true);
    JW::Int  (f, I6, "coordinateDecryptMode", std::clamp(cfg.misc.coordinate_decrypt_mode, 0, 2), true);
    JW::Int  (f, I6, "coordRange",         std::clamp(cfg.misc.coord_range,  0, 1), false);
    JW::EndObject(f, I4, true);

    JW::BeginObject(f, I4, "weaponSc");
    JW::Float(f, I6, "sc10103", cfg.weapon_sc.sc10103, true);
    JW::Float(f, I6, "sc10201", cfg.weapon_sc.sc10201, true);
    JW::Float(f, I6, "sc10202", cfg.weapon_sc.sc10202, true);
    JW::Float(f, I6, "sc10401", cfg.weapon_sc.sc10401, true);
    JW::Float(f, I6, "sc10403", cfg.weapon_sc.sc10403, true);
    JW::Float(f, I6, "sc10404", cfg.weapon_sc.sc10404, true);
    JW::Float(f, I6, "sc10601", cfg.weapon_sc.sc10601, true);
    JW::Float(f, I6, "sc10602", cfg.weapon_sc.sc10602, true);
    JW::Float(f, I6, "sc10105", cfg.weapon_sc.sc10105, true);
    JW::Float(f, I6, "sc10402", cfg.weapon_sc.sc10402, false);
    JW::EndObject(f, I4, false);

    JW::EndObject(f, "  ", false);

    // Keep sections owned by the Android launcher/UI in the canonical file.
    // The native writer owns only the `native` object above.
    if (!preserved_ui.empty()) {
        std::fprintf(f, ",\n  \"ui\": %s", preserved_ui.c_str());
    }
    if (!preserved_helpers.empty()) {
        std::fprintf(f, ",\n  \"helpers\": %s", preserved_helpers.c_str());
    }
    if (!preserved_identity.empty()) {
        std::fprintf(f, ",\n  \"identity\": %s", preserved_identity.c_str());
    }

    std::fprintf(f, "}\n");
    if (!FlushSyncClose(f)) {
        const int close_errno = errno;
        __android_log_print(ANDROID_LOG_ERROR,
                            "TitanConfig",
                            "config flush/close failed path=%s errno=%d(%s)",
                            tmp_path.c_str(),
                            close_errno, std::strerror(close_errno));
        std::remove(tmp_path.c_str());
        return false;
    }

    // The generated snapshot covers known fields only. Preserve unknown root
    // and nested fields before publishing (including future native.world
    // options); do not let a spike-panel drag erase launcher extensions.
    std::string generated_json;
    std::string merged_json;
    if (!LoadTextFile(tmp_path.c_str(), generated_json) ||
        !MergeRuntimeSnapshotJson(launcher_json, generated_json, merged_json)) {
        __android_log_print(ANDROID_LOG_ERROR, "TitanConfig", "snapshot merge failed; live config untouched");
        std::remove(tmp_path.c_str());
        return false;
    }
    FILE* merged_file = std::fopen(tmp_path.c_str(), "wb");
    if (!merged_file) {
        std::remove(tmp_path.c_str());
        return false;
    }
    const bool merged_written = std::fwrite(merged_json.data(), 1, merged_json.size(), merged_file) == merged_json.size();
    const bool merged_closed = FlushSyncClose(merged_file);
    if (!merged_written || !merged_closed) {
        std::remove(tmp_path.c_str());
        return false;
    }
    ::chmod(tmp_path.c_str(), 0644);
    // 仅当旧 live 已确认完整时才轮换 .bak。live 缺失/损坏时，当前 .bak 可能是
    // 唯一可恢复副本，绝不能先删掉再把坏 live 链过去。
    const std::string bak_path = std::string(effective_path) + ".bak";
    if (live_config_state == ConfigFileReadState::Valid) {
        if (!ReplaceWithHardLinkAtomically(effective_path, bak_path)) {
            const int backup_errno = errno;
            // 原子替换失败时旧 .bak 仍在；live 也从未被移动，可继续提交新 live。
            __android_log_print(ANDROID_LOG_WARN,
                                "TitanConfig",
                                "backup rotate %s -> %s failed errno=%d(%s)",
                                effective_path, bak_path.c_str(), backup_errno,
                                std::strerror(backup_errno));
        }
    } else if (live_config_state == ConfigFileReadState::Malformed) {
        const std::string corrupt_path = std::string(effective_path) + ".corrupt";
        if (!ReplaceWithHardLinkAtomically(effective_path, corrupt_path)) {
            const int corrupt_errno = errno;
            __android_log_print(ANDROID_LOG_WARN,
                                "TitanConfig",
                                "corrupt snapshot %s -> %s failed errno=%d(%s); continuing recovery",
                                effective_path, corrupt_path.c_str(), corrupt_errno,
                                std::strerror(corrupt_errno));
        }
    }
    if (std::rename(tmp_path.c_str(), effective_path) == 0) {
        ::chmod(effective_path, 0644);
        return true;
    }

    // rename 失败：live 未被移动，原样保留，无需从 .bak 还原（硬链接方案下 live 从不消失）。
    const int rename_errno = errno;
    __android_log_print(ANDROID_LOG_ERROR,
                        "TitanConfig",
                        "rename %s -> %s failed errno=%d(%s); live config left untouched",
                        tmp_path.c_str(), effective_path, rename_errno,
                        std::strerror(rename_errno));
    (void)std::remove(tmp_path.c_str());
    return false;
}


} // namespace titan::codv
