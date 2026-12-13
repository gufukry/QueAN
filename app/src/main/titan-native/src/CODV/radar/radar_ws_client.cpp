#include "radar_ws_client.h"
#include "radar_settings.h"

#include <android/log.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <signal.h>
#include <sys/eventfd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <random>

#define RWARN(tag, fmt, ...) __android_log_print(ANDROID_LOG_WARN, "titan-radar", "[%s] " fmt, tag, ##__VA_ARGS__)

namespace titan::radar {

namespace {

const char kB64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string Base64Encode(const uint8_t* data, size_t len) {
    std::string out;
    out.reserve(((len + 2) / 3) * 4);
    size_t i = 0;
    while (i + 3 <= len) {
        uint32_t v = (uint32_t(data[i]) << 16) | (uint32_t(data[i + 1]) << 8) | data[i + 2];
        out.push_back(kB64[(v >> 18) & 0x3F]);
        out.push_back(kB64[(v >> 12) & 0x3F]);
        out.push_back(kB64[(v >> 6) & 0x3F]);
        out.push_back(kB64[v & 0x3F]);
        i += 3;
    }
    if (i < len) {
        uint32_t v = uint32_t(data[i]) << 16;
        if (i + 1 < len) v |= uint32_t(data[i + 1]) << 8;
        out.push_back(kB64[(v >> 18) & 0x3F]);
        out.push_back(kB64[(v >> 12) & 0x3F]);
        out.push_back(i + 1 < len ? kB64[(v >> 6) & 0x3F] : '=');
        out.push_back('=');
    }
    return out;
}

uint64_t NowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

void SleepMs(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

bool SetNonBlocking(int fd) {
    const int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) {
        return false;
    }
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
}

int ConnectTcp(const std::string& host, int port, int timeout_ms) {
    char service[16];
    std::snprintf(service, sizeof(service), "%d", port);
    addrinfo hints{};
    hints.ai_family   = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* res = nullptr;
    if (getaddrinfo(host.c_str(), service, &hints, &res) != 0 || !res) {
        return -1;
    }
    int fd = -1;
    for (addrinfo* p = res; p; p = p->ai_next) {
        int s = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (s < 0) continue;
        if (!SetNonBlocking(s)) {
            close(s);
            continue;
        }
        int rc = connect(s, p->ai_addr, p->ai_addrlen);
        if (rc == 0) {
            int one = 1;
            setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
            fd = s;
            break;
        }
        if (errno != EINPROGRESS) { close(s); continue; }
        pollfd pfd{ s, POLLOUT, 0 };
        int pr = poll(&pfd, 1, timeout_ms);
        if (pr > 0 && (pfd.revents & POLLOUT)) {
            int err = 0; socklen_t el = sizeof(err);
            if (getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &el) == 0 && err == 0) {
                int one = 1;
                setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
                fd = s;
                break;
            }
        }
        close(s);
    }
    freeaddrinfo(res);
    return fd;
}

std::string JsonStringField(const std::string& text, const char* key) {
    std::string needle = "\"";
    needle += key;
    needle += "\"";
    size_t pos = text.find(needle);
    if (pos == std::string::npos) return {};
    pos = text.find(':', pos + needle.size());
    if (pos == std::string::npos) return {};
    ++pos;
    while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\r' || text[pos] == '\n')) {
        ++pos;
    }
    if (pos >= text.size() || text[pos] != '"') return {};
    ++pos;
    std::string out;
    while (pos < text.size()) {
        char c = text[pos++];
        if (c == '"') break;
        if (c == '\\' && pos < text.size()) {
            out.push_back(text[pos++]);
        } else {
            out.push_back(c);
        }
    }
    return out;
}

bool IsAuthRejectError(const std::string& error) {
    return error == "room_not_found"
        || error == "auth_invalid_identity"
        || error == "auth_invalid_sig"
        || error == "auth_required";
}

