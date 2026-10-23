#pragma once
#include <imgui.h>

namespace orbit::ui {
// Logical points, independent of the display's framebuffer scale.
struct Layout {
    static constexpr float gap = 12, toolbarHeight = 59, timelineHeight = 92;
    static constexpr float fleetWidth = 218, inspectorWidth = 270;
    ImVec2 display;
    float width() const { return display.x - 2 * gap; }
    float sideTop() const { return toolbarHeight + 2 * gap; }
    float timelineTop() const { return display.y - gap - timelineHeight; }
    float sideHeight() const { return timelineTop() - gap - sideTop(); }
    float inspectorLeft() const { return display.x - gap - inspectorWidth; }
};
} // namespace orbit::ui
