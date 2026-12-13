#pragma once

// 悬浮窗内置俯视雷达 (ImGui ForegroundDrawList)。
//
// 对齐 Zenith sub_498E68 (IDA zenith_core)：
//   投影: rel=(self-world)/scaling, angle=yaw-90, rot=(c,s) 矩阵
//   标记: ±30° FOV 折线 + RadarAgentIcon(英雄头像) / 圆点 fallback
//   像素半径: radarSize*0.7/100*225；世界除数: scaling（配置键，对应 radar_scale）
//   小地图命中地图表时改用地图中心，并用 mapScale*(100/radarSize) 做世界除数。
//
// 开关 cfg.misc.show_overlay_minimap;画布复用 RuntimeSettings.radar_x/y/size/scale。
// 入口: DrawEspFromReader 主循环末尾调用一次,与 ESP 使用同源 CameraRotation。

#include "../game/reader.h"
#include "../state/cheat_state.h"

namespace titan::radar {

// self_override 非空且 bCameraValid 时,优先用它的相机 POV 旋转,与 DrawEspFromReader 同源。
void DrawOverlayMinimap(const FReaderSnapshot& snapshot,
                        const CheatConfig& cfg,
                        const FSelfData* self_override = nullptr);

} // namespace titan::radar
