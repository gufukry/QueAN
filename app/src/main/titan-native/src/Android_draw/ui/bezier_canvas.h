#pragma once

// Isolated presentation example. No application configuration or runtime bindings.
#include "imgui.h"
#include "imgui_internal.h"
#include "touch_scroll.h"
#include <algorithm>
#include <cmath>

namespace ui_demo {

struct BezierEditor {
    ImVec2 handles[2] = {ImVec2(0.25f, 0.20f), ImVec2(0.75f, 0.80f)};
    ImVec2 plot_min{}, plot_max{};
    ImVec2 drag_start_mouse{}, drag_start_handle{};
    int dragging = -1;
    int last_frame = -1;

    ImVec2 ScreenPoint(const ImVec2& point) const {
        return ImVec2(plot_min.x + point.x * (plot_max.x - plot_min.x),
                      plot_max.y - point.y * (plot_max.y - plot_min.y));
    }

    struct Result { bool changed = false; bool owns_pointer = false; };

    Result Draw(const char* id, ImVec2 size, float unit = 1.0f) {
        auto& io = ImGui::GetIO();
        if (last_frame + 1 != ImGui::GetFrameCount()) dragging = -1;
        last_frame = ImGui::GetFrameCount();
        ImGui::InvisibleButton(id, size);
        const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
        plot_min = ImVec2(min.x + 24 * unit, min.y + 24 * unit);
        plot_max = ImVec2(max.x - 24 * unit, max.y - 24 * unit);
        Result result;
        result.owns_pointer = dragging >= 0;
        if (io.AppFocusLost || ImGui::IsKeyPressed(ImGuiKey_Escape) ||
            plot_max.x <= plot_min.x || plot_max.y <= plot_min.y) {
            dragging = -1;
            return result;
        }
        if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(0)) {
            const float hit_radius = std::max(22.0f, 22.0f * unit);
            float nearest = hit_radius * hit_radius; // 44px touch target, independent of dot radius.
            for (int i = 0; i < 2; ++i) {
                const ImVec2 p = ScreenPoint(handles[i]);
                const float dx = p.x - io.MousePos.x, dy = p.y - io.MousePos.y;
                const float distance = dx * dx + dy * dy;
                if (distance <= nearest) { nearest = distance; dragging = i; }
            }
            if (dragging >= 0) {
                drag_start_mouse = io.MousePos;
                drag_start_handle = handles[dragging];
            }
        }
        if (dragging >= 0) {
            result.owns_pointer = true; // Includes release; the page cannot inherit this gesture.
            if (io.MouseDown[0] || ImGui::IsMouseReleased(0)) {
                const ImVec2 next(
                    std::clamp(drag_start_handle.x + (io.MousePos.x - drag_start_mouse.x) /
                               (plot_max.x - plot_min.x), 0.0f, 1.0f),
                    std::clamp(drag_start_handle.y - (io.MousePos.y - drag_start_mouse.y) /
                               (plot_max.y - plot_min.y), 0.0f, 1.0f));
                result.changed = next.x != handles[dragging].x || next.y != handles[dragging].y;
                handles[dragging] = next;
            }
            if (!io.MouseDown[0]) dragging = -1;
        }
        auto* dl = ImGui::GetWindowDrawList();
        const ImVec2 first = ScreenPoint(ImVec2(0, 0)), last = ScreenPoint(ImVec2(1, 1));
        const ImVec2 h0 = ScreenPoint(handles[0]), h1 = ScreenPoint(handles[1]);
        dl->AddRectFilled(min, max, IM_COL32(250, 251, 253, 255), 12);
        dl->AddRect(min, max, IM_COL32(224, 231, 240, 255), 12);
        dl->AddLine(first, h0, IM_COL32(120, 151, 196, 255));
        dl->AddLine(last, h1, IM_COL32(120, 151, 196, 255));
        // Reuse the bundled Dear ImGui cubic implementation, not a custom evaluator.
        dl->AddBezierCubic(first, h0, h1, last, IM_COL32(88, 120, 165, 255), 3);
        dl->AddCircleFilled(first, 4, IM_COL32(96, 113, 134, 255));
        dl->AddCircleFilled(last, 4, IM_COL32(96, 113, 134, 255));
        for (int i = 0; i < 2; ++i) {
            dl->AddCircleFilled(ScreenPoint(handles[i]), dragging == i ? 9 : 7,
                                IM_COL32(88, 120, 165, 255));
        }
        return result;
    }
};

// The standalone tests and independent editor use the production scroll policy.
using PageScroll = UI::TouchScroll;

} // namespace ui_demo
