#pragma once

#include <cstdint>

// The supplied provider's optional diagnostics target an unrelated app path.
// Keep the algorithm and its diagnostic call sites intact without enabling
// per-actor disk I/O in WBC's reader hot path.
namespace codv::top_pro::render_diagnostics {
inline void Record(std::uint64_t, const char*, const char*, const char*, ...) {}
} // namespace codv::top_pro::render_diagnostics
