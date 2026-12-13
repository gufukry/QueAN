#pragma once
#include "config_json.h"
#include "json_writer.h"
#include "../state/cheat_state.h"

namespace titan::codv {
// Shared with host persistence tests; keep the mask width identical to the UI/runtime.
inline void ReadAimPartsConfig(const std::string& json, const std::string& prefix,
                               AimWeaponCheats& aim) {
    aim.aim_parts = ReadClampedIntConfigAny(json, {prefix + ".aimParts"},
                                          aim.aim_parts, -1, kAimPartsMask);
}

inline void WriteAimPartsConfig(FILE* file, const char* indent, const AimWeaponCheats& aim) {
    JW::Int(file, indent, "aimParts", SelectedAimParts(aim), true);
}
} // namespace titan::codv
