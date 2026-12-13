#include "touch_transform.h"
#include <algorithm>
#include <cmath>

namespace TouchTransform {
namespace {

float ClampFinite(float value, float lo, float hi) {
    if (!std::isfinite(value)) {
        return lo;
    }
    return std::clamp(value, lo, hi);
}

}  // namespace

ScreenSize MakeScreenSize(const My_Vector2& size) {
    ScreenSize out;
    out.long_edge = std::max(size.x, size.y);
    out.short_edge = std::min(size.x, size.y);
    if (out.long_edge < 1.0f) {
        out.long_edge = 1.0f;
    }
    if (out.short_edge < 1.0f) {
        out.short_edge = 1.0f;
    }
    return out;
}

int NormalizeOrientation(int orientation, const ScreenSize& screen) {
    (void)screen;
    orientation = std::clamp(orientation, 0, 3);
    return orientation;
}

My_Vector2 PortraitToDisplay(const My_Vector2& portrait_pos,
                             const ScreenSize& screen,
                             int orientation) {
    const float px = ClampFinite(portrait_pos.x, 0.0f, screen.short_edge);
    const float py = ClampFinite(portrait_pos.y, 0.0f, screen.long_edge);
    float sx = 0.0f;
    float sy = 0.0f;
    switch (NormalizeOrientation(orientation, screen)) {
        case 3:
            sx = screen.long_edge - py;
            sy = px;
            break;
        case 2:
            sx = screen.long_edge - py;
            sy = screen.short_edge - px;
            break;
        case 0:
            sx = px;
            sy = py;
            break;
        case 1:
        default:
            sx = py;
            sy = screen.short_edge - px;
            break;
    }
    return {ClampFinite(sx, 0.0f, screen.long_edge),
            ClampFinite(sy, 0.0f, screen.short_edge)};
}

My_Vector2 DisplayToPortrait(const My_Vector2& display_pos,
                             const ScreenSize& screen,
                             int orientation) {
    const float sx = ClampFinite(display_pos.x, 0.0f, screen.long_edge);
    const float sy = ClampFinite(display_pos.y, 0.0f, screen.short_edge);
    float px = 0.0f;
    float py = 0.0f;
    switch (NormalizeOrientation(orientation, screen)) {
        case 3:
            px = sy;
            py = screen.long_edge - sx;
            break;
        case 2:
            px = screen.short_edge - sy;
            py = screen.long_edge - sx;
            break;
        case 0:
            px = sx;
            py = sy;
            break;
        case 1:
        default:
            px = screen.short_edge - sy;
            py = sx;
            break;
    }
    return {ClampFinite(px, 0.0f, screen.short_edge),
            ClampFinite(py, 0.0f, screen.long_edge)};
}

My_Vector2 DisplayToPhysicalNoScale(const My_Vector2& display_pos,
                                    const ScreenSize& screen,
                                    int orientation) {
    const float sx = ClampFinite(display_pos.x, 0.0f, screen.long_edge);
    const float sy = ClampFinite(display_pos.y, 0.0f, screen.short_edge);
    switch (NormalizeOrientation(orientation, screen)) {
        case 3:
            return {sy, screen.long_edge - sx};
        case 2:
            return {screen.long_edge - sx, screen.short_edge - sy};
        case 0:
            return {sx, sy};
        case 1:
        default:
            return {screen.short_edge - sy, sx};
    }
}

My_Vector2 RawTouchToDisplay(const My_Vector2& raw_pos,
                             const My_Vector2& touch_scale,
                             const ScreenSize& screen,
                             int orientation,
                             bool other_touch) {
    const float sx = touch_scale.x > 0.0f ? raw_pos.x / touch_scale.x : raw_pos.x;
    const float sy = touch_scale.y > 0.0f ? raw_pos.y / touch_scale.y : raw_pos.y;
    orientation = std::clamp(orientation, 0, 3);

    if (other_touch) {
        float x = 0.0f;
        float y = 0.0f;
        switch (orientation) {
            case 1:
                x = sx;
                y = sy;
                break;
            case 2:
                x = screen.short_edge - sx;
                y = sy;
                break;
            case 3:
                x = screen.short_edge - sx;
                y = screen.long_edge - sy;
                break;
            case 0:
            default:
                x = screen.short_edge - sy;
                y = sx;
                break;
        }
        return {ClampFinite(x, 0.0f, screen.long_edge),
                ClampFinite(y, 0.0f, screen.short_edge)};
    }

    switch (orientation) {
        case 3:
            return {ClampFinite(screen.long_edge - sy, 0.0f, screen.long_edge),
                    ClampFinite(sx, 0.0f, screen.short_edge)};
        case 2:
            return {ClampFinite(screen.long_edge - sx, 0.0f, screen.long_edge),
                    ClampFinite(screen.short_edge - sy, 0.0f, screen.short_edge)};
        case 0:
            return {ClampFinite(sx, 0.0f, screen.long_edge),
                    ClampFinite(sy, 0.0f, screen.short_edge)};
        case 1:
        default:
            return {ClampFinite(sy, 0.0f, screen.long_edge),
                    ClampFinite(screen.short_edge - sx, 0.0f, screen.short_edge)};
    }
}

}  // namespace TouchTransform
