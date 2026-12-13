#include "native_launch_config.h"

#include "runtime_config.h"

#include <android/log.h>

#include <charconv>
#include <cctype>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>

namespace titan::runtime {
namespace {

constexpr const char* kUniqueRuntimeConfigPath = "/data/adb/WBC/wbc_config.json";
constexpr const char* kUnsetMoveValue = "__titan_unset__";

std::string NormalizeValue(std::string value) {
    for (char& ch : value) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return value;
}

bool IsBothMoveValue(const std::string& value) {
    const std::string mode = NormalizeValue(value);
    return mode == "both" || mode == "all" || mode == "3";
}

bool IsAutoMoveValue(const std::string& value) {
    const std::string mode = NormalizeValue(value);
    return mode == "auto" || mode == "automatic";
}

bool IsTouchMoveValue(const std::string& value) {
    const std::string mode = NormalizeValue(value);
    return mode == "touch" || mode == "orange_touch" || mode == "write_touch" ||
           mode == "driver_touch" || mode == "kernel_touch" || mode == "system_touch" ||
           IsAutoMoveValue(mode) || IsBothMoveValue(mode);
}

bool IsWriteTouchMoveValue(const std::string& value) {
    const std::string mode = NormalizeValue(value);
    return mode == "write_touch" || mode == "system_touch";
}

bool IsGyroMoveValue(const std::string& value) {
    const std::string mode = NormalizeValue(value);
    return mode == "gyro" || IsAutoMoveValue(mode) || IsBothMoveValue(mode);
}

bool IsConfiguredMoveValue(const std::string& value) {
    return value != kUnsetMoveValue;
}

bool AimMoveSupportsGyroForDriver(driver::KernelDriverKind kind) {
    return driver::KernelDriverHasKernelGyro(kind) ||
           driver::KernelDriverUsesSystemGyroByDefault(kind);
}

std::string DefaultAimMoveValueForDriver(driver::KernelDriverKind) {
    return "gyro";
}
std::string NormalizeAimMoveValueForDriver(std::string value,
                                           driver::KernelDriverKind kind) {
    const std::string mode = NormalizeValue(std::move(value));
    if (mode == "disabled" || mode == "off" || mode == "false" || mode == "0") {
        return "disabled";
    }
    if (IsBothMoveValue(mode) || IsAutoMoveValue(mode)) {
        return mode;
    }
    if (IsWriteTouchMoveValue(mode)) {
        return driver::KernelDriverUsesSystemTouchByDefault(kind)
            ? "write_touch"
            : "gyro";
    }
    return mode;
}
void ApplyConfigFile(NativeLaunchConfig& config) {
    std::string json;
    if (!codv::LoadTextFile(kUniqueRuntimeConfigPath, json)) {
        __android_log_print(ANDROID_LOG_WARN, "TitanDriver",
                            "config not found or empty: %s", kUniqueRuntimeConfigPath);
        return;
    }

    config.block_recording = codv::ReadBoolConfig(
        json,
        "native.surface.skipScreenshot",
        codv::ReadBoolConfig(json, "skipScreenshot", config.block_recording));
    config.mirror_display_enabled = codv::ReadBoolConfigAny(
        json,
        {"native.surface.mirrorDisplay", "mirrorDisplay"},
        config.mirror_display_enabled);

    const std::string recording = NormalizeValue(codv::ReadStringConfig(
        json,
        "native.recording",
        codv::ReadStringConfig(json, "recording", "").c_str()));
    if (recording == "block") {
        config.block_recording = true;
    } else if (recording == "allow") {
        config.block_recording = false;
    }

    const std::string renderer = NormalizeValue(codv::ReadStringConfig(
        json,
        "native.renderer",
        codv::ReadStringConfig(json, "renderer", "").c_str()));
    if (renderer == "opengl") {
        config.graphics_api = GraphicsManager::OPENGL;
    } else if (renderer == "vulkan") {
        config.graphics_api = GraphicsManager::VULKAN;
    }

    config.radar_enabled = codv::ReadBoolConfig(json, "native.radar.enabled", false);

    const std::string driver_kind = NormalizeValue(codv::ReadStringConfig(
        json, "native.driver.kind", "paradise"));
    if (!driver::TryParseDriverKindString(driver_kind, config.driver)) {
        config.driver.kind = driver::KernelDriverKind::Paradise;
    }
    config.driver.use_system_touch =
        driver::KernelDriverUsesSystemTouchByDefault(config.driver.kind);
    config.driver.use_system_gyro =
        driver::KernelDriverUsesSystemGyroByDefault(config.driver.kind);
    config.driver.touch_method = codv::ReadIntConfig(
        json, "native.driver.touchMethod", config.driver.touch_method);
    config.driver.gyro_method = codv::ReadIntConfig(
        json, "native.driver.gyroMethod", config.driver.gyro_method);
    config.driver.touch_slot = codv::ReadIntConfig(
        json, "native.driver.touchSlot", config.driver.touch_slot);
    config.driver = driver::NormalizeKernelDriverConfig(config.driver);

    std::string aim_move = codv::ReadStringConfigAny(
        json, {"native.touch.aimMove", "aimMove"}, kUnsetMoveValue);
    std::string recoil_move = codv::ReadStringConfigAny(
        json, {"native.touch.recoilMove", "recoilMove"}, kUnsetMoveValue);
    std::string tap_mode = codv::ReadStringConfigAny(
        json, {"native.touch.tapMode", "tapMode"}, kUnsetMoveValue);
    const bool has_apk_move_config =
        IsConfiguredMoveValue(aim_move) ||
        IsConfiguredMoveValue(recoil_move) ||
        IsConfiguredMoveValue(tap_mode);
    if (has_apk_move_config) {
        aim_move = IsConfiguredMoveValue(aim_move)
            ? NormalizeAimMoveValueForDriver(std::move(aim_move), config.driver.kind)
            : "disabled";
        if (!IsConfiguredMoveValue(recoil_move)) {
            recoil_move = "auto";
        }
        if (!IsConfiguredMoveValue(tap_mode)) {
            tap_mode = "disabled";
        }
        config.driver.enable_touch =
            IsTouchMoveValue(aim_move) ||
            IsTouchMoveValue(recoil_move) ||
            IsTouchMoveValue(tap_mode);
        config.driver.enable_gyro =
            IsGyroMoveValue(aim_move) ||
            IsGyroMoveValue(recoil_move) ||
            IsGyroMoveValue(tap_mode);
    } else {
        config.driver.enable_touch = codv::ReadBoolConfig(
            json, "native.driver.enableTouch", config.driver.enable_touch);
        config.driver.enable_gyro = codv::ReadBoolConfig(
            json, "native.driver.enableGyro", config.driver.enable_gyro);
    }
}

bool ParseIntOption(std::string_view argument,
                    std::string_view prefix,
                    int& destination) {
    if (argument.substr(0, prefix.size()) != prefix) {
        return false;
    }
    const std::string_view value = argument.substr(prefix.size());
    int parsed = 0;
    const auto result = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (value.empty() || result.ec != std::errc{} || result.ptr != value.data() + value.size()) {
        __android_log_print(ANDROID_LOG_WARN, "TitanNative",
                            "ignored invalid integer option: %.*s",
                            static_cast<int>(argument.size()), argument.data());
        return true;
    }
    destination = parsed;
    return true;
}

void ApplyArguments(int argc, char* const argv[], NativeLaunchConfig& config) {
    for (int i = 1; i < argc; ++i) {
        const char* raw_argument = argv[i];
        if (raw_argument == nullptr) {
            continue;
        }
        const std::string_view argument(raw_argument);
        if (argument.substr(0, 9) == "--config=") {
            const std::string_view requested = argument.substr(9);
            if (requested != kUniqueRuntimeConfigPath) {
                __android_log_print(ANDROID_LOG_WARN, "TitanNative",
                                    "ignored non-unique config path: %.*s",
                                    static_cast<int>(requested.size()), requested.data());
            }
        } else if (argument == "--recording=allow" || argument == "--recordable") {
            config.block_recording = false;
        } else if (argument == "--recording=block" || argument == "--anti-record") {
            config.block_recording = true;
        } else if (argument == "--mirror=on") {
            config.mirror_display_enabled = true;
        } else if (argument == "--mirror=off") {
            config.mirror_display_enabled = false;
        } else if (argument == "--renderer=opengl") {
            config.graphics_api = GraphicsManager::OPENGL;
        } else if (argument == "--renderer=vulkan") {
            config.graphics_api = GraphicsManager::VULKAN;
        } else if (ParseIntOption(argument, "--touch-method=", config.driver.touch_method) ||
                   ParseIntOption(argument, "--touch-slot=", config.driver.touch_slot) ||
                   ParseIntOption(argument, "--gyro-method=", config.driver.gyro_method)) {
            continue;
        } else if (argument.substr(0, 9) == "--driver=") {
            const std::string selected(argument.substr(9));
            if (!driver::TryParseDriverKindString(selected, config.driver)) {
                __android_log_print(ANDROID_LOG_WARN, "TitanNative",
                                    "ignored unknown driver: %s", selected.c_str());
            }
        }
    }
}

}  // namespace

NativeLaunchConfig LoadNativeLaunchConfig(int argc, char* const argv[]) {
    NativeLaunchConfig config{};
    ApplyConfigFile(config);
    ApplyArguments(argc, argv, config);
    config.driver = driver::NormalizeKernelDriverConfig(config.driver);
    return config;
}

}  // namespace titan::runtime