bool IsAuthRejectCloseCode(uint16_t code) {
    return code == 4001 || code == 4002 || code == 4003 || code == 4005 || code == 4006 || code == 4007;
}

std::string BuildServerErrorText(const std::string& text) {
    const std::string error = JsonStringField(text, "error");
    const std::string message = JsonStringField(text, "message");
    if (!error.empty() && !message.empty()) return error + ": " + message;
    if (!error.empty()) return error;
    if (!message.empty()) return message;
    return text;
}

} // namespace

RadarWsClient::RadarWsClient() = default;

RadarWsClient::~RadarWsClient() { Stop(); }

void RadarWsClient::Start() {
    if (worker_.joinable()) return;
    stop_.store(false);
    if (wake_fd_ < 0) wake_fd_ = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    worker_ = std::thread(&RadarWsClient::ThreadMain, this);
}

void RadarWsClient::Stop() {
    stop_.store(true);
    if (wake_fd_ >= 0) {  // 打断发送线程的 poll,立即退出
        uint64_t one = 1;
        (void)::write(wake_fd_, &one, sizeof(one));
    }
    RuntimeSettingsStore::Instance().WakeUp();
    if (worker_.joinable()) worker_.join();
    if (wake_fd_ >= 0) {
        close(wake_fd_);
        wake_fd_ = -1;
    }
    delete pending_.exchange(nullptr, std::memory_order_acq_rel);
}

void RadarWsClient::PushFrame(std::vector<uint8_t> frame) {
    if (frame.empty()) return;
    auto* nf = new std::vector<uint8_t>(std::move(frame));
    // 原子换入最新帧,丢弃上一帧仍未发送的(latest-wins,零积压)。
    delete pending_.exchange(nf, std::memory_order_acq_rel);
    if (wake_fd_ >= 0) {
        uint64_t one = 1;
        (void)::write(wake_fd_, &one, sizeof(one));
    }
}

bool RadarWsClient::ParseUrl(const std::string& url, std::string& host, int& port, std::string& path) {
    const std::string prefix = "ws://";
    if (url.compare(0, prefix.size(), prefix) != 0) return false;
    size_t i = prefix.size();
    size_t slash = url.find('/', i);
    std::string authority = (slash == std::string::npos) ? url.substr(i) : url.substr(i, slash - i);
    path = (slash == std::string::npos) ? "/" : url.substr(slash);
    if (path.empty()) path = "/";

    size_t colon = authority.find(':');
    if (colon == std::string::npos) {
        host = authority;
        port = 3000;  // 默认
    } else {
        host = authority.substr(0, colon);
        port = std::atoi(authority.substr(colon + 1).c_str());
        if (port <= 0 || port > 65535) port = 3000;
    }
    return !host.empty();
}

void RadarWsClient::ThreadMain() {
    signal(SIGPIPE, SIG_IGN);

    int backoff_ms = 200;
    while (!stop_.load()) {
        auto snap = RuntimeSettingsStore::Instance().Snapshot();
        if (!snap.enabled || snap.broker_url.empty() || snap.room_code.empty()) {
            RuntimeSettingsStore::Instance().WaitForChange(std::chrono::milliseconds(2000));
            backoff_ms = 200;
            continue;
        }
        RunResult result = RunOnce();
        if (stop_.load()) break;
        if (result == RunResult::Clean) {
            backoff_ms = 200;
            continue;
        }
        if (result == RunResult::Fatal) {
            const RuntimeSettings failed = RuntimeSettingsStore::Instance().Snapshot();
            backoff_ms = 200;
            while (!stop_.load()) {
                RuntimeSettingsStore::Instance().WaitForChange(std::chrono::milliseconds(5000));
                const RuntimeSettings cur = RuntimeSettingsStore::Instance().Snapshot();
                if (!cur.enabled || cur.room_code != failed.room_code || cur.broker_url != failed.broker_url) {
                    break;
                }
            }
            continue;
        }
        RuntimeSettingsStore::Instance().SetStatus(RuntimeSettings::WsStatus::Reconnecting);
        int wait = backoff_ms;
        for (int slept = 0; slept < wait && !stop_.load(); slept += 100) SleepMs(100);
        backoff_ms = std::min(backoff_ms * 2, 30000);
    }
    RuntimeSettingsStore::Instance().SetStatus(RuntimeSettings::WsStatus::Idle);
}

