#pragma once

#include "../state/cheat_state.h"

namespace titan::codv {

inline bool ChannelNeedsTouch(EInputChannelMode mode) {
    return mode == EInputChannelMode::DriverTouch ||
           mode == EInputChannelMode::WriteTouch ||
           mode == EInputChannelMode::Auto ||
           mode == EInputChannelMode::Both;
}

inline bool InputChannelsNeedTouch(const InputChannelConfig& input) {
    return ChannelNeedsTouch(input.aim) || ChannelNeedsTouch(input.recoil) ||
           ChannelNeedsTouch(input.trigger);
}

// Explicit UI action only. Loading a disabled route must not silently enable it.
// click_mode is the legacy value consumed by the trigger FSM; update both views.
inline void SelectTriggerTouchOutput(CheatConfig& config, bool enabled) {
    config.input.trigger = enabled ? EInputChannelMode::DriverTouch
                                   : EInputChannelMode::Disabled;
    config.trigger.click_mode = enabled ? 0 : 2;
}

} // namespace titan::codv
