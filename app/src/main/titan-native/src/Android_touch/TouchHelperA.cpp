#include <dirent.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#include <algorithm>
#include <array>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <pthread.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <vector>
#include <string>
#include <mutex>
#include <atomic>

#include "imgui.h"
#include "TouchHelperA.h"
#include "touch_transform.h"
#include "Utils.h"
#include "../runtime/native_diagnostics.h"

namespace Touch {
    constexpr int kMaxFingersPerDevice = 10;
    constexpr int kMaxSyntheticFingers = 20;
    constexpr int kInputEventCapacity = 512;
    constexpr int kSyntheticFingerIndex = kMaxFingersPerDevice - 1;
    constexpr int kSyntheticTrackingId = 19;
    constexpr int kUnGrab = 0;
    constexpr int kGrab = 1;
    static_assert(kMaxSyntheticFingers * 6 + 4 <= kInputEventCapacity,
                  "synthetic touch event buffer is too small");

    static std::array<input_event, kInputEventCapacity> input_events{};

    static My_Vector2 touch_scale;

    static My_Vector2 screenSize;
    static My_Vector2 transformInputSize;

    static std::vector<Device> devices;
    static std::vector<pthread_t> deviceThreads;

    static int nowfd = -1;
    static bool synthetic_touch_down = false;

    static int orientation = 0;

    static std::atomic_bool initialized{false};

    static bool readOnly = false;

    static bool otherTouch = false;

    static std::mutex lock;
    static std::mutex lifecycle_lock;

    struct ImGuiTouchEvent {
        My_Vector2 pos{-1.0f, -1.0f};
        bool down = false;
        bool has_pos = false;
    };
    constexpr int kImGuiTouchEventCapacity = 64;
    static ImGuiTouchEvent imgui_touch_events[kImGuiTouchEventCapacity];
    static int imgui_touch_event_head = 0;
    static int imgui_touch_event_count = 0;
    static bool imgui_touch_reset_pending = false;

    static bool WriteEvents(int fd, const input_event* events, size_t count) {
        if (fd < 0 || events == nullptr || count == 0) {
            return false;
        }
        size_t written = 0;
        int wait_retries = 0;
        while (written < count) {
            const ssize_t bytes = write(fd,
                                        events + written,
                                        (count - written) * sizeof(input_event));
            if (bytes > 0) {
                if ((bytes % static_cast<ssize_t>(sizeof(input_event))) != 0) {
                    return false;
                }
                written += static_cast<size_t>(bytes) / sizeof(input_event);
                continue;
            }
            if (bytes < 0 && errno == EINTR) {
                continue;
            }
            if (bytes < 0 && (errno == EAGAIN || errno == EWOULDBLOCK) &&
                wait_retries++ < 3) {
                pollfd pfd{};
                pfd.fd = fd;
                pfd.events = POLLOUT;
                if (poll(&pfd, 1, 10) >= 0) {
                    continue;
                }
            }
            return false;
        }
        return true;
    }

    static int ReadEventBits(int fd, int ev_type, std::vector<uint8_t>& bits) {
        constexpr size_t kInitialBitsSize = 64;
        constexpr size_t kMaxBitsSize = 65536;
        bits.assign(kInitialBitsSize, 0);
        while (true) {
            const int res = ioctl(fd, EVIOCGBIT(ev_type, bits.size()), bits.data());
            if (res < 0) {
                bits.clear();
                return res;
            }
            if (static_cast<size_t>(res) < bits.size() || bits.size() >= kMaxBitsSize) {
                return res;
            }
            size_t next_size = bits.size() * 2;
            if (next_size > kMaxBitsSize) {
                next_size = kMaxBitsSize;
            }
            bits.assign(next_size, 0);
        }
    }

