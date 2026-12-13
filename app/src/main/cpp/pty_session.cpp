#include <jni.h>
#include <android/log.h>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <termios.h>
#include <thread>
#include <unistd.h>
#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace {

struct PtyHandle {
    std::atomic<int> master_fd;
    std::atomic<pid_t> pid;
    std::atomic<bool> closed;
    std::mutex fd_mutex;
};

std::mutex g_handles_mutex;
std::unordered_map<jlong, std::shared_ptr<PtyHandle>> g_handles;
std::atomic<jlong> g_next_handle{1};

std::shared_ptr<PtyHandle> find_handle(jlong handle_value) {
    std::lock_guard<std::mutex> lock(g_handles_mutex);
    const auto it = g_handles.find(handle_value);
    return it == g_handles.end() ? nullptr : it->second;
}

jlong register_handle(int master_fd, pid_t pid) {
    auto handle = std::make_shared<PtyHandle>();
    handle->master_fd.store(master_fd);
    handle->pid.store(pid);
    handle->closed.store(false);

    jlong id = g_next_handle.fetch_add(1);
    if (id <= 0) {
        g_next_handle.store(2);
        id = 1;
    }
    std::lock_guard<std::mutex> lock(g_handles_mutex);
    while (g_handles.find(id) != g_handles.end()) {
        id = g_next_handle.fetch_add(1);
    }
    g_handles.emplace(id, std::move(handle));
    return id;
}

std::shared_ptr<PtyHandle> remove_handle(jlong handle_value) {
    std::lock_guard<std::mutex> lock(g_handles_mutex);
    const auto it = g_handles.find(handle_value);
    if (it == g_handles.end()) return nullptr;
    auto handle = it->second;
    g_handles.erase(it);
    return handle;
}

int duplicate_master_fd(const std::shared_ptr<PtyHandle>& handle) {
    std::lock_guard<std::mutex> lock(handle->fd_mutex);
    const int fd = handle->master_fd.load();
    if (fd < 0) return -1;
    int duplicate;
    do {
        duplicate = fcntl(fd, F_DUPFD_CLOEXEC, 0);
    } while (duplicate < 0 && errno == EINTR);
    return duplicate;
}

void reap_child(const std::shared_ptr<PtyHandle>& handle, bool terminate) {
    const pid_t pid = handle->pid.exchange(-1);
    if (pid <= 0) return;

    int status = 0;
    pid_t result;
    do {
        result = waitpid(pid, &status, WNOHANG);
    } while (result < 0 && errno == EINTR);
    if (result == pid || result < 0) return;
    if (!terminate) return;

    kill(pid, SIGHUP);
    kill(pid, SIGTERM);
    // Do not block the UI/JNI caller indefinitely, but keep a waiter so a child
    // that exits after close() cannot remain a zombie while the app stays alive.
    std::thread([pid] {
        int child_status = 0;
        while (waitpid(pid, &child_status, 0) < 0 && errno == EINTR) {
        }
    }).detach();
}

void throw_io_exception(JNIEnv *env, const char *message) {
    jclass exception_class = env->FindClass("java/io/IOException");
    if (exception_class != nullptr) {
        std::string full_message = std::string(message) + ": " + strerror(errno);
        env->ThrowNew(exception_class, full_message.c_str());
    }
}

std::vector<std::string> read_string_array(JNIEnv *env, jobjectArray array) {
    std::vector<std::string> values;
    const jsize size = env->GetArrayLength(array);
    values.reserve(static_cast<size_t>(size));
    for (jsize index = 0; index < size; ++index) {
        auto item = static_cast<jstring>(env->GetObjectArrayElement(array, index));
        const char *chars = env->GetStringUTFChars(item, nullptr);
        values.emplace_back(chars == nullptr ? "" : chars);
        if (chars != nullptr) {
            env->ReleaseStringUTFChars(item, chars);
        }
        env->DeleteLocalRef(item);
    }
    return values;
}

} // namespace

