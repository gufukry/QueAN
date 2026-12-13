#pragma once
#include "imgui.h"
#include <algorithm>

namespace UI {

// Place each complete card in the shorter column, using its measured height.
// An enclosing group reserves the tallest column for the page's scrolling.
template <class DrawCard>
void DrawWorkbenchCards(float available_width, float unit, int card_count, DrawCard&& draw_card) {
    if (card_count <= 0) return;
    const float width = std::max(1.0f, std::min(available_width - 16.0f * unit, 1080.0f * unit));
    const float inset = std::max(0.0f, (available_width - width) * 0.5f);
    const float gap = 20.0f * unit;
    const bool two_columns = width >= 640.0f * unit;
    const float card_width = two_columns ? (width - gap) * 0.5f : width;
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
    ImGui::Indent(inset);
    ImGui::BeginGroup();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    float column_bottoms[2] = {origin.y, origin.y};
    for (int index = 0; index < card_count; ++index) {
        const int column = two_columns && column_bottoms[1] < column_bottoms[0] ? 1 : 0;
        ImGui::SetCursorScreenPos(ImVec2(origin.x + column * (card_width + gap),
                                       column_bottoms[column]));
        ImGui::BeginGroup();
        draw_card(index, card_width);
        ImGui::EndGroup();
        column_bottoms[column] = ImGui::GetItemRectMax().y + gap;
    }
    const float bottom = std::max(column_bottoms[0], column_bottoms[1]) - gap;
    ImGui::SetCursorScreenPos(origin);
    ImGui::Dummy(ImVec2(width, std::max(0.0f, bottom - origin.y)));
    ImGui::EndGroup();
    ImGui::Unindent(inset);
    ImGui::PopStyleVar();
}

} // namespace UI