    static bool IsEventDeviceName(const char* name) {
        if (name == nullptr || std::strncmp(name, "event", 5) != 0 || name[5] == '\0') {
            return false;
        }
        for (const char* cursor = name + 5; *cursor != '\0'; ++cursor) {
            if (*cursor < '0' || *cursor > '9') {
                return false;
            }
        }
        return true;
    }

    static void UpdateScreenTransformLocked(My_Vector2 size) {
        if (size.x <= 0.0f || size.y <= 0.0f) {
            return;
        }
        transformInputSize = size;

        if (size.x > size.y) {
            screenSize = size;
        } else {
            screenSize = {size.y, size.x};
        }

        if (devices.empty()) {
            return;
        }

        const int screenX = devices[0].absX.maximum;
        const int screenY = devices[0].absY.maximum;
        if (screenX <= 0 || screenY <= 0) {
            return;
        }

        const TouchTransform::ScreenSize screen = TouchTransform::MakeScreenSize(size);
        const My_Vector2 logical_size(screen.long_edge, screen.short_edge);
        My_Vector2 scale_domain =
            (orientation == 1 || orientation == 3)
                ? My_Vector2(logical_size.y, logical_size.x)
                : logical_size;
        if (otherTouch) {
            std::swap(scale_domain.x, scale_domain.y);
        }
        if (scale_domain.x <= 0.0f || scale_domain.y <= 0.0f) {
            return;
        }
        touch_scale.x = (float) screenX / scale_domain.x;
        touch_scale.y = (float) screenY / scale_domain.y;
    }

    static My_Vector2 Touch2ScreenLocked(const My_Vector2 &coord) {
        return TouchTransform::RawTouchToDisplay(
            coord,
            touch_scale,
            TouchTransform::MakeScreenSize(screenSize),
            orientation,
            otherTouch);
    }

    static void QueueImGuiTouchEventLocked(const My_Vector2& pos, bool down, bool has_pos) {
        const int idx = (imgui_touch_event_head + imgui_touch_event_count) %
                        kImGuiTouchEventCapacity;
        imgui_touch_events[idx].pos = pos;
        imgui_touch_events[idx].down = down;
        imgui_touch_events[idx].has_pos = has_pos;
        if (imgui_touch_event_count < kImGuiTouchEventCapacity) {
            ++imgui_touch_event_count;
        } else {
            imgui_touch_event_head = (imgui_touch_event_head + 1) % kImGuiTouchEventCapacity;
        }
    }

