#pragma once

// RT_hook无缓 is not the newer kernel.h backend. Keep its wire layout and
// return semantics separate. Evidence: artifacts/rt-no-buffer-20261011 and
// artifacts/rt-no-buffer-ko-ida-20261011 (23 KO builds + Fuzz client in IDA).
#include <atomic>
#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#ifdef __ANDROID__
#include <csignal>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#endif

namespace titan::driver::rt_no_buffer {

constexpr unsigned long kRead = 601;
constexpr unsigned long kWrite = 602;
constexpr unsigned long kModuleBase = 603;
constexpr unsigned long kGyro = 608;

// 601 resolves one PTE and copies only to the end of that page, then still
// returns 0: a request crossing a 4 KiB boundary comes back silently truncated.
constexpr size_t kPageSize = 4096;

struct CopyMemory {
    int32_t pid;
    uint64_t address;
    void* buffer;
    uint64_t size;
};
struct ModuleBase {
    int32_t pid;
    const char* name;
    uint64_t base;
    // No index field: this protocol copies exactly 24 bytes, not 32.
};
struct GyroCommand {
    int32_t enable;
    uint32_t type_mask;
    float x, y, z;
};
static_assert(sizeof(void*) == 8, "RT no-buffer requires a 64-bit client");
static_assert(sizeof(CopyMemory) == 32 && offsetof(CopyMemory, address) == 8 &&
              offsetof(CopyMemory, buffer) == 16 && offsetof(CopyMemory, size) == 24);
static_assert(sizeof(ModuleBase) == 24 && offsetof(ModuleBase, name) == 8 &&
              offsetof(ModuleBase, base) == 16);
static_assert(sizeof(GyroCommand) == 20 && offsetof(GyroCommand, type_mask) == 4 &&
              offsetof(GyroCommand, x) == 8 && offsetof(GyroCommand, z) == 16);

inline bool ReadProcMaps(int pid, std::string* out) {
#ifdef __ANDROID__
    char path[40];
    std::snprintf(path, sizeof(path), "/proc/%d/maps", pid);
    const int fd = ::open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return false;
    out->clear();
    char chunk[8192];
    ssize_t n;
    while ((n = ::read(fd, chunk, sizeof(chunk))) > 0) out->append(chunk, static_cast<size_t>(n));
    ::close(fd);
    return n == 0 && !out->empty();
#else
    (void)pid;
    (void)out;
    return false;
#endif
}

// Start of the first mapping whose backing-file basename equals `name`,
// which is exactly what 603 reports (first VMA, strcmp on the basename).
inline uintptr_t ModuleBaseFromMaps(const std::string& maps, const char* name, size_t name_len) {
    const auto is_blank = [](char c) { return c == ' ' || c == '\t'; };
    size_t pos = 0;
    while (pos < maps.size()) {
        size_t eol = maps.find('\n', pos);
        if (eol == std::string::npos) eol = maps.size();
        const char* line = maps.data() + pos;
        const size_t len = eol - pos;
        pos = eol + 1;

        size_t i = 0;
        uintptr_t start = 0;
        for (; i < len; ++i) {
            const char c = line[i];
            const int digit = c >= '0' && c <= '9' ? c - '0'
                            : c >= 'a' && c <= 'f' ? c - 'a' + 10
                            : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (digit < 0) break;
            start = (start << 4) | static_cast<uintptr_t>(digit);
        }
        if (i == 0 || i >= len || line[i] != '-') continue;

        // "start-end perms offset dev inode   path": skip five fields.
        for (int field = 0; field < 5 && i < len; ++field) {
            while (i < len && !is_blank(line[i])) ++i;
            while (i < len && is_blank(line[i])) ++i;
        }
        size_t path_len = i < len ? len - i : 0;
        while (path_len && (line[i + path_len - 1] == '\r' || is_blank(line[i + path_len - 1]))) --path_len;
        const char* path = line + i;
        if (!path_len || path[0] != '/') continue;  // file-backed mappings only, like d_path()

        const char* base = path;
        for (size_t k = 0; k < path_len; ++k) {
            if (path[k] == '/') base = path + k + 1;
        }
        if (static_cast<size_t>(path + path_len - base) == name_len &&
            std::memcmp(base, name, name_len) == 0) {
            return start;
        }
    }
    return 0;
}

class Client {
public:
    using Transport = int (*)(int, unsigned long, void*);
    using SelfPid = int (*)();
    using MapsReader = bool (*)(int, std::string*);

