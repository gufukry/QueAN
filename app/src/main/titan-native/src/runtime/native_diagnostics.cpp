#include "native_diagnostics.h"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <functional>
#include <mutex>
#include <signal.h>
#include <string>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/utsname.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>
#include <vector>

namespace titan::diagnostics {
namespace {
constexpr const char* kDirectory = "/data/adb/WBC/logs";
constexpr size_t kMaxLogBytes = 512 * 1024;
constexpr size_t kMaxMapsBytes = 512 * 1024;
constexpr uint64_t kRetryLogMs = 30 * 1000;
constexpr int kSignals[] = {SIGSEGV, SIGBUS, SIGABRT, SIGILL, SIGFPE, SIGSYS};
int g_log_fd = -1;
int g_crash_fd = -1;
int g_maps_fd = -1;
size_t g_log_bytes = 0;
std::mutex g_log_mutex;
std::mutex g_maps_mutex;
std::atomic<const char*> g_stage{"main.entry"};
std::atomic<const char*> g_driver{"unconfigured"};
std::atomic<int> g_stage_tid{0};
std::atomic_flag g_signal_recorded = ATOMIC_FLAG_INIT;
struct sigaction g_previous[sizeof(kSignals) / sizeof(kSignals[0])]{};
static_assert(std::atomic<const char*>::is_always_lock_free);
static_assert(std::atomic<int>::is_always_lock_free);

struct PreserveErrno {
    int value = errno;
    ~PreserveErrno() { errno = value; }
};

uint64_t NowMs() noexcept {
    timespec t{};
    clock_gettime(CLOCK_MONOTONIC, &t);
    return uint64_t(t.tv_sec) * 1000 + uint64_t(t.tv_nsec) / 1000000;
}

void WriteAll(int fd, const char* data, size_t size) noexcept {
    if (fd < 0) return;
    while (size) {
        const ssize_t n = ::write(fd, data, size);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        data += n;
        size -= static_cast<size_t>(n);
    }
}

// No formatter, allocation, locks, unwinder, logcat or arbitrary memory reads
// in the signal path. Only signal context registers and immutable literals.
struct SignalLine {
    char bytes[2048];
    size_t size = 0;
    void Text(const char* s) noexcept {
        for (size_t i = 0; s && s[i] && size < sizeof(bytes); ++i) bytes[size++] = s[i];
    }
    void Number(uint64_t n, unsigned base = 10) noexcept {
        char reversed[32];
        size_t count = 0;
        do { reversed[count++] = "0123456789abcdef"[n % base]; n /= base; } while (n);
        while (count && size < sizeof(bytes)) bytes[size++] = reversed[--count];
    }
    void Signed(int n) noexcept {
        if (n < 0) { Text("-"); Number(uint64_t(-int64_t(n))); }
        else Number(static_cast<uint64_t>(n));
    }
    void Hex(const char* label, uint64_t n) noexcept { Text(label); Text("0x"); Number(n, 16); }
};

void OnFatalSignal(int sig, siginfo_t* info, void* context) noexcept {
    const int saved_errno = errno;
    if (!g_signal_recorded.test_and_set(std::memory_order_relaxed)) {
        SignalLine out;
        out.Text("[WBC-CRASH] signal="); out.Signed(sig);
        out.Text(" code="); out.Signed(info ? info->si_code : 0);
        out.Text(" pid="); out.Number(static_cast<uint64_t>(::getpid()));
        out.Text(" tid="); out.Number(static_cast<uint64_t>(::syscall(SYS_gettid)));
        out.Text(" mono_ms="); out.Number(NowMs());
        if (sig == SIGSEGV || sig == SIGBUS || sig == SIGILL || sig == SIGFPE) {
            out.Hex(" fault_addr=", info ? reinterpret_cast<uintptr_t>(info->si_addr) : 0);
        }
        out.Text(" driver="); out.Text(g_driver.load(std::memory_order_relaxed));
        out.Text(" last_global_stage="); out.Text(g_stage.load(std::memory_order_relaxed));
        out.Text(" stage_tid_best_effort="); out.Signed(g_stage_tid.load(std::memory_order_relaxed));
#if defined(__aarch64__)
        if (context) {
            const auto& r = static_cast<const ucontext_t*>(context)->uc_mcontext;
            out.Hex(" pc=", r.pc); out.Hex(" lr=", r.regs[30]);
            out.Hex(" sp=", r.sp); out.Hex(" fp=", r.regs[29]);
            out.Hex(" pstate=", r.pstate);
            for (unsigned i = 0; i < 29; ++i) {
                out.Text(" x"); out.Number(i); out.Hex("=", r.regs[i]);
            }
        }
#else
        (void)context;
#endif
        out.Text("\n");
        WriteAll(g_crash_fd, out.bytes, out.size);
        if (g_crash_fd < 0) WriteAll(STDERR_FILENO, out.bytes, out.size);
    }

    // Hand back the ORIGINAL siginfo/ucontext to debuggerd/the protector. Never
    // continue on our own, turn a fault into exit(0), or suppress a tombstone.
    // One-shot handoff: if a protector intentionally recovers, it owns signals
    // again; a recorded signal by itself is not proof the process terminated.
    for (size_t i = 0; i < sizeof(kSignals) / sizeof(kSignals[0]); ++i) {
        if (kSignals[i] != sig) continue;
        const auto previous = g_previous[i];
        ::sigaction(sig, &previous, nullptr);
        errno = saved_errno;
        if (previous.sa_handler != SIG_DFL && previous.sa_handler != SIG_IGN) {
            if (previous.sa_flags & SA_RESETHAND) {
                struct sigaction reset{};
                reset.sa_handler = SIG_DFL;
                sigemptyset(&reset.sa_mask);
                ::sigaction(sig, &reset, nullptr);
            }
            if (previous.sa_flags & SA_SIGINFO) previous.sa_sigaction(sig, info, context);
            else previous.sa_handler(sig);
        } else {
            // SIG_IGN is never installed over by Initialize().
            ::raise(sig);
        }
        errno = saved_errno;
        return;
    }
}

// Only our exact session filenames are eligible. Keep four finished sessions;
// never unlink a live process's logs or any unrelated file in this directory.
void PruneFinishedSessions(int directory_fd) {
    const int copy_fd = ::dup(directory_fd);
    if (copy_fd < 0) return;
    DIR* dir = ::fdopendir(copy_fd);
    if (!dir) { ::close(copy_fd); return; }
    std::vector<std::string> sessions;
    while (const dirent* entry = ::readdir(dir)) {
        long long seconds = 0;
        long nanoseconds = 0;
        int pid = 0, consumed = 0;
        if (std::sscanf(entry->d_name, "session-%lld-%ld-%d.log%n",
                        &seconds, &nanoseconds, &pid, &consumed) != 3 ||
            consumed == 0 || entry->d_name[consumed] != '\0' || pid <= 0) continue;
        if (::kill(pid, 0) == 0 || errno != ESRCH) continue;
        sessions.emplace_back(entry->d_name, static_cast<size_t>(consumed - 4));
    }
    ::closedir(dir);
    std::sort(sessions.begin(), sessions.end(), std::greater<std::string>());
    for (size_t i = 4; i < sessions.size(); ++i) {
        for (const char* suffix : {".log", ".crash", ".maps"}) {
            const std::string name = sessions[i] + suffix;
            (void)::unlinkat(directory_fd, name.c_str(), 0);
        }
    }
}
} // namespace

void SetStage(const char* literal) noexcept {
    PreserveErrno guard;
    g_stage_tid.store(static_cast<int>(::syscall(SYS_gettid)), std::memory_order_relaxed);
    g_stage.store(literal, std::memory_order_relaxed);
}

void SetDriver(const char* literal) noexcept {
    g_driver.store(literal, std::memory_order_relaxed);
}

void Log(const char* event, const char* format, ...) noexcept {
    PreserveErrno guard;
    SetStage(event);
    char line[1024];
    const int prefix = std::snprintf(line, sizeof(line),
        "[WBC-INIT] mono_ms=%llu pid=%d tid=%ld event=%s ",
        static_cast<unsigned long long>(NowMs()), ::getpid(), ::syscall(SYS_gettid), event);
    if (prefix <= 0 || static_cast<size_t>(prefix) >= sizeof(line) - 1) return;
    va_list args;
    va_start(args, format);
    const int n = std::vsnprintf(line + prefix, sizeof(line) - prefix - 1, format, args);
    va_end(args);
    const size_t length = std::min(sizeof(line) - 2,
        static_cast<size_t>(prefix) + static_cast<size_t>(std::max(n, 0)));
    line[length] = '\n';
    std::lock_guard<std::mutex> lock(g_log_mutex);
    if (g_log_bytes >= kMaxLogBytes) return;
    if (g_log_bytes + length + 1 > kMaxLogBytes) {
        constexpr char limit[] = "[WBC-INIT] session log limit reached; crash file remains active\n";
        WriteAll(g_log_fd >= 0 ? g_log_fd : STDERR_FILENO, limit, sizeof(limit) - 1);
        g_log_bytes = kMaxLogBytes;
        return;
    }
    WriteAll(g_log_fd >= 0 ? g_log_fd : STDERR_FILENO, line, length + 1);
    g_log_bytes += length + 1;
}

void SnapshotMappings() noexcept {
    PreserveErrno guard;
    if (g_maps_fd < 0) return;
    std::lock_guard<std::mutex> lock(g_maps_mutex);
    const int input = ::open("/proc/self/maps", O_RDONLY | O_CLOEXEC);
    if (input < 0) return;
    if (::lseek(g_maps_fd, 0, SEEK_SET) >= 0 && ::ftruncate(g_maps_fd, 0) == 0) {
        char buffer[4096];
        size_t left = kMaxMapsBytes;
        while (left) {
            const ssize_t n = ::read(input, buffer, std::min(left, sizeof(buffer)));
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) break;
            WriteAll(g_maps_fd, buffer, static_cast<size_t>(n));
            left -= static_cast<size_t>(n);
        }
    }
    ::close(input);
}

