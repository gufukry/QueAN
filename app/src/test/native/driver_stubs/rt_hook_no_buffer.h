#pragma once
// Service tests use this substitute, never the production ioctl transport.
#include "paradise_api.h"
namespace fake {
inline bool rt_connect_ok = true, rt_gyro_ok = true, rt_last_gyro_enable = false;
inline int rt_connect_calls = 0, rt_gyro_calls = 0, rt_guard_calls = 0;
}
namespace titan::driver::rt_no_buffer {
struct Client {
    bool connect() { ++fake::rt_connect_calls; return fake::rt_connect_ok; }
    bool gyro(float x, float y, float, bool enabled) {
        ++fake::rt_gyro_calls;
        fake::rt_last_gyro_enable = enabled;
        const bool sent = fake::SendGyro(4, x, y, enabled);
        return sent && fake::rt_gyro_ok;
    }
    void disconnect() {}
};
inline Client client;
inline void InstallTerminationGuard() { ++fake::rt_guard_calls; }
}