RadarWsClient::RunResult RadarWsClient::RunOnce() {
    auto& store = RuntimeSettingsStore::Instance();
    auto snap = store.Snapshot();

    std::string host, path;
    int port = 0;
    if (!ParseUrl(snap.broker_url, host, port, path)) {
        store.SetLastError("broker URL 格式错误");
        store.SetStatus(RuntimeSettings::WsStatus::Error);
        return RunResult::Fatal;
    }

    store.SetStatus(RuntimeSettings::WsStatus::Connecting);
    int fd = ConnectTcp(host, port, 5000);
    if (fd < 0) {
        RWARN("ws", "tcp connect failed host=%s port=%d", host.c_str(), port);
        store.SetLastError("无法连接服务器");
        store.SetStatus(RuntimeSettings::WsStatus::Error);
        return RunResult::Retry;
    }

    if (!DoHandshake(fd, host, port, path)) {
        RWARN("ws", "handshake failed host=%s port=%d path=%s", host.c_str(), port, path.c_str());
        store.SetLastError("WebSocket 握手失败");
        store.SetStatus(RuntimeSettings::WsStatus::Error);
        close(fd);
        return RunResult::Retry;
    }

    if (!SendAuth(fd, snap.room_code)) {
        RWARN("ws", "send auth failed room=%s", snap.room_code.c_str());
        store.SetLastError("auth 发送失败");
        store.SetStatus(RuntimeSettings::WsStatus::Error);
        close(fd);
        return RunResult::Retry;
    }
    store.SetStatus(RuntimeSettings::WsStatus::Authed);

    uint64_t last_recv = NowMs();
    uint64_t last_ping = NowMs();
    bool auth_ok_seen = false;
    while (!stop_.load()) {
        if (!store.IsConnectionCurrent(snap.room_code, snap.broker_url)) {
            close(fd);
            return RunResult::Clean;
        }

        if (auth_ok_seen && !DrainOutgoing(fd)) {
            close(fd);
            return RunResult::Retry;
        }

        if (auth_ok_seen && store.ConsumeConfigDirty()) {
            if (!SendConfig(fd)) {
                close(fd);
                return RunResult::Retry;
            }
        }

        if (NowMs() - last_ping >= 30000) {
            static const uint8_t kPingPayload[4] = { 't', 'n', 0x00, 0x01 };
            if (!SendWsFrame(fd, 0x9, kPingPayload, sizeof(kPingPayload))) {
                RWARN("ws", "send ping failed, reconnecting");
                close(fd);
                return RunResult::Retry;
            }
            last_ping = NowMs();
        }

        // 同时等待:socket 可读 / 新帧到达(wake_fd_)/ 超时(做 ping、心跳检查)。
        // 新帧通过 eventfd 立即唤醒 poll,取代原来 4ms 的 CV 等待地板。
        struct pollfd pfds[2];
        pfds[0] = { fd, POLLIN, 0 };
        pfds[1] = { wake_fd_, POLLIN, 0 };
        const nfds_t nfds = (wake_fd_ >= 0) ? 2 : 1;
        const int timeout_ms = auth_ok_seen ? 250 : 10;
        int pr = poll(pfds, nfds, timeout_ms);
        if (pr < 0) {
            if (errno == EINTR) continue;
            close(fd);
            return RunResult::Retry;
        }
        if (pfds[0].revents & (POLLERR | POLLHUP | POLLNVAL)) {
            close(fd);
            return RunResult::Retry;
        }
        if (nfds > 1 && (pfds[1].revents & POLLIN)) {  // 清 eventfd 计数,下一轮 DrainOutgoing 发最新帧
            uint64_t drained = 0;
            (void)::read(wake_fd_, &drained, sizeof(drained));
        }
        if (pfds[0].revents & POLLIN) {
            ServiceResult service = ServiceFrame(fd);
            if (service == ServiceResult::AuthRejected) {
                close(fd);
                return RunResult::Fatal;
            }
            if (service == ServiceResult::Closed) {
                close(fd);
                return RunResult::Retry;
            }
            last_recv = NowMs();
            if (service == ServiceResult::AuthOk && !auth_ok_seen) {
                auth_ok_seen = true;
                store.SetStatus(RuntimeSettings::WsStatus::Streaming);
            }
        } else if (NowMs() - last_recv > 300000) {
            RWARN("ws", "silent for 5min, reconnecting");
            close(fd);
            return RunResult::Retry;
        }
    }
    close(fd);
    return RunResult::Clean;
}

