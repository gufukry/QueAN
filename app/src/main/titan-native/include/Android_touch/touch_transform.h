#pragma once

#include "VectorStruct.h"

namespace TouchTransform {

struct ScreenSize {
    float long_edge = 0.0f;
    float short_edge = 0.0f;
};

ScreenSize MakeScreenSize(const My_Vector2& size);
int NormalizeOrientation(int orientation, const ScreenSize& screen);

My_Vector2 PortraitToDisplay(const My_Vector2& portrait_pos,
                             const ScreenSize& screen,
                             int orientation);

My_Vector2 DisplayToPortrait(const My_Vector2& display_pos,
                             const ScreenSize& screen,
                             int orientation);

My_Vector2 DisplayToPhysicalNoScale(const My_Vector2& display_pos,
                                    const ScreenSize& screen,
                                    int orientation);

My_Vector2 RawTouchToDisplay(const My_Vector2& raw_pos,
                             const My_Vector2& touch_scale,
                             const ScreenSize& screen,
                             int orientation,
                             bool other_touch);

}  // namespace TouchTransform
