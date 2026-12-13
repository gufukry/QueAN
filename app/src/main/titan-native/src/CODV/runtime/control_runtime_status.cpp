#include "control_runtime_status.h"

#include <mutex>

namespace titan::codv {
namespace {

std::mutex g_status_mutex;
ControlRuntimeStatus g_status{};

} // namespace

ControlRuntimeStatus GetControlRuntimeStatusSnapshot() {
    std::lock_guard<std::mutex> lock(g_status_mutex);
    return g_status;
}

void UpdateControlRuntimeStatus(const std::function<void(ControlRuntimeStatus&)>& update) {
    std::lock_guard<std::mutex> lock(g_status_mutex);
    update(g_status);
}

void UpdateControlRuntimeSaveStatus(bool ok, uint64_t save_ms) {
    UpdateControlRuntimeStatus([&](ControlRuntimeStatus& status) {
        status.last_save_ok = ok;
        status.last_save_ms = save_ms;
    });
}

void ResetControlRuntimeStatus(uint64_t update_ms) {
    std::lock_guard<std::mutex> lock(g_status_mutex);
    const bool last_save_ok = g_status.last_save_ok;
    const uint64_t last_save_ms = g_status.last_save_ms;
    g_status = ControlRuntimeStatus{};
    g_status.last_save_ok = last_save_ok;
    g_status.last_save_ms = last_save_ms;
    g_status.last_update_ms = update_ms;
}

} // namespace titan::codv