bool RadarWsClient::DoHandshake(int fd, const std::string& host, int port, const std::string& path) {
    static thread_local std::mt19937 rng(std::random_device{}());
    uint8_t nonce[16];
    for (auto& b : nonce) b = static_cast<uint8_t>(rng() & 0xFF);
    std::string key = Base64Encode(nonce, sizeof(nonce));

    char req[1024];
    int n = std::snprintf(req, sizeof(req),
        "GET %s HTTP/1.1\r\n"
        "Host: %s:%d\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Key: %s\r\n"
        "Sec-WebSocket-Version: 13\r\n"
        "Origin: http://%s:%d\r\n"
        "\r\n",
        path.c_str(), host.c_str(), port, key.c_str(), host.c_str(), port);
    if (n <= 0 || n >= static_cast<int>(sizeof(req))) return false;
    if (!SendAll(fd, reinterpret_cast<uint8_t*>(req), static_cast<size_t>(n))) return false;

    char buf[2048];
    size_t got = 0;
    uint64_t deadline = NowMs() + 5000;
    while (got < sizeof(buf) - 1 && NowMs() < deadline) {
        pollfd pfd{ fd, POLLIN, 0 };
        int pr = poll(&pfd, 1, 500);
        if (pr <= 0) continue;
        ssize_t r = recv(fd, buf + got, sizeof(buf) - 1 - got, 0);
        if (r <= 0) return false;
        got += static_cast<size_t>(r);
        buf[got] = '\0';
        if (std::strstr(buf, "\r\n\r\n")) break;
    }
    buf[got] = '\0';
    return std::strstr(buf, " 101 ") != nullptr;
}

bool RadarWsClient::SendAuth(int fd, const std::string& room) {
    char msg[256];
    int n = std::snprintf(msg, sizeof(msg),
            "{\"type\":\"auth\",\"role\":\"host\",\"room\":\"%s\"}", room.c_str());
    if (n <= 0 || n >= static_cast<int>(sizeof(msg))) return false;
    if (!SendWsText(fd, std::string(msg, n))) return false;

    SendConfig(fd);
    RuntimeSettingsStore::Instance().ConsumeConfigDirty();
    return true;
}

bool RadarWsClient::SendConfig(int fd) {
    const RuntimeSettings s = RuntimeSettingsStore::Instance().Snapshot();
    char cfg[256];
    int cn = std::snprintf(cfg, sizeof(cfg),
        "{\"type\":\"config\",\"webFps\":%d,\"radarX\":%.1f,\"radarY\":%.1f,"
        "\"radarSize\":%.1f,\"radarScale\":%.1f,\"smallMap\":%s}",
        s.web_fps, s.radar_x, s.radar_y, s.radar_size, s.radar_scale,
        s.small_map_mode ? "true" : "false");
    if (cn <= 0 || cn >= static_cast<int>(sizeof(cfg))) return false;
    return SendWsText(fd, std::string(cfg, cn));
}

