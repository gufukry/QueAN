#pragma once
#include "json.hpp"
#include <string>

namespace titan::codv {
// Called only by the background config writer while holding the existing
// cross-process lock. Generated fields win; unknown/future fields survive.
inline bool MergeRuntimeSnapshotJson(const std::string& previous,
                                     const std::string& generated,
                                     std::string& merged) {
    auto root = nlohmann::json::parse(previous.empty() ? "{}" : previous, nullptr, false);
    auto owned = nlohmann::json::parse(generated, nullptr, false);
    if (!root.is_object() || !owned.is_object()) return false;
    root.update(owned, true);
    merged = root.dump(2) + '\n';
    return true;
}
} // namespace titan::codv
