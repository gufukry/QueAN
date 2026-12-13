#include "base_rw.h"

#include "Android_driver/kernel_driver.h"
#include "Android_driver/paradise_api.h"
#include "Android_driver/rt_hook_no_buffer.h"
#include "../../runtime/native_diagnostics.h"

#include <algorithm>
#include <memory>
#include <mutex>

#ifdef __ANDROID__
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace {

std::mutex g_target_init_mutex;

struct ParadiseSession {
    std::shared_ptr<paradise_driver> active;

    static std::shared_ptr<paradise_driver> Create() {
        titan::diagnostics::Log("memory.paradise.session.create.begin");
        auto result = std::shared_ptr<paradise_driver>(new paradise_driver(),
            [](paradise_driver* session) {
                titan::diagnostics::Log("memory.paradise.session.close.begin");
                delete session;
                // SDK destruction closes its fd. The supplied 631 KO clears
                // GLOBAL touch state on any fd release, including a losing CAS
                // candidate or a retired reader session. Notify only after the
                // actual close (in-flight shared_ptr readers may delay it).
                titan::driver::NotifyParadiseMemorySessionClosed();
                titan::diagnostics::Log("memory.paradise.session.close.end");
            });
        titan::diagnostics::Log("memory.paradise.session.create.end", "target_probe_follows");
        return result;
    }

    std::shared_ptr<paradise_driver> get() const {
        return std::atomic_load_explicit(&active, std::memory_order_acquire);
    }

    std::shared_ptr<paradise_driver> renew() {
        auto fresh = Create();
        std::atomic_store_explicit(&active, fresh, std::memory_order_release);
        return fresh;
    }

    std::shared_ptr<paradise_driver> ensure() {
        auto current = get();
        if (current) return current;

        auto fresh = Create();
        std::shared_ptr<paradise_driver> expected;
        if (std::atomic_compare_exchange_strong_explicit(
                &active, &expected, fresh,
                std::memory_order_release,
                std::memory_order_acquire)) {
            return fresh;
        }
        return expected;
    }

    void reset() {
        std::atomic_store_explicit(
            &active, std::shared_ptr<paradise_driver>{},
            std::memory_order_release);
    }

    bool read(uintptr_t addr, void* buffer, size_t size) {
        const auto driver = get();
        return driver && driver->read(addr, buffer, size);
    }

    bool write(uintptr_t, void*, size_t) {
        return false;
    }

    uintptr_t getModuleBase(const char* name) {
        const auto driver = get();
        return driver ? driver->get_module_base(name) : 0;
    }

    int getPidByName(const char* name) {
        const auto driver = ensure();
        return driver ? driver->get_pid(name) : 0;
    }
};

} // namespace

std::atomic<uint64_t> BaseRW::s_target_state{0};

struct BaseRW::Impl {
    std::atomic<uint64_t> initialized_target{0};
    std::atomic<titan::driver::KernelDriverKind> initialized_kind{
        titan::driver::KernelDriverKind::None};
    ParadiseSession paradise;

    bool target_ready(uint64_t target, titan::driver::KernelDriverKind kind) const {
        const int pid = static_cast<int>(static_cast<uint32_t>(target));
        return pid > 0 &&
            initialized_target.load(std::memory_order_acquire) == target &&
            initialized_kind.load(std::memory_order_acquire) == kind;
    }

