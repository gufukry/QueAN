#pragma once
// Test-only substitutes. Never linked into WBC; no ioctl, memory read or input.
#include <cerrno>
#include <cstdint>
#include <vector>

namespace fake {
struct Event { int backend, action, slot, x, y; };
inline std::vector<Event> events;
struct GyroEvent { int backend; float x, y; bool enabled; };
inline std::vector<GyroEvent> gyro_events;
inline bool gyro_ok = true;
inline int gyro_init_calls = 0;
inline bool init_ok = true, event_ok = true, up_ok = true, destroy_ok = true;
inline int init_calls = 0, init_x = 0, init_y = 0, method = -1;
inline int event_errno = EIO;
inline const void* initialized_instance = nullptr;
inline bool Init(int x, int y, const void* instance) {
    ++init_calls; init_x = x; init_y = y; initialized_instance = instance;
    if (!init_ok) errno = ENODEV;
    return init_ok;
}
inline bool Send(int backend, int action, int slot, int x, int y) {
    events.push_back({backend, action, slot, x, y});
    const bool ok = action == 3 ? up_ok : event_ok;
    if (!ok) errno = event_errno;
    return ok;
}
inline bool SendGyro(int backend, float x, float y, bool enabled) {
    gyro_events.push_back({backend, x, y, enabled});
    if (!gyro_ok) errno = EIO;
    return gyro_ok;
}
inline void Reset() {
    events.clear();
    gyro_events.clear();
    gyro_ok = true;
    gyro_init_calls = 0;
    init_ok = event_ok = up_ok = destroy_ok = true;
    init_calls = init_x = init_y = 0; method = -1;
    initialized_instance = nullptr;
    event_errno = EIO;
}
} // namespace fake

constexpr uint32_t PARADISE_GYRO_MASK_ALL = 3;
class paradise_driver {
public:
    void initialize(int) {}
    bool is_process_alive(int, int* alive) { *alive = 1; return true; }
    bool gyro_update(float x, float y, uint32_t = 3, bool enabled = true) {
        return fake::SendGyro(1, x, y, enabled);
    }
    bool touch_init(int x, int y) { return fake::Init(x, y, this); }
    bool touch_down(int slot, int x, int y) {
        return fake::initialized_instance == this && fake::Send(1, 1, slot, x, y);
    }
    bool touch_move(int slot, int x, int y) {
        return fake::initialized_instance == this && fake::Send(1, 2, slot, x, y);
    }
    bool touch_up(int slot) { return fake::Send(1, 3, slot, 0, 0); }
};