    explicit Client(Transport transport = SystemIoctl, SelfPid self_pid = ProcessId,
                    MapsReader maps_reader = ReadProcMaps)
        : transport_(transport), self_pid_(self_pid), maps_reader_(maps_reader) {}

    bool connect() {
        if (ready_.load(std::memory_order_acquire)) return true;
        uint64_t source = 0x6A19D48253B7C0EFull, copied = 0;
        CopyMemory cmd{self_pid_(), reinterpret_cast<uint64_t>(&source), &copied, sizeof(copied)};
        // A successful ioctl without a copy is not proof of a loaded backend.
        errno = 0;
        const bool ok = transport_(0, kRead, &cmd) == 0 && copied == source;
        ready_.store(ok, std::memory_order_release);
        if (!ok && errno == 0) errno = ENODEV;
        return ok;
    }
    bool connected() const { return ready_.load(std::memory_order_acquire); }
    void disconnect() {
        ready_.store(false, std::memory_order_release);
        std::lock_guard<std::mutex> lock(modules_mutex_);
        modules_pid_ = 0;
        modules_.clear();
        kernel_base_used_ = false;
    }

    // PID is part of every request, not mutable shared state. Reader and
    // service threads cannot accidentally rebind one another's requests.
    bool read(int pid, uintptr_t address, void* buffer, size_t size) {
        if (!ValidCopy(pid, address, buffer, size)) {
            errno = EINVAL;
            return false;
        }
        auto* out = static_cast<unsigned char*>(buffer);
        while (size) {
            const size_t room = kPageSize - (address & (kPageSize - 1));
            const size_t chunk = size < room ? size : room;
            CopyMemory cmd{pid, address, out, chunk};
            if (!submit(kRead, &cmd)) {
                std::memset(out, 0, size);
                return false;
            }
            address += chunk;
            out += chunk;
            size -= chunk;
        }
        return true;
    }
    bool write(int pid, uintptr_t address, const void* buffer, size_t size) {
        if (!ValidCopy(pid, address, buffer, size)) {
            errno = EINVAL;
            return false;
        }
        // 602 loops over pages inside the module and succeeds only when every byte landed.
        CopyMemory cmd{pid, address, const_cast<void*>(buffer), size};
        return submit(kWrite, &cmd);
    }

    uintptr_t module_base(int pid, const char* name) {
        if (pid <= 0 || !name || !*name) { errno = EINVAL; return 0; }
        // The module copies a fixed 255 bytes from this pointer. A raw C string
        // near an unmapped page boundary is not a valid request buffer.
        char padded[256]{};
        size_t n = 0;
        while (n < sizeof(padded) && name[n]) ++n;
        if (n >= sizeof(padded)) { errno = ENAMETOOLONG; return 0; }
        std::memcpy(padded, name, n);
        if (!connected()) { errno = ENODEV; return 0; }

        std::lock_guard<std::mutex> lock(modules_mutex_);
        if (modules_pid_ != pid) {
            modules_pid_ = pid;
            modules_.clear();
            kernel_base_used_ = false;
        }
        const auto cached = modules_.find(padded);
        if (cached != modules_.end()) return cached->second;

        uintptr_t base = 0;
        // 603 in the 4.14-5.15 builds calls mmput() without taking an mm reference, so every
        // call costs the game one mm_users. Ask the module once per target, then use maps.
        if (!kernel_base_used_) {
            kernel_base_used_ = true;
            ModuleBase cmd{pid, padded, 0};
            if (submit(kModuleBase, &cmd)) base = cmd.base;  // "not found" is rc 0 with base 0
        }
        if (!base) {
            std::string maps;
            if (maps_reader_ && maps_reader_(pid, &maps)) base = ModuleBaseFromMaps(maps, padded, n);
        }
        if (base) modules_.emplace(padded, base);
        return base;
    }

