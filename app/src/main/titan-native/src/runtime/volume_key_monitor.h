#pragma once

#include <atomic>
#include <thread>

namespace titan::runtime {

class VolumeKeyMonitor final {
public:
    explicit VolumeKeyMonitor(std::atomic<bool>& menu_visible);
    ~VolumeKeyMonitor();

    VolumeKeyMonitor(const VolumeKeyMonitor&) = delete;
    VolumeKeyMonitor& operator=(const VolumeKeyMonitor&) = delete;

    bool Start();
    void Stop();

private:
    void Run();

    std::atomic<bool>& menu_visible_;
    std::atomic<bool> running_{false};
    int stop_fd_ = -1;
    std::thread thread_;
};

}  // namespace titan::runtime