    static void UploadLocked() {
        if (nowfd < 0) {
            return;
        }
        int tmpCnt = 0, tmpCnt2 = 0;
        for (auto &device: devices) {
            for (auto &finger: device.Finger) {
                if (finger.isDown) {
                    if (tmpCnt2++ >= kMaxSyntheticFingers) {
                        goto finish;
                    }
                    input_events[tmpCnt].type = EV_ABS;
                    input_events[tmpCnt].code = ABS_X;
                    input_events[tmpCnt].value = (int) finger.pos.x;
                    tmpCnt++;

                    input_events[tmpCnt].type = EV_ABS;
                    input_events[tmpCnt].code = ABS_Y;
                    input_events[tmpCnt].value = (int) finger.pos.y;
                    tmpCnt++;

                    input_events[tmpCnt].type = EV_ABS;
                    input_events[tmpCnt].code = ABS_MT_POSITION_X;
                    input_events[tmpCnt].value = (int) finger.pos.x;
                    tmpCnt++;

                    input_events[tmpCnt].type = EV_ABS;
                    input_events[tmpCnt].code = ABS_MT_POSITION_Y;
                    input_events[tmpCnt].value = (int) finger.pos.y;
                    tmpCnt++;

                    input_events[tmpCnt].type = EV_ABS;
                    input_events[tmpCnt].code = ABS_MT_TRACKING_ID;
                    input_events[tmpCnt].value = finger.id;
                    tmpCnt++;

                    input_events[tmpCnt].type = EV_SYN;
                    input_events[tmpCnt].code = SYN_MT_REPORT;
                    input_events[tmpCnt].value = 0;
                    tmpCnt++;
                }
            }
        }
        finish:
        bool has_active_touch = false;
        if (tmpCnt == 0) {
            input_events[tmpCnt].type = EV_SYN;
            input_events[tmpCnt].code = SYN_MT_REPORT;
            input_events[tmpCnt].value = 0;
            tmpCnt++;
            if (synthetic_touch_down) {
                input_events[tmpCnt].type = EV_KEY;
                input_events[tmpCnt].code = BTN_TOUCH;
                input_events[tmpCnt].value = 0;
                tmpCnt++;
                input_events[tmpCnt].type = EV_KEY;
                input_events[tmpCnt].code = BTN_TOOL_FINGER;
                input_events[tmpCnt].value = 0;
                tmpCnt++;
            }
        } else {
            has_active_touch = true;
        }
        input_events[tmpCnt].type = EV_SYN;
        input_events[tmpCnt].code = SYN_REPORT;
        input_events[tmpCnt].value = 0;
        tmpCnt++;

        if (has_active_touch && !synthetic_touch_down) {
            std::array<input_event, kInputEventCapacity + 2> first_down{};
            first_down[0] = input_event{{}, EV_KEY, BTN_TOUCH, 1};
            first_down[1] = input_event{{}, EV_KEY, BTN_TOOL_FINGER, 1};
            std::copy_n(input_events.begin(), tmpCnt, first_down.begin() + 2);
            if (WriteEvents(nowfd, first_down.data(), static_cast<size_t>(tmpCnt + 2))) {
                synthetic_touch_down = true;
            }
        } else {
            if (WriteEvents(nowfd, input_events.data(), static_cast<size_t>(tmpCnt)) &&
                !has_active_touch) {
                synthetic_touch_down = false;
            }
        }
    }
    static void *TypeA(void *arg) {
        const int i = static_cast<int>(reinterpret_cast<intptr_t>(arg));
        titan::diagnostics::Log("worker.touch.enter", "device_index=%d", i);
        if (i < 0 || i >= static_cast<int>(devices.size())) {
            titan::diagnostics::Log("worker.touch.exit", "reason=invalid_device_index index=%d", i);
            return nullptr;
        }
        Device &device = devices[i];
        const int fd = device.fd;

        int latest = 0;
        input_event inputEvent[64]{0};

        // 旧版 read 返回 0/负只 usleep(1000) 重试,O_NONBLOCK 下 -EAGAIN 立即返回 →
        // N 个 device → N 个线程 ~1000Hz 空转,启动卡 + 持续发热。改用 poll 阻塞等待,
        // 100ms 超时让线程能定期感知 initialized 关闭。
        struct pollfd pfd{};
        pfd.fd = fd;
        pfd.events = POLLIN;
        while (initialized.load(std::memory_order_acquire)) {
            int prv = poll(&pfd, 1, 100);
            if (prv <= 0) {
                continue;
            }
            if ((pfd.revents & POLLIN) == 0) {
                if ((pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0) {
                    titan::diagnostics::Log("worker.touch.poll_stop", "index=%d revents=%d", i, pfd.revents);
                    break;
                }
                continue;
            }
            auto readSize = (int32_t) read(fd, inputEvent, sizeof(inputEvent));
            if (readSize <= 0 || (readSize % sizeof(input_event)) != 0) {
                continue;
            }
            size_t count = size_t(readSize) / sizeof(input_event);

            std::lock_guard<std::mutex> guard(lock);
            for (size_t j = 0; j < count; j++) {
                input_event &ie = inputEvent[j];
                if (ie.type == EV_ABS) {
                    if (ie.code == ABS_MT_SLOT) {
                        latest = ie.value;
                        continue;
                    }
                    if (latest < 0 || latest >= kMaxFingersPerDevice) {
                        continue;
                    }
                    if (ie.code == ABS_MT_TRACKING_ID) {
                        if (ie.value == -1) {
                            device.Finger[latest].isDown = false;
                        } else {
                            device.Finger[latest].id =
                                (i * 2 + 1) * kMaxFingersPerDevice + latest;
                            device.Finger[latest].isDown = true;
                        }
                        continue;
                    }
                    if (ie.code == ABS_MT_POSITION_X) {
                        device.Finger[latest].id =
                            (i * 2 + 1) * kMaxFingersPerDevice + latest;
                        device.Finger[latest].pos.x = (float) ie.value * device.S2TX;
                        continue;
                    }
                    if (ie.code == ABS_MT_POSITION_Y) {
                        device.Finger[latest].id =
                            (i * 2 + 1) * kMaxFingersPerDevice + latest;
                        device.Finger[latest].pos.y = (float) ie.value * device.S2TY;
                        continue;
                    }
                }
                if (ie.type == EV_SYN && ie.code == SYN_REPORT) {
                    bool any_finger_down = false;
                    My_Vector2 active_touch_pos = {-1.0f, -1.0f};
                    for (int finger_idx = 0; finger_idx < kMaxFingersPerDevice; ++finger_idx) {
                        if (device.Finger[finger_idx].isDown) {
                            active_touch_pos = Touch2ScreenLocked(device.Finger[finger_idx].pos);
                            any_finger_down = true;
                            break;
                        }
                    }
                    const bool latest_valid = latest >= 0 && latest < kMaxFingersPerDevice;
                    if (any_finger_down) {
                        if (latest_valid && device.Finger[latest].isDown) {
                            auto pos = Touch2ScreenLocked(device.Finger[latest].pos);
                            QueueImGuiTouchEventLocked(pos, true, true);
                        } else {
                            QueueImGuiTouchEventLocked(active_touch_pos, true, true);
                        }
                    } else {
                        QueueImGuiTouchEventLocked({-1.0f, -1.0f}, false, false);
                    }

                    if (!readOnly) {
                        UploadLocked();
                    }
                    continue;
                }
            }
        }
        titan::diagnostics::Log("worker.touch.exit", "device_index=%d", i);
        return nullptr;
    }

    static bool checkDeviceIsTouch(int fd) {
        std::vector<uint8_t> bits;
        int j, k;
        bool itmp = false, itmp2 = false, itmp3 = false;
        struct input_absinfo abs{};
        const int res = ReadEventBits(fd, EV_ABS, bits);
        if (res <= 0) {
            return false;
        }
        for (j = 0; j < res && j < static_cast<int>(bits.size()); j++) {
            for (k = 0; k < 8; k++)
                if (bits[j] & 1 << k && ioctl(fd, EVIOCGABS(j * 8 + k), &abs) == 0) {
                    if (j * 8 + k == ABS_MT_SLOT) {
                        itmp = true;
                        continue;
                    }
                    if (j * 8 + k == ABS_MT_POSITION_X) {
                        itmp2 = true;
                        continue;
                    }
                    if (j * 8 + k == ABS_MT_POSITION_Y) {
                        itmp3 = true;
                        continue;
                    }
                }
        }
        return itmp && itmp2 && itmp3;
    }

    static void CloseImpl() {
        initialized.store(false, std::memory_order_release);

        for (pthread_t thread : deviceThreads) {
            pthread_join(thread, nullptr);
        }
        deviceThreads.clear();

        std::lock_guard<std::mutex> guard(lock);
        for (auto &device: devices) {
            if (!readOnly && device.fd >= 0) {
                ioctl(device.fd, EVIOCGRAB, kUnGrab);
            }
            if (device.fd >= 0) {
                close(device.fd);
                device.fd = -1;
            }
        }
        devices.clear();

        if (nowfd >= 0) {
            ioctl(nowfd, UI_DEV_DESTROY);
            close(nowfd);
            nowfd = -1;
        }
        synthetic_touch_down = false;
        input_events.fill(input_event{});
        imgui_touch_event_head = 0;
        imgui_touch_event_count = 0;
        imgui_touch_reset_pending = true;
        touch_scale = {};
    }

    bool Init(const My_Vector2 &s, bool p_readOnly) {
        std::lock_guard<std::mutex> lifecycle_guard(lifecycle_lock);
        titan::diagnostics::Log("input_reader.init.begin", "screen=%.0fx%.0f read_only=%d", s.x, s.y, p_readOnly);
        CloseImpl();
        readOnly = p_readOnly;
        My_Vector2 size = s;
        if (size.x <= 0.0f || size.y <= 0.0f) {
            titan::diagnostics::Log("input_reader.init.end", "ok=0 reason=invalid_screen");
            return false;
        }
        screenSize = size.x > size.y ? size : My_Vector2{size.y, size.x};

        DIR *dir = opendir("/dev/input/");
        if (!dir) {
            titan::diagnostics::Log("input_reader.init.end", "ok=0 reason=open_input_dir errno=%d", errno);
            return false;
        }

        dirent *ptr = NULL;
        std::vector<std::string> eventPaths;
        while ((ptr = readdir(dir)) != NULL) {
            if (IsEventDeviceName(ptr->d_name)) {
                eventPaths.emplace_back(std::string("/dev/input/") + ptr->d_name);
            }
        }
        closedir(dir);

        for (const std::string& path : eventPaths) {
            const int open_mode = readOnly ? O_RDONLY : O_RDWR;
            int fd = open(path.c_str(), open_mode | O_NONBLOCK | O_CLOEXEC);
            if (fd < 0) {
                continue;
            }
            if (checkDeviceIsTouch(fd)) {
                Device device{};
                if (ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &device.absX) == 0
                    && ioctl(fd, EVIOCGABS(ABS_MT_POSITION_Y), &device.absY) == 0) {
                    device.fd = fd;
                    if (!readOnly) {
                        if (ioctl(fd, EVIOCGRAB, kGrab) != 0) {
                            close(fd);
                            continue;
                        }
                    }
                    devices.push_back(device);
                } else {
                    close(fd);
                }
            } else {
                close(fd);
            }
        }

        if (devices.empty()) {
            titan::diagnostics::Log("input_reader.init.end", "ok=0 reason=no_touch_devices");
            puts("获取屏幕驱动失败");
            return false;
        }

        int screenX = devices[0].absX.maximum;
        int screenY = devices[0].absY.maximum;
        if (screenX <= 0 || screenY <= 0) {
            titan::diagnostics::Log("input_reader.init.end", "ok=0 reason=invalid_abs_range");
            CloseImpl();
            return false;
        }

        if (!readOnly) {
            struct uinput_user_dev ui_dev;
            nowfd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
            if (nowfd < 0) {
                titan::diagnostics::Log("input_reader.init.end", "ok=0 reason=open_uinput errno=%d", errno);
                CloseImpl();
                return false;
            }

            int string_len = rand() % 10 + 5;
            char string[16]{};
            memset(&ui_dev, 0, sizeof(ui_dev));

            genRandomString(string, string_len);
            strncpy(ui_dev.name, string, UINPUT_MAX_NAME_SIZE);

            ui_dev.id.bustype = 0;
            ui_dev.id.vendor = rand() % 10 + 5;
            ui_dev.id.product = rand() % 10 + 5;
            ui_dev.id.version = rand() % 10 + 5;

            const bool uinput_caps_ready =
                ioctl(nowfd, UI_SET_PROPBIT, INPUT_PROP_DIRECT) == 0 &&
                ioctl(nowfd, UI_SET_EVBIT, EV_ABS) == 0 &&
                ioctl(nowfd, UI_SET_ABSBIT, ABS_X) == 0 &&
                ioctl(nowfd, UI_SET_ABSBIT, ABS_Y) == 0 &&
                ioctl(nowfd, UI_SET_ABSBIT, ABS_MT_POSITION_X) == 0 &&
                ioctl(nowfd, UI_SET_ABSBIT, ABS_MT_POSITION_Y) == 0 &&
                ioctl(nowfd, UI_SET_ABSBIT, ABS_MT_TRACKING_ID) == 0 &&
                ioctl(nowfd, UI_SET_EVBIT, EV_SYN) == 0 &&
                ioctl(nowfd, UI_SET_EVBIT, EV_KEY) == 0 &&
                ioctl(nowfd, UI_SET_KEYBIT, BTN_TOOL_FINGER) == 0 &&
                ioctl(nowfd, UI_SET_KEYBIT, BTN_TOUCH) == 0;
            if (!uinput_caps_ready) {
                titan::diagnostics::Log("input_reader.init.end", "ok=0 reason=uinput_caps errno=%d", errno);
                CloseImpl();
                return false;
            }

            genRandomString(string, string_len);
            ioctl(nowfd, UI_SET_PHYS, string);

            int fd = devices[0].fd;
            {
                struct input_id id{};
                if (ioctl(fd, EVIOCGID, &id) == 0) {
                    ui_dev.id.bustype = id.bustype;
                    ui_dev.id.vendor = id.vendor;
                    ui_dev.id.product = id.product;
                    ui_dev.id.version = id.version;
                }
                std::vector<uint8_t> bits;
                int j, k;
                const int res = ReadEventBits(fd, EV_KEY, bits);
                for (j = 0; j < res && j < static_cast<int>(bits.size()); j++) {
                    for (k = 0; k < 8; k++)
                        if (bits[j] & 1 << k) {
                            if (j * 8 + k == BTN_TOUCH || j * 8 + k == BTN_TOOL_FINGER)
                                continue;
                            ioctl(nowfd, UI_SET_KEYBIT, j * 8 + k);
                        }
                }
            }
            ui_dev.absmin[ABS_MT_POSITION_X] = 0;
            ui_dev.absmax[ABS_MT_POSITION_X] = screenX;
            ui_dev.absmin[ABS_MT_POSITION_Y] = 0;
            ui_dev.absmax[ABS_MT_POSITION_Y] = screenY;
            ui_dev.absmin[ABS_X] = 0;
            ui_dev.absmax[ABS_X] = screenX;
            ui_dev.absmin[ABS_Y] = 0;
            ui_dev.absmax[ABS_Y] = screenY;
            ui_dev.absmin[ABS_MT_TRACKING_ID] = 0;
            ui_dev.absmax[ABS_MT_TRACKING_ID] = 65535;
            if (write(nowfd, &ui_dev, sizeof(ui_dev)) !=
                static_cast<ssize_t>(sizeof(ui_dev))) {
                titan::diagnostics::Log("input_reader.init.end", "ok=0 reason=uinput_write errno=%d", errno);
                CloseImpl();
                return false;
            }

            if (ioctl(nowfd, UI_DEV_CREATE)) {
                titan::diagnostics::Log("input_reader.init.end", "ok=0 reason=uinput_create errno=%d", errno);
                CloseImpl();
                return false;
            }
        }

        for (size_t i = 0; i < devices.size(); ++i) {
            devices[i].S2TX = (float) screenX / (float) devices[i].absX.maximum;
            devices[i].S2TY = (float) screenY / (float) devices[i].absY.maximum;
        }
        UpdateScreenTransformLocked(size);

        initialized.store(true, std::memory_order_release);
        bool thread_start_failed = false;
        for (size_t i = 0; i < devices.size(); ++i) {
            pthread_t t{};
            void* thread_arg = reinterpret_cast<void*>(static_cast<intptr_t>(i));
            const int create_error = pthread_create(&t, nullptr, TypeA, thread_arg);
            if (create_error == 0) {
                deviceThreads.push_back(t);
            } else {
                // pthread_create returns its own error code; errno is unrelated.
                titan::diagnostics::Log("input_reader.thread_create.failed", "index=%zu error=%d", i, create_error);
                thread_start_failed = true;
                break;
            }
        }
        if (thread_start_failed) {
            titan::diagnostics::Log("input_reader.init.end", "ok=0 reason=thread_create");
            CloseImpl();
            return false;
        }

        titan::diagnostics::Log("input_reader.init.end", "ok=1 devices=%zu", devices.size());
        return true;
    }

