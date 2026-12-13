#pragma once

#include "ImGui/imgui.h"
#include "ImGui/imgui_internal.h"

namespace UI {

// Fade newly emitted geometry together: custom colors, cached colors, images
// and standard ImGui widgets must not each implement their own menu opacity.
// Draw the contents at their normal alpha, then Apply() before drawing unrelated
// overlays. Fully opaque frames do not allocate or traverse any vertices.
class DrawOpacityScope {
public:
    explicit DrawOpacityScope(float opacity)
        : opacity_(ImClamp(opacity, 0.0f, 1.0f)), context_(ImGui::GetCurrentContext()) {
        if (!context_ || opacity_ >= 1.0f) return;
        frame_ = context_->FrameCount;
        ForEachCurrentList([this](ImDrawList* list) {
            starts_.push_back({list, list->VtxBuffer.Size});
        });
    }

    DrawOpacityScope(const DrawOpacityScope&) = delete;
    DrawOpacityScope& operator=(const DrawOpacityScope&) = delete;
    ~DrawOpacityScope() { Apply(); }

    void Apply() {
        if (applied_) return;
        applied_ = true;
        if (!context_ || opacity_ >= 1.0f) return;
        IM_ASSERT(ImGui::GetCurrentContext() == context_ && context_->FrameCount == frame_);
        ForEachCurrentList([this](ImDrawList* list) {
            int begin = 0;
            for (const auto& entry : starts_) {
                if (entry.list == list) {
                    begin = entry.vertices;
                    break;
                }
            }
            for (int i = begin; i < list->VtxBuffer.Size; ++i) {
                ImU32& color = list->VtxBuffer[i].col;
                const ImU32 alpha = (color & IM_COL32_A_MASK) >> IM_COL32_A_SHIFT;
                const ImU32 faded = static_cast<ImU32>(alpha * opacity_ + 0.5f);
                color = (color & ~IM_COL32_A_MASK) | (faded << IM_COL32_A_SHIFT);
            }
        });
    }

private:
    template <class Visit>
    void ForEachCurrentList(Visit&& visit) {
        for (ImGuiWindow* window : context_->Windows) {
            // A retained window from an earlier frame still owns stale vertices.
            // Only lists begun in this frame participate; newly begun ones start
            // at zero even if they existed before the scope.
            if (window->LastFrameActive == frame_) visit(window->DrawList);
        }
        for (ImGuiViewportP* viewport : context_->Viewports) {
            for (int layer = 0; layer < 2; ++layer) {
                if (viewport->BgFgDrawLists[layer] &&
                    viewport->BgFgDrawListsLastFrame[layer] == frame_) {
                    visit(viewport->BgFgDrawLists[layer]);
                }
            }
        }
    }

    struct Start { ImDrawList* list; int vertices; };
    ImVector<Start> starts_;
    float opacity_;
    ImGuiContext* context_;
    int frame_ = -1;
    bool applied_ = false;
};

} // namespace UI