bool RadarWsClient::DrainOutgoing(int fd) {
    std::unique_ptr<std::vector<uint8_t>> frame(
        pending_.exchange(nullptr, std::memory_order_acq_rel));
    if (!frame) return true;
    if (!SendWsBinary(fd, frame->data(), frame->size())) {
        RWARN("ws", "send binary failed bytes=%zu", frame->size());
        return false;
    }
    RuntimeSettingsStore::Instance().IncrementFramesSent();
    return true;
}

RadarWsClient::ServiceResult RadarWsClient::ServiceFrame(int fd) {
    uint8_t hdr[2];
    if (!RecvAll(fd, hdr, 2, 5000)) return ServiceResult::Closed;
    const bool fin = (hdr[0] & 0x80) != 0;
    (void)fin;
    const uint8_t opcode = hdr[0] & 0x0F;
    const bool masked = (hdr[1] & 0x80) != 0;
    uint64_t payload_len = hdr[1] & 0x7F;
    if (payload_len == 126) {
        uint8_t ext[2];
        if (!RecvAll(fd, ext, 2, 5000)) return ServiceResult::Closed;
        payload_len = (uint64_t(ext[0]) << 8) | ext[1];
    } else if (payload_len == 127) {
        uint8_t ext[8];
        if (!RecvAll(fd, ext, 8, 5000)) return ServiceResult::Closed;
        payload_len = 0;
        for (int i = 0; i < 8; ++i) payload_len = (payload_len << 8) | ext[i];
    }
    uint8_t mask[4] = {};
    if (masked) {
        if (!RecvAll(fd, mask, 4, 5000)) return ServiceResult::Closed;
    }
    if (payload_len > 65536) {
        RWARN("ws", "oversized frame %llu, drop", (unsigned long long)payload_len);
        std::vector<uint8_t> sink(4096);
        uint64_t left = payload_len;
        while (left > 0) {
            size_t take = static_cast<size_t>(std::min<uint64_t>(left, sink.size()));
            if (!RecvAll(fd, sink.data(), take, 5000)) return ServiceResult::Closed;
            left -= take;
        }
        return ServiceResult::Closed;
    }
    std::vector<uint8_t> payload(static_cast<size_t>(payload_len));
    if (payload_len > 0) {
        if (!RecvAll(fd, payload.data(), payload.size(), 5000)) return ServiceResult::Closed;
        if (masked) {
            for (size_t i = 0; i < payload.size(); ++i) payload[i] ^= mask[i & 3];
        }
    }

    if (opcode == 0x8) {
        uint16_t code = 0;
        std::string reason;
        if (payload.size() >= 2) {
            code = (uint16_t(payload[0]) << 8) | payload[1];
            if (payload.size() > 2) reason.assign(reinterpret_cast<const char*>(payload.data() + 2), payload.size() - 2);
        }
        if (code) {
            char msg[160];
            int n = std::snprintf(msg, sizeof(msg), "server close %u%s%s",
                                  code, reason.empty() ? "" : ": ", reason.c_str());
            if (n > 0) RuntimeSettingsStore::Instance().SetLastError(std::string(msg, static_cast<size_t>(std::min(n, static_cast<int>(sizeof(msg) - 1)))));
            RWARN("ws", "server close frame code=%u reason=%s", code, reason.c_str());
            return IsAuthRejectCloseCode(code) ? ServiceResult::AuthRejected : ServiceResult::Closed;
        }
        return ServiceResult::Closed;
    } else if (opcode == 0x9) {
        return SendWsFrame(fd, 0xA, payload.data(), payload.size()) ? ServiceResult::Ok : ServiceResult::Closed;
    } else if (opcode == 0x1) {
        std::string txt(reinterpret_cast<char*>(payload.data()), payload.size());
        if (txt.find("\"error\"") != std::string::npos) {
            const std::string error = JsonStringField(txt, "error");
            const std::string user_error = BuildServerErrorText(txt);
            RuntimeSettingsStore::Instance().SetLastError(user_error);
            RWARN("ws", "broker error: %s", txt.c_str());
            return IsAuthRejectError(error) ? ServiceResult::AuthRejected : ServiceResult::Closed;
        }
        if (JsonStringField(txt, "type") == "auth_ok" && JsonStringField(txt, "role") == "host") {
            return ServiceResult::AuthOk;
        }
    }
    return ServiceResult::Ok;
}

