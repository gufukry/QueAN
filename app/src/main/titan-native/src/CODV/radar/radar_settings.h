#pragma once

#include "../state/cheat_state.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <string>

namespace titan::radar {

constexpr const char* kBrokerUrlFile = "/data/local/tmp/duobaan/radar_broker.txt";

constexpr const char* kDefaultBrokerUrl = "ws://45.207.218.204:80";

constexpr int kSendHzMin = 1;
constexpr int kSendHzMax = 60;
constexpr int kSendHzDefault = 60;    // 默认满速共享;UI 仍可下调

constexpr int kWebFpsMin = 1;
constexpr int kWebFpsMax = 144;
constexpr int kWebFpsDefault = 60;

// Live Zenith globals: radarCoord={400,400}, radarSize=100, scaling=50,
// RadarAgentIcon=false, RadarIconSize=14.
constexpr float kRadarXMin = 0.0f, kRadarXMax = 1000.0f, kRadarXDefault = 400.0f;
constexpr float kRadarYMin = 0.0f, kRadarYMax = 1000.0f, kRadarYDefault = 400.0f;
constexpr float kRadarSizeMin = 10.0f, kRadarSizeMax = 300.0f, kRadarSizeDefault = 100.0f;
constexpr float kRadarScaleMin = 1.0f, kRadarScaleMax = 200.0f, kRadarScaleDefault = 50.0f;
constexpr float kRadarIconSizeMin = 8.0f, kRadarIconSizeMax = 40.0f, kRadarIconSizeDefault = 14.0f;

struct RuntimeSettings {
    std::string broker_url;

    bool enabled = false;
    std::string room_code;            // 6 位数字,enabled=false 时为空
    std::string share_url;            // 可直接在浏览器打开的房间链接
    int  send_hz = kSendHzDefault;    // 推流频率(传输速率 Hz),手机→服务器,UI 可调
    int  web_fps = kWebFpsDefault;    // 网页端目标渲染帧率(FPS),随 config 帧发给浏览器

    float radar_x        = kRadarXDefault;
    float radar_y        = kRadarYDefault;
    float radar_size     = kRadarSizeDefault;
    float radar_scale    = kRadarScaleDefault;
    bool  small_map_mode = false;     // 小地图模式;随 config 帧发给浏览器并参与绘制分支
    bool  radar_agent_icon = false;
    float radar_icon_size = kRadarIconSizeDefault;

    enum class WsStatus {
        Idle,         // enabled=false
        Connecting,   // 正在 TCP / 握手
        Authed,       // 已发 auth,握手通过
        Streaming,    // 收到 auth_ok,正在推帧
        Reconnecting, // 断了等下一次重试
        Error,        // 最近一次错误
    };
    WsStatus ws_status = WsStatus::Idle;
    std::string ws_last_error;        // 给用户看的最近一次错误描述
    uint64_t   frames_sent = 0;       // 累计已推帧数,方便调试
};

class RuntimeSettingsStore {
public:
    static RuntimeSettingsStore& Instance();

    RuntimeSettings Snapshot() const;
    bool GetSendHzIfEnabled(int& out) const;
    bool IsConnectionCurrent(const std::string& room, const std::string& url) const;
    void ApplyConfig(const RadarCheats& config);

    void SetEnabled(bool on);
    void SetBrokerUrl(std::string url);

    void SetSendHz(int hz);

    void SetWebFps(int fps);

    void SetRadarX(float v);
    void SetRadarY(float v);
    void SetRadarSize(float v);
    void SetRadarScale(float v);
    void SetSmallMapMode(bool on);
    void SetRadarAgentIcon(bool on);
    void SetRadarIconSize(float v);

    bool ConsumeConfigDirty();

    void SetStatus(RuntimeSettings::WsStatus s);
    void SetLastError(std::string msg);
    void IncrementFramesSent();

    bool WaitForChange(std::chrono::milliseconds timeout) const;

    void WakeUp() const;

private:
    RuntimeSettingsStore() = default;
    std::string GenerateRoomCodeLocked();
    std::string BuildShareUrlLocked() const;
    void NotifyChangedLocked();

    mutable std::mutex mu_;
    mutable std::condition_variable change_cv_;
    RuntimeSettings state_;
    bool config_dirty_ = false;       // 雷达显示参数/webFps 变化待补发 config 帧
};

} // namespace titan::radar