    bool initialize_target_locked(uint64_t target,
                                  titan::driver::KernelDriverKind kind) {
        const int pid = static_cast<int>(static_cast<uint32_t>(target));
        if (pid <= 0) return false;
        if (target_ready(target, kind)) return true;
        // Only the slow initialization path, under g_target_init_mutex; never
        // log per read/write once this target generation is initialized.
        static titan::diagnostics::AttemptState state;
        titan::diagnostics::Attempt attempt(state, "memory.target.init",
                                            titan::driver::DriverKindName(kind), pid);

        if (kind == titan::driver::KernelDriverKind::RtHookNoBuffer) {
            paradise.reset();
            if (!titan::driver::rt_no_buffer::client.connect()) {
                attempt.Finish(false, errno, "rt_no_buffer_not_connected");
                return false;
            }
            initialized_kind.store(kind, std::memory_order_release);
            initialized_target.store(target, std::memory_order_release);
            attempt.Finish(true, 0);
            return true;
        }
        if (kind != titan::driver::KernelDriverKind::Paradise) {
            attempt.Finish(false, 0, "unsupported_backend");
            return false;
        }

        const int previous_pid = static_cast<int>(static_cast<uint32_t>(
            initialized_target.load(std::memory_order_acquire)));
        const auto previous_kind = initialized_kind.load(std::memory_order_acquire);
        auto session = paradise.get();
        // An unbound process-lookup session is already usable; replacing it on
        // its first read needlessly closes an fd and tears down global touch.
        if (!session ||
            (previous_kind != titan::driver::KernelDriverKind::None && previous_kind != kind) ||
            (previous_pid != 0 && previous_pid != pid)) {
            session = paradise.renew();
        }
        session->initialize(pid);
        int alive = 0;
        if (!session->is_process_alive(pid, &alive) || alive == 0) {
            attempt.Finish(false, errno, "paradise_target_not_alive");
            return false;
        }
        initialized_kind.store(kind, std::memory_order_release);
        initialized_target.store(target, std::memory_order_release);
        attempt.Finish(true, 0);
        return true;
    }

    bool ensure_target(uint64_t target, titan::driver::KernelDriverKind kind) {
        if (target_ready(target, kind)) return true;
        std::lock_guard<std::mutex> lock(g_target_init_mutex);
        if (BaseRW::s_target_state.load(std::memory_order_acquire) != target) return false;
        return initialize_target_locked(target, kind);
    }
};
BaseRW::BaseRW() : impl_(std::make_unique<Impl>()) {}

BaseRW::~BaseRW() = default;

void BaseRW::set_pid(int pid) {
    set_global_pid(pid);
}

void BaseRW::set_global_pid(int pid) {
    std::lock_guard<std::mutex> lock(g_target_init_mutex);
    uint64_t current = s_target_state.load(std::memory_order_relaxed);
    uint32_t generation = static_cast<uint32_t>(current >> 32) + 1;
    if (generation == 0) generation = 1;
    const uint64_t next = (static_cast<uint64_t>(generation) << 32) |
        static_cast<uint32_t>(pid > 0 ? pid : 0);
    s_target_state.store(next, std::memory_order_release);
    titan::driver::SetKernelDriverTargetPid(pid > 0 ? pid : 0);
}

bool BaseRW::readv(uintptr_t address, void* buffer, size_t size) {
    const uint64_t target = s_target_state.load(std::memory_order_acquire);
    const int pid = static_cast<int>(static_cast<uint32_t>(target));
    const auto kind = titan::driver::GetKernelDriverKind();
    if (pid <= 0 || address == 0 || buffer == nullptr || size == 0 ||
        !impl_->ensure_target(target, kind) ||
        s_target_state.load(std::memory_order_acquire) != target) {
        return false;
    }

    if (kind == titan::driver::KernelDriverKind::RtHookNoBuffer) {
        return titan::driver::rt_no_buffer::client.read(pid, address, buffer, size);
    }
    return kind == titan::driver::KernelDriverKind::Paradise &&
        impl_->paradise.read(address, buffer, size);
}

bool BaseRW::writev(uintptr_t address, void* buffer, size_t size) {
    const uint64_t target = s_target_state.load(std::memory_order_acquire);
    const int pid = static_cast<int>(static_cast<uint32_t>(target));
    const auto kind = titan::driver::GetKernelDriverKind();
    if (pid <= 0 || address == 0 || buffer == nullptr || size == 0 ||
        !impl_->ensure_target(target, kind) ||
        s_target_state.load(std::memory_order_acquire) != target) {
        return false;
    }

    if (kind == titan::driver::KernelDriverKind::RtHookNoBuffer) {
        return titan::driver::rt_no_buffer::client.write(pid, address, buffer, size);
    }
    return false;
}

uintptr_t BaseRW::get_module_base(const char* module) {
    const uint64_t target = s_target_state.load(std::memory_order_acquire);
    const int pid = static_cast<int>(static_cast<uint32_t>(target));
    const auto kind = titan::driver::GetKernelDriverKind();
    if (pid <= 0 || module == nullptr || !impl_->ensure_target(target, kind) ||
        s_target_state.load(std::memory_order_acquire) != target) {
        return 0;
    }

    if (kind == titan::driver::KernelDriverKind::RtHookNoBuffer) {
        return titan::driver::rt_no_buffer::client.module_base(pid, module);
    }
    return kind == titan::driver::KernelDriverKind::Paradise
        ? impl_->paradise.getModuleBase(module)
        : 0;
}

