#pragma once

#include <cstdint>

namespace titan::diagnostics {

// Call once at main entry, before starting workers. Files stay open until exit.
void Initialize() noexcept;
// Not signal-safe. event must be a string literal (also used as a breadcrumb).
void Log(const char* event, const char* format, ...) noexcept
    __attribute__((format(printf, 2, 3)));
// Keep -Wformat-security enabled: some NDK Clang versions do not consider a
// default format argument a literal at one-argument call sites.
inline void Log(const char* event) noexcept { Log(event, "%s", ""); }
void SetStage(const char* literal) noexcept;
void SetDriver(const char* literal) noexcept;
void SnapshotMappings() noexcept;

// State belongs to a single call site, protected by that site's existing lock.
// This does not throttle/retry the driver operation, only its diagnostic output.
struct AttemptState {
    uint64_t count = 0;
    uint64_t next_log_ms = 0;
    int last_result = -1;
    int last_error = 0;
    int last_pid = -1;
    const char* last_backend = nullptr;
};

class Attempt {
public:
    Attempt(AttemptState& state, const char* stage, const char* backend,
            int target_pid, bool active = true) noexcept;
    ~Attempt();
    void Finish(bool ok, int operation_errno, const char* detail = "") noexcept;
    Attempt(const Attempt&) = delete;
    Attempt& operator=(const Attempt&) = delete;
private:
    AttemptState& state_;
    const char* stage_;
    const char* backend_;
    int pid_;
    uint64_t start_ms_ = 0;
    bool active_;
    bool emitted_begin_ = false;
    bool finished_ = false;
};

} // namespace titan::diagnostics