bool RadarWsClient::SendAll(int fd, const uint8_t* data, size_t len) {
    constexpr int kSendPollTimeoutMs = 250;
    constexpr int kTotalSendTimeoutMs = 900;
    const uint64_t deadline = NowMs() + kTotalSendTimeoutMs;
    size_t off = 0;
    while (off < len) {
        ssize_t r = send(fd, data + off, len - off, MSG_NOSIGNAL);
        if (r > 0) { off += static_cast<size_t>(r); continue; }
        if (r < 0 && errno == EINTR) {
            continue;
        }
        if (r < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            if (NowMs() >= deadline) return false;
            pollfd pfd{ fd, POLLOUT, 0 };
            if (poll(&pfd, 1, kSendPollTimeoutMs) <= 0) return false;
            if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) return false;
            continue;
        }
        return false;
    }
    return true;
}

bool RadarWsClient::RecvAll(int fd, uint8_t* out, size_t len, int timeout_ms) {
    size_t off = 0;
    uint64_t deadline = NowMs() + timeout_ms;
    while (off < len) {
        if (NowMs() > deadline) return false;
        pollfd pfd{ fd, POLLIN, 0 };
        int pr = poll(&pfd, 1, std::min<int>(500, timeout_ms));
        if (pr < 0) return false;
        if (pr == 0) continue;
        ssize_t r = recv(fd, out + off, len - off, 0);
        if (r > 0) { off += static_cast<size_t>(r); continue; }
        if (r == 0) return false;
        if (errno == EAGAIN || errno == EWOULDBLOCK) continue;
        return false;
    }
    return true;
}

bool RadarWsClient::SendWsText(int fd, const std::string& text) {
    return SendWsFrame(fd, 0x1, reinterpret_cast<const uint8_t*>(text.data()), text.size());
}

bool RadarWsClient::SendWsBinary(int fd, const uint8_t* data, size_t len) {
    return SendWsFrame(fd, 0x2, data, len);
}

bool RadarWsClient::SendWsFrame(int fd, uint8_t opcode, const uint8_t* data, size_t len) {
    uint8_t hdr[14];
    size_t hi = 0;
    hdr[hi++] = 0x80 | (opcode & 0x0F);
    if (len < 126) {
        hdr[hi++] = 0x80 | static_cast<uint8_t>(len);
    } else if (len <= 0xFFFF) {
        hdr[hi++] = 0x80 | 126;
        hdr[hi++] = static_cast<uint8_t>((len >> 8) & 0xFF);
        hdr[hi++] = static_cast<uint8_t>(len & 0xFF);
    } else {
        hdr[hi++] = 0x80 | 127;
        for (int i = 7; i >= 0; --i) hdr[hi++] = static_cast<uint8_t>((len >> (i * 8)) & 0xFF);
    }
    static thread_local std::mt19937 rng(std::random_device{}());
    uint8_t mask[4];
    for (auto& b : mask) b = static_cast<uint8_t>(rng() & 0xFF);
    std::memcpy(hdr + hi, mask, 4);
    hi += 4;
    if (!SendAll(fd, hdr, hi)) return false;
    if (len == 0) return true;
    constexpr size_t kChunk = 4096;
    uint8_t buf[kChunk];
    size_t off = 0;
    while (off < len) {
        size_t take = std::min<size_t>(len - off, kChunk);
        for (size_t i = 0; i < take; ++i) buf[i] = data[off + i] ^ mask[(off + i) & 3];
        if (!SendAll(fd, buf, take)) return false;
        off += take;
    }
    return true;
}

} // namespace titan::radar
