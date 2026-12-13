#pragma once
#include "imgui.h"
#include <algorithm>
#include <cstdint>

namespace ui_editor {
struct BodyPointSelector {
    // Illustration coordinates only: no mapping to an engine skeleton.
    static constexpr float positions[16][2] = {
        {0.5f,0.10f},{0.5f,0.22f},{0.5f,0.34f},{0.5f,0.56f},
        {0.32f,0.25f},{0.68f,0.25f},{0.22f,0.40f},{0.78f,0.40f},
        {0.15f,0.55f},{0.85f,0.55f},{0.40f,0.60f},{0.60f,0.60f},
        {0.37f,0.76f},{0.63f,0.76f},{0.32f,0.93f},{0.68f,0.93f}
    };
    static constexpr const char* names[16] = {
        "头部","颈部","胸部","腹部","左肩","右肩","左肘","右肘",
        "左手","右手","左髋","右髋","左膝","右膝","左脚","右脚"
    };
    ImVec2 min{}, size{}, press{};
    int candidate = -1, last_frame = -1;
    ImGuiID last_id = 0;
    bool cancelled = false;
    ImVec2 Point(int i) const {
        return ImVec2(min.x + positions[i][0] * size.x, min.y + positions[i][1] * size.y);
    }
    struct Result { bool changed = false; bool owns_pointer = false; };
    Result DrawPoints(const char* id, ImVec2 canvas, const ImVec2* points, int count,
                      uint32_t& selected, float unit = 1) {
        auto& io = ImGui::GetIO();
        const ImGuiID item_id = ImGui::GetID(id);
        if (last_frame + 1 != ImGui::GetFrameCount() || last_id != item_id) candidate = -1;
        last_frame = ImGui::GetFrameCount(); last_id = item_id;
        ImGui::InvisibleButton(id, canvas);
        Result result;
        result.owns_pointer = candidate >= 0;
        const bool abort = io.AppFocusLost || ImGui::IsKeyPressed(ImGuiKey_Escape);
        if (abort) candidate = -1;
        const float radius = std::max(22.0f, 22 * unit);
        if (!abort && ImGui::IsItemHovered() && ImGui::IsMouseClicked(0)) {
            candidate = -1;
            float nearest = radius * radius;
            for (int i = 0; i < count; ++i) {
                const float dx = points[i].x - io.MousePos.x, dy = points[i].y - io.MousePos.y;
                const float distance = dx*dx + dy*dy;
                if (distance <= nearest) { nearest = distance; candidate = i; }
            }
            press = io.MousePos; cancelled = false;
        }
        if (candidate >= 0 && candidate < count) {
            result.owns_pointer = true;
            const float dx = io.MousePos.x - press.x, dy = io.MousePos.y - press.y;
            cancelled = cancelled || dx*dx + dy*dy > 121 * unit * unit;
            if (ImGui::IsMouseReleased(0)) {
                if (!cancelled) { selected ^= 1u << candidate; result.changed = true; }
                candidate = -1;
            } else if (!io.MouseDown[0]) candidate = -1;
        }
        auto* dl = ImGui::GetWindowDrawList();
        for (int i = 0; i < count; ++i) {
            const bool on = (selected & (1u << i)) != 0;
            if (on) dl->AddCircleFilled(points[i], 13*unit, IM_COL32(233,239,248,255));
            dl->AddCircleFilled(points[i], 7*unit, on ? IM_COL32(88,120,165,255) : IM_COL32(204,216,230,255));
            dl->AddCircle(points[i], 7*unit, IM_COL32(45,58,77,255), 24, 1.5f*unit);
            if (candidate == i) dl->AddCircle(points[i], 17*unit, IM_COL32(88,120,165,255), 24, 2*unit);
        }
        return result;
    }
    Result Draw(const char* id, ImVec2 canvas, uint32_t& selected, float unit = 1) {
        min = ImGui::GetCursorScreenPos(); size = canvas;
        ImVec2 points[16];
        for (int i = 0; i < 16; ++i) points[i] = Point(i);
        auto* dl = ImGui::GetWindowDrawList();
        const int lines[][2] = {{0,1},{1,2},{2,3},{1,4},{1,5},{4,6},{5,7},{6,8},{7,9},
                                {3,10},{3,11},{10,12},{11,13},{12,14},{13,15}};
        dl->AddRectFilled(min, ImVec2(min.x+size.x,min.y+size.y), IM_COL32(250,251,253,255), 12*unit);
        for (const auto& line : lines) dl->AddLine(Point(line[0]),Point(line[1]),IM_COL32(204,216,230,255),3*unit);
        dl->AddCircle(Point(0), 23*unit, IM_COL32(204,216,230,255), 32, 2*unit);
        return DrawPoints(id, canvas, points, 16, selected, unit);
    }
};
} // namespace ui_editor
