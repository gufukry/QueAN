#include "volume_key_monitor.h"

#include <android/log.h>

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <string>
#include <system_error>
#include <vector>

namespace titan::runtime {
namespace {

bool TestBit(const uint8_t* bits, int bit) {
    return bits != nullptr && bit >= 0 &&
           (bits[bit / 8] & (1u << (bit % 8))) != 0;
}

bool IsEventDeviceName(const char* name) {
    if (name == nullptr || std::strncmp(name, "event", 5) != 0 || name[5] == '\0') {
        return false;
    }
    for (const char* p = name + 5; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') {
            return false;
        }
    }
    return true;
}

bool SupportsVolumeKeys(int fd) {
    uint8_t event_bits[(EV_MAX / 8) + 1] = {};
    if (ioctl(fd, EVIOCGBIT(0, sizeof(event_bits)), event_bits) < 0 ||
        !TestBit(event_bits, EV_KEY)) {
        return false;
    }

    uint8_t key_bits[(KEY_MAX / 8) + 1] = {};
    return ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(key_bits)), key_bits) >= 0 &&
           (TestBit(key_bits, KEY_VOLUMEUP) || TestBit(key_bits, KEY_VOLUMEDOWN));
}

std::vector<int> OpenVolumeKeyDevices() {
    std::vector<int> devices;
    DIR* directory = opendir("/dev/input");
    if (directory == nullptr) {
        return devices;
    }
    while (dirent* entry = readdir(directory)) {
        if (!IsEventDeviceName(entry->d_name)) {
            continue;
        }
        const std::string path = std::string("/dev/input/") + entry->d_name;
        const int fd = open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) {
            continue;
        }
        if (SupportsVolumeKeys(fd)) {
            devices.push_back(fd);
        } else {
            close(fd);
        }
    }
    closedir(directory);
    return devices;
}

void CloseAll(std::vector<int>& fds) {
    for (int& fd : fds) {
        if (fd >= 0) {
            close(fd);
            fd = -1;
        }
    }
}

}  // namespace

VolumeKeyMonitor::VolumeKeyMonitor(std::atomic<bool>& menu_visible)
    : menu_visible_(menu_visible) {}

VolumeKeyMonitor::~VolumeKeyMonitor() {
    Stop();
}

bool VolumeKeyMonitor::Start() {
    if (running_.exchange(true, std::memory_order_acq_rel)) {
        return true;
    }
    stop_fd_ = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    if (stop_fd_ < 0) {
        running_.store(false, std::memory_order_release);
        __android_log_print(ANDROID_LOG_WARN, "TitanVolume",
                            "eventfd creation failed errno=%d", errno);
        return false;
    }
    try {
        thread_ = std::thread(&VolumeKeyMonitor::Run, this);
    } catch (const std::system_error& error) {
        __android_log_print(ANDROID_LOG_WARN, "TitanVolume",
                            "thread creation failed: %s", error.what());
        close(stop_fd_);
        stop_fd_ = -1;
        running_.store(false, std::memory_order_release);
        return false;
    }
    return true;
}

void VolumeKeyMonitor::Stop() {
    if (!running_.exchange(false, std::memory_order_acq_rel)) {
        if (thread_.joinable()) {
            thread_.join();
        }
        return;
    }
    if (stop_fd_ >= 0) {
        const uint64_t signal = 1;
        (void)write(stop_fd_, &signal, sizeof(signal));
    }
    if (thread_.joinable()) {
        thread_.join();
    }
    if (stop_fd_ >= 0) {
        close(stop_fd_);
        stop_fd_ = -1;
    }
}

void VolumeKeyMonitor::Run() {
    std::vector<int> devices = OpenVolumeKeyDevices();
    if (devices.empty()) {
        __android_log_print(ANDROID_LOG_WARN, "TitanVolume",
                            "no /dev/input volume key device found");
    }

    const int epoll_fd = epoll_create1(EPOLL_CLOEXEC);
    if (epoll_fd < 0) {
        __android_log_print(ANDROID_LOG_WARN, "TitanVolume",
                            "epoll_create1 failed errno=%d", errno);
        CloseAll(devices);
        return;
    }

    epoll_event stop_event{};
    stop_event.events = EPOLLIN;
    stop_event.data.fd = stop_fd_;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, stop_fd_, &stop_event) != 0) {
        __android_log_print(ANDROID_LOG_WARN, "TitanVolume",
                            "failed to register stop event errno=%d", errno);
        close(epoll_fd);
        CloseAll(devices);
        return;
    }

    for (int& fd : devices) {
        epoll_event input_event{};
        input_event.events = EPOLLIN | EPOLLERR | EPOLLHUP;
        input_event.data.fd = fd;
        if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd, &input_event) != 0) {
            close(fd);
            fd = -1;
        }
    }

    epoll_event events[16]{};
    bool stop_requested = false;
    while (!stop_requested && running_.load(std::memory_order_acquire)) {
        const int ready = epoll_wait(epoll_fd, events, 16, -1);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            __android_log_print(ANDROID_LOG_WARN, "TitanVolume",
                                "epoll_wait failed errno=%d", errno);
            break;
        }
        for (int i = 0; i < ready; ++i) {
            const int fd = events[i].data.fd;
            if (fd == stop_fd_) {
                stop_requested = true;
                break;
            }
            if ((events[i].events & (EPOLLERR | EPOLLHUP)) != 0) {
                (void)epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, nullptr);
                continue;
            }
            while (true) {
                input_event event{};
                const ssize_t bytes = read(fd, &event, sizeof(event));
                if (bytes == static_cast<ssize_t>(sizeof(event))) {
                    if (event.type == EV_KEY && event.value == 1) {
                        if (event.code == KEY_VOLUMEUP) {
                            menu_visible_.store(true, std::memory_order_release);
                        } else if (event.code == KEY_VOLUMEDOWN) {
                            menu_visible_.store(false, std::memory_order_release);
                        }
                    }
                    continue;
                }
                if (bytes < 0 && errno == EINTR) {
                    continue;
                }
                break;
            }
        }
    }

    close(epoll_fd);
    CloseAll(devices);
}

}  // namespace titan::runtime