void Initialize() noexcept {
    PreserveErrno guard;
    // Called once by main, before workers exist. No configuration JSON changes.
    (void)::mkdir("/data/adb/WBC", 0755);
    (void)::mkdir(kDirectory, 0700);
    const int directory_fd = ::open(kDirectory, O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
    struct stat st{};
    if (directory_fd >= 0 && ::fstat(directory_fd, &st) == 0 && st.st_uid == ::geteuid()) {
        (void)::fchmod(directory_fd, 0700);
        // Allocation failures in retention must not prevent starting the app.
        try { PruneFinishedSessions(directory_fd); } catch (...) {}
        timespec wall{};
        clock_gettime(CLOCK_REALTIME, &wall);
        char base[100], name[128];
        std::snprintf(base, sizeof(base), "session-%020lld-%09ld-%d",
                      static_cast<long long>(wall.tv_sec), wall.tv_nsec, ::getpid());
        const auto create = [&](const char* suffix) {
            std::snprintf(name, sizeof(name), "%s%s", base, suffix);
            return ::openat(directory_fd, name,
                            O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW, 0600);
        };
        g_log_fd = create(".log");
        g_crash_fd = create(".crash");
        g_maps_fd = create(".maps");
    }
    if (directory_fd >= 0) ::close(directory_fd);
    Log("session.start", "schema=1 diagnostics_build=%s_%s log_fd=%d crash_fd=%d maps_fd=%d",
        __DATE__, __TIME__, g_log_fd, g_crash_fd, g_maps_fd);
    struct stat executable{};
    if (::stat("/proc/self/exe", &executable) == 0) {
        Log("session.executable", "bytes=%lld mtime_sec=%lld inode=%llu (not_a_content_hash)",
            static_cast<long long>(executable.st_size), static_cast<long long>(executable.st_mtime),
            static_cast<unsigned long long>(executable.st_ino));
    }
    utsname system{};
    if (::uname(&system) == 0) Log("session.platform", "kernel=%s machine=%s", system.release, system.machine);
    SnapshotMappings();
    for (size_t i = 0; i < sizeof(kSignals) / sizeof(kSignals[0]); ++i) {
        const int sig = kSignals[i];
        if (::sigaction(sig, nullptr, &g_previous[i]) != 0 ||
            g_previous[i].sa_handler == SIG_IGN) {
            Log("signal.skip", "signal=%d", sig);
            continue;
        }
        // Retain the existing mask and ONSTACK/RESTART/NODEFER flags. Do not
        // replace debuggerd's alternate stack or claim worker stack-overflow coverage.
        auto action = g_previous[i];
        action.sa_sigaction = OnFatalSignal;
        action.sa_flags = (action.sa_flags | SA_SIGINFO) & ~SA_RESETHAND;
        const int rc = ::sigaction(sig, &action, nullptr);
        Log("signal.install", "signal=%d result=%d errno=%d", sig, rc, rc == 0 ? 0 : errno);
    }
}

Attempt::Attempt(AttemptState& state, const char* stage, const char* backend,
                 int target_pid, bool active) noexcept
    : state_(state), stage_(stage), backend_(backend), pid_(target_pid), active_(active) {
    PreserveErrno guard;
    if (!active_) return;
    SetStage(stage_);
    start_ms_ = NowMs();
    ++state_.count;
    emitted_begin_ = state_.count == 1 || state_.last_result == 1 || pid_ != state_.last_pid ||
                     backend_ != state_.last_backend || start_ms_ >= state_.next_log_ms;
    if (emitted_begin_) {
        state_.next_log_ms = start_ms_ + kRetryLogMs;
        Log(stage_, "phase=begin backend=%s target=%d attempt=%llu", backend_, pid_,
            static_cast<unsigned long long>(state_.count));
    }
}

void Attempt::Finish(bool ok, int operation_errno, const char* detail) noexcept {
    PreserveErrno guard;
    if (!active_ || finished_) return;
    finished_ = true;
    const int result = ok ? 1 : 0;
    const int error = ok ? 0 : operation_errno;
    if (emitted_begin_ || result != state_.last_result || error != state_.last_error) {
        Log(stage_, "phase=end backend=%s target=%d attempt=%llu ok=%d errno=%d elapsed_ms=%llu %s",
            backend_, pid_, static_cast<unsigned long long>(state_.count), result, error,
            static_cast<unsigned long long>(NowMs() - start_ms_), detail);
    }
    state_.last_result = result;
    state_.last_error = error;
    state_.last_pid = pid_;
    state_.last_backend = backend_;
}

Attempt::~Attempt() {
    if (active_ && !finished_) Finish(false, errno, "incomplete_or_exception_unwind");
}
} // namespace titan::diagnostics