    bool gyro(float x, float y, float z, bool enabled) {
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
            errno = EINVAL;
            return false;
        }
        if (enabled && terminating_.load(std::memory_order_acquire)) {
            errno = ECANCELED;
            return false;
        }
        GyroCommand cmd{enabled ? 1 : 0, 3u, x, y, z};
        // The module replies with the effective enable state (a failed uprobe
        // registration leaves it at 0), so this catches a rejected enable.
        return submit(kGyro, &cmd) && cmd.enable == (enabled ? 1 : 0);
    }

    // The module keeps the last x/y injected into every sensor event until told
    // otherwise, even after this process is gone. Async-signal-safe: no locks.
    void emergency_gyro_disable() {
        terminating_.store(true, std::memory_order_release);
        for (int attempt = 0; attempt < 2; ++attempt) {
            GyroCommand off{0, 3u, 0.0f, 0.0f, 0.0f};
            (void)transport_(0, kGyro, &off);
            if (attempt == 0) PauseBriefly();  // let an update racing on another thread land first
        }
    }

private:
    static int ProcessId() {
#ifdef __ANDROID__
        return static_cast<int>(getpid());
#else
        return 0;
#endif
    }
    static int SystemIoctl(int fd, unsigned long op, void* arg) {
#ifdef __ANDROID__
        return ioctl(fd, op, arg);
#else
        (void)fd; (void)op; (void)arg;
        errno = ENOSYS;
        return -1;
#endif
    }
    static void PauseBriefly() {
#ifdef __ANDROID__
        const timespec pause{0, 2 * 1000 * 1000};
        nanosleep(&pause, nullptr);
#endif
    }
    static bool ValidCopy(int pid, uintptr_t address, const void* buffer, size_t size) {
        return pid > 0 && address && buffer && size && size <= UINTPTR_MAX - address;
    }
    bool submit(unsigned long op, void* arg) {
        if (!connected()) { errno = ENODEV; return false; }
        errno = 0;
        // Unlike newer Hook assets, this family reports read/write results
        // directly. Never reinterpret ENOTTY/EBADF as success.
        return transport_(0, op, arg) == 0;
    }
    Transport transport_;
    SelfPid self_pid_;
    MapsReader maps_reader_;
    std::atomic<bool> ready_{false};
    std::atomic<bool> terminating_{false};
    std::mutex modules_mutex_;
    int modules_pid_ = 0;
    bool kernel_base_used_ = false;
    std::map<std::string, uintptr_t> modules_;
};

inline Client client;

#ifdef __ANDROID__
inline void OnTerminateSignal(int sig) {
    const int saved_errno = errno;
    client.emergency_gyro_disable();
    errno = saved_errno;
    raise(sig);  // SA_RESETHAND restored the default action, so this still terminates
}
#endif

// WBC is stopped with SIGTERM, which skips ShutdownKernelDriverServices.
inline void InstallTerminationGuard() {
#ifdef __ANDROID__
    static std::once_flag once;
    std::call_once(once, [] {
        struct sigaction action{};
        action.sa_handler = OnTerminateSignal;
        sigemptyset(&action.sa_mask);
        action.sa_flags = SA_RESETHAND;
        for (const int sig : {SIGTERM, SIGINT, SIGHUP}) {
            struct sigaction current{};
            // nohup leaves SIGHUP ignored; keep it that way.
            if (sigaction(sig, nullptr, &current) == 0 && current.sa_handler == SIG_IGN) continue;
            sigaction(sig, &action, nullptr);
        }
    });
#endif
}

} // namespace titan::driver::rt_no_buffer