    void Close() {
        std::lock_guard<std::mutex> lifecycle_guard(lifecycle_lock);
        CloseImpl();
    }

    void Down(float x, float y) {
        std::lock_guard<std::mutex> guard(lock);
        if (!initialized.load(std::memory_order_acquire) || devices.empty() || nowfd < 0) {
            return;
        }
        touchObj &touch = devices[0].Finger[kSyntheticFingerIndex];
        touch.id = kSyntheticTrackingId;
        touch.pos = My_Vector2(x, y) * touch_scale;
        touch.isDown = true;
        UploadLocked();
    }

    void Move(float x, float y) {
        Down(x, y);
    }

    void Up() {
        std::lock_guard<std::mutex> guard(lock);
        if (!initialized.load(std::memory_order_acquire) || devices.empty() || nowfd < 0) {
            return;
        }
        touchObj &touch = devices[0].Finger[kSyntheticFingerIndex];
        touch.isDown = false;
        UploadLocked();
    }

    void setOrientation(int o) {
        std::lock_guard<std::mutex> guard(lock);
        orientation = o;
        UpdateScreenTransformLocked(transformInputSize);
    }

    void RefreshScreenSize(const My_Vector2 &s) {
        std::lock_guard<std::mutex> guard(lock);
        UpdateScreenTransformLocked(s);
    }