extern "C" JNIEXPORT jlong JNICALL
Java_com_wbc_kernel_util_PtyBridge_start(
    JNIEnv *env,
    jobject,
    jobjectArray command,
    jint rows,
    jint cols
) {
    int master_fd = posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (master_fd < 0) {
        throw_io_exception(env, "posix_openpt failed");
        return 0;
    }
    if (grantpt(master_fd) != 0 || unlockpt(master_fd) != 0) {
        throw_io_exception(env, "grantpt/unlockpt failed");
        close(master_fd);
        return 0;
    }

    char *slave_name = ptsname(master_fd);
    if (slave_name == nullptr) {
        throw_io_exception(env, "ptsname failed");
        close(master_fd);
        return 0;
    }

    int slave_fd = open(slave_name, O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (slave_fd < 0) {
        throw_io_exception(env, "open slave pty failed");
        close(master_fd);
        return 0;
    }

    winsize window_size{};
    window_size.ws_row = static_cast<unsigned short>(rows > 0 ? rows : 40);
    window_size.ws_col = static_cast<unsigned short>(cols > 0 ? cols : 120);
    ioctl(slave_fd, TIOCSWINSZ, &window_size);

    std::vector<std::string> command_values = read_string_array(env, command);
    if (command_values.empty()) {
        close(slave_fd);
        close(master_fd);
        errno = EINVAL;
        throw_io_exception(env, "empty command");
        return 0;
    }

    // ART is multithreaded: allocate argv before fork, never in the child.
    std::vector<char *> argv;
    argv.reserve(command_values.size() + 1);
    for (auto &value : command_values) {
        argv.push_back(value.data());
    }
    argv.push_back(nullptr);

    pid_t pid = fork();
    if (pid < 0) {
        throw_io_exception(env, "fork failed");
        close(slave_fd);
        close(master_fd);
        return 0;
    }

    if (pid == 0) {
        setsid();
        ioctl(slave_fd, TIOCSCTTY, 0);
        dup2(slave_fd, STDIN_FILENO);
        dup2(slave_fd, STDOUT_FILENO);
        dup2(slave_fd, STDERR_FILENO);
        if (slave_fd > STDERR_FILENO) {
            close(slave_fd);
        }
        close(master_fd);

        execvp(argv[0], argv.data());
        _exit(127);
    }

    close(slave_fd);
    return register_handle(master_fd, pid);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_wbc_kernel_util_PtyBridge_read(
    JNIEnv *env,
    jobject,
    jlong handle_value,
    jbyteArray buffer
) {
    auto handle = find_handle(handle_value);
    if (handle == nullptr) {
        return -1;
    }
    const int fd = duplicate_master_fd(handle);
    if (fd < 0) {
        if (!handle->closed.load()) throw_io_exception(env, "duplicate pty fd failed");
        return -1;
    }

    const jsize capacity = env->GetArrayLength(buffer);
    std::vector<jbyte> native_buffer(static_cast<size_t>(capacity));
    ssize_t count;
    do {
        count = read(fd, native_buffer.data(), native_buffer.size());
    } while (count < 0 && errno == EINTR);
    const int read_errno = errno;
    close(fd);
    if (count < 0) {
        errno = read_errno;
        if (errno == EIO || errno == EBADF) {
            return -1;
        }
        throw_io_exception(env, "pty read failed");
        return -1;
    }
    if (count == 0) {
        return -1;
    }
    env->SetByteArrayRegion(buffer, 0, static_cast<jsize>(count), native_buffer.data());
    return static_cast<jint>(count);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_wbc_kernel_util_PtyBridge_write(
    JNIEnv *env,
    jobject,
    jlong handle_value,
    jbyteArray data,
    jint length
) {
    auto handle = find_handle(handle_value);
    if (handle == nullptr) {
        return -1;
    }
    const int fd = duplicate_master_fd(handle);
    if (fd < 0) {
        if (!handle->closed.load()) throw_io_exception(env, "duplicate pty fd failed");
        return -1;
    }

    const jsize capacity = env->GetArrayLength(data);
    const jint safe_length = std::max<jint>(0, std::min(length, capacity));
    std::vector<jbyte> native_buffer(static_cast<size_t>(safe_length));
    env->GetByteArrayRegion(data, 0, safe_length, native_buffer.data());

    ssize_t count;
    do {
        count = write(fd, native_buffer.data(), static_cast<size_t>(safe_length));
    } while (count < 0 && errno == EINTR);
    const int write_errno = errno;
    close(fd);
    if (count < 0) {
        errno = write_errno;
        if (errno == EIO || errno == EBADF) return -1;
        throw_io_exception(env, "pty write failed");
        return -1;
    }
    return static_cast<jint>(count);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_wbc_kernel_util_PtyBridge_waitFor(
    JNIEnv *env,
    jobject,
    jlong handle_value
) {
    auto handle = find_handle(handle_value);
    if (handle == nullptr || handle->closed.load()) {
        return -1;
    }
    int status = 0;
    pid_t pid = handle->pid.load();
    if (pid <= 0) return -1;
    pid_t result;
    do {
        result = waitpid(pid, &status, 0);
    } while (result < 0 && errno == EINTR);
    if (result < 0) {
        if (!handle->closed.load()) throw_io_exception(env, "waitpid failed");
        return -1;
    }
    handle->pid.compare_exchange_strong(pid, -1);
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }
    return status;
}

extern "C" JNIEXPORT void JNICALL
Java_com_wbc_kernel_util_PtyBridge_close(
    JNIEnv *,
    jobject,
    jlong handle_value
) {
    auto handle = remove_handle(handle_value);
    if (handle == nullptr) {
        return;
    }
    handle->closed.store(true);
    int fd = -1;
    {
        std::lock_guard<std::mutex> lock(handle->fd_mutex);
        fd = handle->master_fd.exchange(-1);
    }
    if (fd >= 0) {
        close(fd);
    }
    reap_child(handle, true);
}
