#include "radar_module.h"

#include "../game/reader.h"
#include "radar_protocol.h"
#include "radar_settings.h"
#include "radar_ws_client.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace titan::radar {
namespace {

struct ModuleState {
    std::unique_ptr<RadarWsClient> ws;
    bool started = false;
    // 精确比较上一份已推送字节；保留容量，避免哈希碰撞吞掉更新。
    std::vector<uint8_t> last_frame_bytes;
    bool has_last_frame = false;
    uint64_t last_sent_ms = 0;
};

ModuleState g_state;
std::mutex g_mu;

// 发送节流的时间戳提到 g_mu 之外。g_mu 跟 WS 网络线程共用(RadarShutdown/StartIfNeeded/
// PushFrame 都在里面),而 RadarTick 每个 reader 拍(最高 240Hz)都调一次、真正要发的
// 只有 send_hz(默认远低于此)那几拍 —— 剩下 90%+ 的拍原来是"先跟网络线程抢到锁,
// 再发现还没到点直接 return"。现在没到点连锁都不碰。
std::atomic<uint64_t> g_last_tick_us{0};

// 静止时(买枪期/架点)编码结果逐字节相同 → 不重发,省上行带宽/网页 CPU。
// 但至少每 kKeyframeIntervalMs 强制补一帧关键帧,给新加入或漏帧的观众兜底,
// 并让服务端的 last_recv 心跳不至于误判静默。网页端自带插值,视觉零损失。
constexpr uint64_t kKeyframeIntervalMs = 1000;

uint64_t NowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

uint64_t NowUs() {
    using namespace std::chrono;
    return duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count();
}

std::string TrimWhitespace(std::string s) {
    auto issp = [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    while (!s.empty() && issp(s.back()))  s.pop_back();
    size_t i = 0;
    while (i < s.size() && issp(s[i])) ++i;
    return s.substr(i);
}

std::string LoadBrokerUrlFromDisk() {
    std::ifstream f(kBrokerUrlFile);
    if (!f.is_open()) return {};
    std::string line;
    std::getline(f, line);
    line = TrimWhitespace(line);
    if (line == "ws://45.192.108.9:3000" ||
        line == "ws://45.192.108.9:3000/" ||
        line == "ws://23.141.84.42:3000" ||
        line == "ws://23.141.84.42:3000/") return kDefaultBrokerUrl;
    return line;
}

void StartIfNeeded() {
    if (g_state.started) return;
    g_state.ws = std::make_unique<RadarWsClient>();

    // 优先级:磁盘文件 > 默认硬编码兜底。UI 之后 SetBrokerUrl(...) 可覆盖。
    auto& store = RuntimeSettingsStore::Instance();
    std::string url = LoadBrokerUrlFromDisk();
    if (url.empty()) {
        if (store.Snapshot().broker_url.empty()) {
            url = kDefaultBrokerUrl;
        }
    }
    if (!url.empty()) store.SetBrokerUrl(url);

    g_state.ws->Start();
    g_state.started = true;
}

// 微秒精度避免高刷新率被整数毫秒取整后产生系统性频率偏差。
uint64_t CurrentTickIntervalUs(int send_hz) {
    int hz = std::clamp(send_hz, kSendHzMin, kSendHzMax);
    return static_cast<uint64_t>(std::max(1, 1000000 / hz));
}

} // namespace

void RadarShutdown() {
    std::lock_guard<std::mutex> g(g_mu);
    if (g_state.ws) {
        g_state.ws->Stop();
        g_state.ws.reset();
    }
    g_state.started = false;
}

void RadarTick(const FDataReader& reader) {
    auto& settings = RuntimeSettingsStore::Instance();
    int send_hz = kSendHzDefault;
    if (!settings.GetSendHzIfEnabled(send_hz)) return;

    // 锁外限流:没到发送点就直接走,不去碰跟网络线程共用的 g_mu。
    const uint64_t now_us = NowUs();
    const uint64_t tick_interval_us = CurrentTickIntervalUs(send_hz);
    const uint64_t last_tick_us = g_last_tick_us.load(std::memory_order_relaxed);
    if (now_us - last_tick_us < tick_interval_us) return;
    g_last_tick_us.store(now_us, std::memory_order_relaxed);

    std::lock_guard<std::mutex> g(g_mu);
    StartIfNeeded();
    const uint64_t now = NowMs();

    const MapId map_id = DetectCurrentMap();

    RadarFrame frame = BuildRadarFrame(
        map_id,
        reader.GetSelfData(),
        reader.GetCharacters(),
        reader.GetSpikeState());

    std::vector<uint8_t> bytes;
    EncodeFrame(frame, bytes);

    // 只跳过完全相同的字节；移动帧可早停比较，不必串行散列整帧。
    const bool same = g_state.has_last_frame &&
                      bytes == g_state.last_frame_bytes;
    const bool keyframe_due = (now - g_state.last_sent_ms) >= kKeyframeIntervalMs;
    if (same && !keyframe_due) return;

    g_state.last_frame_bytes.assign(bytes.begin(), bytes.end());
    g_state.has_last_frame = true;
    g_state.last_sent_ms = now;
    if (g_state.ws) g_state.ws->PushFrame(std::move(bytes));
}

} // namespace titan::radar
