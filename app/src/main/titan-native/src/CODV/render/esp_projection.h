#pragma once

#include "../game/reader.h"

namespace titan::codv {

// self_override 非空且 bCameraValid 时,优先用它的相机数据覆盖 reader snapshot 里的相机字段,
// 让 ESP 投影使用与当前帧同步的相机。
void DrawEspFromReader(const FReaderSnapshot& reader,
                       const CheatConfig& config,
                       float screen_w,
                       float screen_h,
                       const FSelfData* self_override = nullptr);

} // namespace titan::codv
