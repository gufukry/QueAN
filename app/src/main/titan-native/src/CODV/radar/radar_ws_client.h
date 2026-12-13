#pragma once


#include <atomic>
#include <cstdint>
#include <string>
#include <thread>
#include <vector>

namespace titan::radar {

class RadarWsClient {
public:
    RadarWsClient();
    ~RadarWsClient();

    void Start();
    void Stop();

    void PushFrame(std::vector<uint8_t> frame);

private:
    void ThreadMain();
    enum class RunResult {
        Clean,      // 正常关闭(用户改配置/请求 stop)
        Retry,      // 临时断开,需要退避重连
        Fatal,      // 服务端明确拒绝 auth,等待用户改房间/地址
    };
    enum class ServiceResult {
        Ok,
        AuthOk,
        AuthRejected,
        Closed,
    };

    RunResult RunOnce();   // 完整跑一次连接周期
    bool DoHandshake(int fd, const std::string& host, int port, const std::string& path);
    bool SendAuth(int fd, const std::string& room);
    bool SendConfig(int fd);   // 发一条 config 帧:webFps + 雷达显示参数(radarX/Y/size/scale/smallMap)
    bool DrainOutgoing(int fd);
    ServiceResult ServiceFrame(int fd);  // 处理一帧服务端推过来的内容(ping/close/data)
    bool ParseUrl(const std::string& url, std::string& host, int& port, std::string& path);

    bool SendAll(int fd, const uint8_t* data, size_t len);
    bool RecvAll(int fd, uint8_t* out, size_t len, int timeout_ms);
    bool SendWsText(int fd, const std::string& text);
    bool SendWsBinary(int fd, const uint8_t* data, size_t len);
    bool SendWsFrame(int fd, uint8_t opcode, const uint8_t* data, size_t len);

    std::thread worker_;
    std::atomic<bool> stop_{false};

    // 生产者→发送线程:无锁单槽信箱(latest-wins)+ eventfd 唤醒。
    // 对齐对方 wscoord 的原子交接,消除 mutex/CV 的 4ms 唤醒延迟地板:
    // 推新帧即原子换入并丢弃上一帧未发的,发送线程 poll 到 wake_fd_ 立即取走。
    std::atomic<std::vector<uint8_t>*> pending_{nullptr};
    int wake_fd_ = -1;
};

} // namespace titan::radar
