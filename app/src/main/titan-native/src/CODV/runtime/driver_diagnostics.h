#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <time.h>

namespace titan::codv {

// Opt-in only: WBC_DRIVER_DIAGNOSTICS=1. No per-frame log traffic in normal
// launches. Each limiter belongs to its calling thread and emits at most
// once every five seconds.
class DriverDiagnosticLimiter {
public:
    bool Due() {
        static const bool enabled = [] {
            const char* value = std::getenv("WBC_DRIVER_DIAGNOSTICS");
            return value && std::strcmp(value, "1") == 0;
        }();
        if (!enabled) return false;
        timespec ts{};
        clock_gettime(CLOCK_MONOTONIC, &ts);
        const uint64_t now = uint64_t(ts.tv_sec) * 1000 + ts.tv_nsec / 1000000;
        if (next_ms_ != 0 && now < next_ms_) return false;
        next_ms_ = now + 5000;
        return true;
    }
private:
    uint64_t next_ms_ = 0;
};

} // namespace titan::codv
