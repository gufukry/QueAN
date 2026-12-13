#pragma once
#include "ImGui/imgui.h"
#include <algorithm>
#include <cmath>

namespace codv::spike {

inline float PanelScale(float configured) {
    return std::clamp(std::isfinite(configured) ? configured : 1.f, .85f, 1.35f);
}

inline constexpr float kPanelWidth = 360.f;
inline constexpr float kPanelHeight = 156.f;

inline ImVec2 PanelPosition(ImVec2 saved, ImVec2 viewport, float scale) {
    const float max_x = std::max(0.f, viewport.x - kPanelWidth * scale);
    const float max_y = std::max(0.f, viewport.y - kPanelHeight * scale);
    if (!std::isfinite(saved.x) || !std::isfinite(saved.y) || saved.x < 0.f || saved.y < 0.f)
        // Keep the default card clear of the top-center dynamic island;
        // persisted drag coordinates still take precedence.
        saved = ImVec2(max_x - 18.f * scale,
                       std::max(112.f, std::min(viewport.x,viewport.y)*.09f) + 100.f*scale);
    return ImVec2(std::clamp(saved.x, 0.f, max_x), std::clamp(saved.y, 0.f, max_y));
}

// Render-thread only. Pointer-offset drag and viewport clamps retain the
// WBC menu gate so gameplay touches cannot move the panel inadvertently.
struct PanelDrag {
    bool dragging = false;
    bool moved = false;
    ImVec2 offset;
    ImVec2 position;

    bool Update(ImVec2 saved, ImVec2 viewport, float scale, ImVec2 mouse,
                bool down, bool clicked, bool may_start, bool visible) {
        if (!visible) { dragging = moved = false; return false; }
        if (!dragging) position = PanelPosition(saved, viewport, scale);
        if (!dragging && may_start && clicked && down &&
            std::isfinite(mouse.x) && std::isfinite(mouse.y) &&
            mouse.x >= position.x && mouse.y >= position.y &&
            mouse.x < position.x + kPanelWidth * scale && mouse.y < position.y + kPanelHeight * scale) {
            dragging = true;
            moved = false;
            offset = ImVec2(mouse.x - position.x, mouse.y - position.y);
        }
        if (!dragging) return false;
        if (!down) {
            dragging = false;
            const bool save = moved;
            moved = false;
            return save;
        }
        if (std::isfinite(mouse.x) && std::isfinite(mouse.y)) {
            const ImVec2 next = PanelPosition(
                ImVec2(std::max(0.f, mouse.x - offset.x), std::max(0.f, mouse.y - offset.y)),
                viewport, scale);
            moved = moved || next.x != position.x || next.y != position.y;
            position = next;
        }
        return false;
    }
};
} // namespace codv::spike
