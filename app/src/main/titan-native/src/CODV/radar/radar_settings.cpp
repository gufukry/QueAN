#include "radar_settings.h"

#include <algorithm>
#include <random>
#include <string>

namespace titan::radar {

RuntimeSettingsStore& RuntimeSettingsStore::Instance() {
    static RuntimeSettingsStore instance;
    return instance;
}

RuntimeSettings RuntimeSettingsStore::Snapshot() const {
    std::lock_guard<std::mutex> g(mu_);
    return state_;
}

bool RuntimeSettingsStore::GetSendHzIfEnabled(int& out) const {
    std::lock_guard<std::mutex> lock(mu_);
    if (!state_.enabled) return false;
    out = state_.send_hz;
    return true;
}

bool RuntimeSettingsStore::IsConnectionCurrent(
        const std::string& room, const std::string& url) const {
    std::lock_guard<std::mutex> lock(mu_);
    return state_.enabled && state_.room_code == room && state_.broker_url == url;
}

void RuntimeSettingsStore::ApplyConfig(const RadarCheats& config) {
    std::lock_guard<std::mutex> lock(mu_);
    bool changed = false;
    bool config_changed = false;
    auto assign_config = [&](auto& target, const auto& value) {
        if (target == value) return;
        target = value;
        changed = true;
        config_changed = true;
    };

    assign_config(state_.send_hz, std::clamp(config.send_hz, kSendHzMin, kSendHzMax));
    assign_config(state_.web_fps, std::clamp(config.web_fps, kWebFpsMin, kWebFpsMax));
    assign_config(state_.radar_x, std::clamp(config.radar_x, kRadarXMin, kRadarXMax));
    assign_config(state_.radar_y, std::clamp(config.radar_y, kRadarYMin, kRadarYMax));
    assign_config(state_.radar_size, std::clamp(config.radar_size, kRadarSizeMin, kRadarSizeMax));
    assign_config(state_.radar_scale, std::clamp(config.radar_scale, kRadarScaleMin, kRadarScaleMax));
    assign_config(state_.small_map_mode, config.small_map_mode);
    assign_config(state_.radar_agent_icon, config.radar_agent_icon);
    assign_config(state_.radar_icon_size,
                  std::clamp(config.radar_icon_size, kRadarIconSizeMin, kRadarIconSizeMax));

    if (state_.enabled != config.enabled) {
        state_.enabled = config.enabled;
        changed = true;
        if (config.enabled) {
            state_.room_code = GenerateRoomCodeLocked();
            state_.share_url = BuildShareUrlLocked();
            state_.ws_status = RuntimeSettings::WsStatus::Connecting;
            state_.ws_last_error.clear();
            state_.frames_sent = 0;
        } else {
            state_.room_code.clear();
            state_.share_url.clear();
            state_.ws_status = RuntimeSettings::WsStatus::Idle;
            state_.ws_last_error.clear();
        }
    }
    if (config_changed) config_dirty_ = true;
    if (changed) NotifyChangedLocked();
}

void RuntimeSettingsStore::SetEnabled(bool on) {
    std::lock_guard<std::mutex> lock(mu_);
    if (state_.enabled == on) return;
    state_.enabled = on;
    if (on) {
        state_.room_code = GenerateRoomCodeLocked();
        state_.share_url = BuildShareUrlLocked();
        state_.ws_status = RuntimeSettings::WsStatus::Connecting;
        state_.frames_sent = 0;
    } else {
        state_.room_code.clear();
        state_.share_url.clear();
        state_.ws_status = RuntimeSettings::WsStatus::Idle;
    }
    state_.ws_last_error.clear();
    NotifyChangedLocked();
}

std::string RuntimeSettingsStore::GenerateRoomCodeLocked() {
    static thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> first(1, 9);
    std::uniform_int_distribution<int> rest(0, 9);
    char buf[7];
    buf[0] = static_cast<char>('0' + first(rng));
    for (int i = 1; i < 6; ++i) buf[i] = static_cast<char>('0' + rest(rng));
    buf[6] = '\0';
    return std::string(buf, 6);
}

std::string RuntimeSettingsStore::BuildShareUrlLocked() const {
    if (state_.broker_url.empty() || state_.room_code.empty()) return {};
    std::string url = state_.broker_url;
    if (url.rfind("ws://", 0) == 0) {
        url.replace(0, 5, "http://");
    } else if (url.rfind("wss://", 0) == 0) {
        url.replace(0, 6, "https://");
    }
    while (!url.empty() && url.back() == '/') url.pop_back();
    url += "/";
    url += state_.room_code;
    return url;
}

void RuntimeSettingsStore::NotifyChangedLocked() {
    change_cv_.notify_all();
}

void RuntimeSettingsStore::SetBrokerUrl(std::string url) {
    {
        std::lock_guard<std::mutex> g(mu_);
        if (state_.broker_url == url) return;
        state_.broker_url = std::move(url);
        state_.share_url = BuildShareUrlLocked();
        NotifyChangedLocked();
    }
}

void RuntimeSettingsStore::SetSendHz(int hz) {
    int clamped = std::clamp(hz, kSendHzMin, kSendHzMax);
    std::lock_guard<std::mutex> g(mu_);
    if (state_.send_hz == clamped) return;
    state_.send_hz = clamped;
    config_dirty_ = true;
    NotifyChangedLocked();
}

void RuntimeSettingsStore::SetWebFps(int fps) {
    int clamped = std::clamp(fps, kWebFpsMin, kWebFpsMax);
    std::lock_guard<std::mutex> g(mu_);
    if (state_.web_fps == clamped) return;
    state_.web_fps = clamped;
    config_dirty_ = true;
    NotifyChangedLocked();
}

void RuntimeSettingsStore::SetRadarX(float v) {
    float c = std::clamp(v, kRadarXMin, kRadarXMax);
    std::lock_guard<std::mutex> g(mu_);
    if (state_.radar_x == c) return;
    state_.radar_x = c;
    config_dirty_ = true;
    NotifyChangedLocked();
}

void RuntimeSettingsStore::SetRadarY(float v) {
    float c = std::clamp(v, kRadarYMin, kRadarYMax);
    std::lock_guard<std::mutex> g(mu_);
    if (state_.radar_y == c) return;
    state_.radar_y = c;
    config_dirty_ = true;
    NotifyChangedLocked();
}

void RuntimeSettingsStore::SetRadarSize(float v) {
    float c = std::clamp(v, kRadarSizeMin, kRadarSizeMax);
    std::lock_guard<std::mutex> g(mu_);
    if (state_.radar_size == c) return;
    state_.radar_size = c;
    config_dirty_ = true;
    NotifyChangedLocked();
}

void RuntimeSettingsStore::SetRadarScale(float v) {
    float c = std::clamp(v, kRadarScaleMin, kRadarScaleMax);
    std::lock_guard<std::mutex> g(mu_);
    if (state_.radar_scale == c) return;
    state_.radar_scale = c;
    config_dirty_ = true;
    NotifyChangedLocked();
}

void RuntimeSettingsStore::SetSmallMapMode(bool on) {
    std::lock_guard<std::mutex> g(mu_);
    if (state_.small_map_mode == on) return;
    state_.small_map_mode = on;
    config_dirty_ = true;
    NotifyChangedLocked();
}

void RuntimeSettingsStore::SetRadarAgentIcon(bool on) {
    std::lock_guard<std::mutex> g(mu_);
    if (state_.radar_agent_icon == on) return;
    state_.radar_agent_icon = on;
    config_dirty_ = true;
    NotifyChangedLocked();
}

void RuntimeSettingsStore::SetRadarIconSize(float v) {
    const float c = std::clamp(v, kRadarIconSizeMin, kRadarIconSizeMax);
    std::lock_guard<std::mutex> g(mu_);
    if (state_.radar_icon_size == c) return;
    state_.radar_icon_size = c;
    config_dirty_ = true;
    NotifyChangedLocked();
}

bool RuntimeSettingsStore::ConsumeConfigDirty() {
    std::lock_guard<std::mutex> g(mu_);
    bool d = config_dirty_;
    config_dirty_ = false;
    return d;
}

void RuntimeSettingsStore::SetStatus(RuntimeSettings::WsStatus s) {
    std::lock_guard<std::mutex> g(mu_);
    state_.ws_status = s;
}

void RuntimeSettingsStore::SetLastError(std::string msg) {
    std::lock_guard<std::mutex> g(mu_);
    state_.ws_last_error = std::move(msg);
}

void RuntimeSettingsStore::IncrementFramesSent() {
    std::lock_guard<std::mutex> g(mu_);
    state_.frames_sent += 1;
}

bool RuntimeSettingsStore::WaitForChange(std::chrono::milliseconds timeout) const {
    std::unique_lock<std::mutex> g(mu_);
    return change_cv_.wait_for(g, timeout) == std::cv_status::no_timeout;
}

void RuntimeSettingsStore::WakeUp() const {
    std::lock_guard<std::mutex> g(mu_);
    change_cv_.notify_all();
}

} // namespace titan::radar
