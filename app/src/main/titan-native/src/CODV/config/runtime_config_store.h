#pragma once

#include "../state/cheat_state.h"

#include <string>

namespace titan::codv {

bool WriteRuntimeConfigSnapshot(const CheatConfig& config);

// Atomically replace one top-level object while preserving every other
// launcher/native-owned section in the canonical root configuration.
bool UpdateRuntimeConfigTopLevelObject(const char* key,
                                       const std::string& object_json);

} // namespace titan::codv
