#pragma once

#include "config_json.h"

#include "../state/cheat_state.h"
#include "Android_driver/kernel_driver.h"

#include <string>

namespace titan::codv {

struct TitanRuntimeConfig {
    bool esp_enabled = true;
    bool draw_box = true;
    bool draw_bone = true;
    bool draw_health = true;
    bool draw_armor = true;
    bool draw_ammo = false;
    bool draw_head_icon = true;
    bool draw_weapon_icon = true;
    bool draw_weapon_text = false;
    bool draw_player_name = true;
    bool draw_ai_label = true;
    bool draw_distance = true;
    bool aim_enabled = false;
    bool kernel_touch_enabled = false;
    bool kernel_gyro_enabled = false;
    bool cover_color_enabled = true;
    std::string aim_move_mode;
    std::string recoil_move_mode;
    std::string tap_mode;
    std::string raw_json;
};

inline constexpr int kPhysxRefreshIntervalMinMs = 100;
inline constexpr int kPhysxRefreshIntervalMaxMs = 1000;

const char* DefaultRuntimeConfigPath();
const char* TitanRootPath();
bool EnsureTitanResourceContract();
TitanRuntimeConfig LoadRuntimeConfig();
void ApplyRuntimeConfig(const TitanRuntimeConfig& runtime, CheatConfig& out);

// Driver-aware channel normalization. Soft-remap only: preserve user choice
// across drivers; remap write_touch ↔ driver_touch when unsupported.
// Capability matrix: KernelDriverHasKernelGyro / RequiresDedicatedTouch /
// UsesSystemTouchByDefault / UsesSystemGyroByDefault.
enum class EChannelRole { Aim, Recoil, Trigger };
EInputChannelMode NormalizeInputChannelForRole(
    EInputChannelMode mode,
    EChannelRole role,
    titan::driver::KernelDriverKind kind);
EInputChannelMode NormalizeInputChannelForRole(EInputChannelMode mode, EChannelRole role);
EInputChannelMode NormalizeAimInputChannel(EInputChannelMode mode);
EInputChannelMode NormalizeRecoilInputChannel(EInputChannelMode mode);
EInputChannelMode NormalizeTriggerInputChannel(EInputChannelMode mode);

} // namespace titan::codv
