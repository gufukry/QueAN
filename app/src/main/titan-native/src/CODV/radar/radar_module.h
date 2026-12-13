#pragma once

// Titan 网页雷达 - 集成入口
//
// 把 reader 已经读好的玩家/spike 数据,5Hz 节流地打包成二进制帧推给 WebSocket 客户端。
// 不做任何新内存读;不依赖 ImGui 渲染线程。
//
// 生命周期:
//   - 第一次 Tick() 时懒启动(读 broker URL 配置文件 + 启动 WS 线程)
//   - Shutdown() 由 codv::Shutdown 在程序退出时调
//   - Tick() 每帧从 codv_runtime 主循环调一次,内部 5Hz 节流

class FDataReader;

namespace titan::radar {

void RadarShutdown();

// 每帧调一次;内部节流到 5Hz。
// reader 必须已经完成本帧 UpdateFrame。
void RadarTick(const FDataReader& reader);

} // namespace titan::radar