    void setOtherTouch(bool p_otherTouch) {
        std::lock_guard<std::mutex> guard(lock);
        otherTouch = p_otherTouch;
        UpdateScreenTransformLocked(transformInputSize);
    }

    void UpdateImGuiInput() {
        if (ImGui::GetCurrentContext() == nullptr) {
            return;
        }

        ImGuiTouchEvent events[kImGuiTouchEventCapacity];
        int count = 0;
        bool reset_pending = false;
        {
            std::lock_guard<std::mutex> guard(lock);
            count = imgui_touch_event_count;
            for (int i = 0; i < count; ++i) {
                const int idx = (imgui_touch_event_head + i) %
                                kImGuiTouchEventCapacity;
                events[i] = imgui_touch_events[idx];
            }
            imgui_touch_event_head = 0;
            imgui_touch_event_count = 0;
            reset_pending = imgui_touch_reset_pending;
            imgui_touch_reset_pending = false;
        }

        static bool last_down = false;
        static My_Vector2 last_pos = {-1.0f, -1.0f};

        ImGuiIO& io = ImGui::GetIO();
        if (reset_pending) {
            if (last_down) {
                io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
                io.AddMouseButtonEvent(0, false);
            }
            last_down = false;
            last_pos = {-1.0f, -1.0f};
        }
        for (int i = 0; i < count; ++i) {
            const ImGuiTouchEvent& ev = events[i];
            io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
            if (ev.has_pos && ev.pos.x >= 0.0f && ev.pos.y >= 0.0f) {
                last_pos = ev.pos;
                io.AddMousePosEvent(ev.pos.x, ev.pos.y);
            } else if (!ev.down && last_pos.x >= 0.0f && last_pos.y >= 0.0f) {
                io.AddMousePosEvent(last_pos.x, last_pos.y);
            }
            if (ev.down != last_down) {
                io.AddMouseButtonEvent(0, ev.down);
                last_down = ev.down;
            }
        }
    }
}
