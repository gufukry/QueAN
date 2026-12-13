#pragma once
#include "imgui.h"
#include "imgui_internal.h"
#include <algorithm>
#include <cmath>

namespace UI {

// Reused workbench scrolling policy. Call after child widgets resolve pointer ownership.
struct TouchScroll {
    bool tracking = false;
    bool scrolling = false;
    ImVec2 start{}, last{};
    float velocity = 0.0f;
    int last_frame = -1;

    // Cancel an already tracked page swipe before release-triggered controls run.
    // A widget-owned gesture never sets tracking, so it keeps its active ID.
    void Prepare(bool reset = false, float unit = 1.0f) {
        auto& io = ImGui::GetIO();
        if (reset || last_frame + 1 != ImGui::GetFrameCount()) {
            tracking = scrolling = false;
            velocity = 0.0f;
        }
        if (!tracking) return;
        const float threshold = std::max(9.0f, 11.0f * unit);
        const float dx = io.MousePos.x - start.x;
        const float dy = io.MousePos.y - start.y;
        if (scrolling || (std::abs(dy) >= threshold && std::abs(dy) >= std::abs(dx) * 0.78f))
            ImGui::ClearActiveID();
    }

    void Update(bool widget_owns_pointer, bool enabled = true, bool reset = false, float unit = 1.0f) {
        auto& io = ImGui::GetIO();
        const int frame = ImGui::GetFrameCount();
        if (reset || last_frame + 1 != frame || widget_owns_pointer || !enabled ||
            io.AppFocusLost || ImGui::IsKeyPressed(ImGuiKey_Escape) ||
            io.MouseSource != ImGuiMouseSource_TouchScreen) {
            tracking = scrolling = false;
            velocity = 0.0f;
        }
        last_frame = frame;
        if (widget_owns_pointer || !enabled || io.AppFocusLost ||
            ImGui::IsKeyPressed(ImGuiKey_Escape) ||
            io.MouseSource != ImGuiMouseSource_TouchScreen) return;

        const float threshold = std::max(9.0f, 11.0f * unit);
        const float dt = std::max(io.DeltaTime, 1.0f / 240.0f);
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
            ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem |
                                   ImGuiHoveredFlags_ChildWindows)) {
            tracking = true;
            scrolling = false;
            start = last = io.MousePos;
            velocity = 0.0f;
        }

        const bool released = ImGui::IsMouseReleased(ImGuiMouseButton_Left);
        if (tracking && (io.MouseDown[ImGuiMouseButton_Left] || released)) {
            const float dx = io.MousePos.x - start.x;
            const float dy = io.MousePos.y - start.y;
            if (!scrolling) {
                if (std::abs(dy) >= threshold && std::abs(dy) >= std::abs(dx) * 0.78f) {
                    scrolling = true;
                    velocity = 0.0f;
                    ImGui::ClearActiveID();
                } else if (std::abs(dx) > threshold * 1.6f && std::abs(dx) > std::abs(dy)) {
                    tracking = false;
                }
            }
            if (scrolling) {
                const float delta = io.MousePos.y - last.y;
                const float next = std::clamp(ImGui::GetScrollY() - delta, 0.0f, ImGui::GetScrollMaxY());
                ImGui::SetScrollY(next);
                velocity = velocity * 0.62f - delta / dt * 0.38f;
                if ((next <= 0.0f && velocity < 0.0f) ||
                    (next >= ImGui::GetScrollMaxY() && velocity > 0.0f)) velocity = 0.0f;
                ImGui::ClearActiveID();
            }
            last = io.MousePos;
        }
        if (tracking && released) {
            tracking = false;
            if (!scrolling) velocity = 0.0f;
            scrolling = false;
        }
        if (!tracking && !io.MouseDown[ImGuiMouseButton_Left] && std::abs(velocity) > 2.0f) {
            const float next = std::clamp(ImGui::GetScrollY() + velocity * dt, 0.0f, ImGui::GetScrollMaxY());
            ImGui::SetScrollY(next);
            if ((next <= 0.0f && velocity < 0.0f) ||
                (next >= ImGui::GetScrollMaxY() && velocity > 0.0f)) velocity = 0.0f;
            else velocity *= std::exp(-8.5f * dt);
        }
    }
};
} // namespace UI