bool BaseRW::readv_physx(int pid, uintptr_t address, void* buffer, size_t size) {
    if (pid <= 0 || pid != GetPid() || address == 0 || buffer == nullptr || size == 0) {
        return false;
    }

    auto* output = static_cast<unsigned char*>(buffer);
    size_t remaining = size;
    while (remaining > 0) {
        const size_t page_offset = static_cast<size_t>(address & (kPageSize - 1));
        const size_t chunk = std::min(remaining, kPageSize - page_offset);
        if (!readv(address, output, chunk)) return false;
        address += chunk;
        output += chunk;
        remaining -= chunk;
    }
    return true;
}

bool BaseRW::IsProcessCmdline(int pid, const char* package_name) {
#ifdef __ANDROID__
    if (pid <= 0 || package_name == nullptr || package_name[0] == '\0') return false;

    char path[128]{};
    std::snprintf(path, sizeof(path), "/proc/%d/cmdline", pid);
    const int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return false;

    char cmdline[256]{};
    const ssize_t count = ::read(fd, cmdline, sizeof(cmdline) - 1);
    close(fd);
    if (count <= 0) return false;

    cmdline[count] = '\0';
    const size_t package_length = std::strlen(package_name);
    return std::strncmp(cmdline, package_name, package_length) == 0 &&
        (cmdline[package_length] == '\0' || cmdline[package_length] == ':');
#else
    (void)pid;
    (void)package_name;
    return false;
#endif
}

uint64_t BaseRW::GetProcessStartTime(int pid) {
#ifdef __ANDROID__
    if (pid <= 0) return 0;

    char path[128]{};
    std::snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    const int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return 0;

    char stat_buffer[768]{};
    const ssize_t count = ::read(fd, stat_buffer, sizeof(stat_buffer) - 1);
    close(fd);
    if (count <= 0) return 0;
    stat_buffer[count] = '\0';

    const char* fields = std::strrchr(stat_buffer, ')');
    if (fields == nullptr) return 0;
    ++fields;
    while (*fields == ' ') ++fields;

    for (int field = 3; field <= 21; ++field) {
        while (*fields != '\0' && *fields != ' ') ++fields;
        while (*fields == ' ') ++fields;
        if (*fields == '\0') return 0;
    }

    char* end = nullptr;
    const unsigned long long start_time = std::strtoull(fields, &end, 10);
    return end != fields ? static_cast<uint64_t>(start_time) : 0;
#else
    (void)pid;
    return 0;
#endif
}

namespace {

int FindProcessByProc(const char* package_name) {
#ifdef __ANDROID__
    if (package_name == nullptr || package_name[0] == '\0') return 0;

    DIR* proc = opendir("/proc");
    if (proc == nullptr) return 0;

    int found_pid = 0;
    while (dirent* entry = readdir(proc)) {
        const char* name = entry->d_name;
        if (name == nullptr || name[0] == '\0') continue;

        bool numeric = true;
        for (const char* cursor = name; *cursor != '\0'; ++cursor) {
            if (!std::isdigit(static_cast<unsigned char>(*cursor))) {
                numeric = false;
                break;
            }
        }
        if (!numeric) continue;

        const int pid = std::atoi(name);
        if (BaseRW::IsProcessCmdline(pid, package_name)) {
            found_pid = pid;
            break;
        }
    }

    closedir(proc);
    return found_pid;
#else
    (void)package_name;
    return 0;
#endif
}

} // namespace

int BaseRW::find_process(const char* package_name) {
    const auto kind = titan::driver::GetKernelDriverKind();
    if (kind == titan::driver::KernelDriverKind::RtHookNoBuffer) {
        // 604 is not a supported PID lookup in this supplied family.
        return FindProcessByProc(package_name);
    }
    const int pid = impl_->paradise.getPidByName(package_name);
    if (pid > 0) return pid;
    return FindProcessByProc(package_name);
}
