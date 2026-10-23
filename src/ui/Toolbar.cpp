#include <cstdio>
#include "Overlay.hpp"
#include "Controls.hpp"
#include "rendering/Earth.hpp"
#include "rendering/Constellation.hpp"
#include <GLFW/glfw3.h>
namespace orbit {
void Overlay::toolbar(OrbitCamera& camera, Constellation& scene, Earth* earth) {
    const auto& io = ImGui::GetIO();
    const ui::Layout layout{io.DisplaySize};
    ui::panel("Toolbar", {layout.gap, layout.gap}, {layout.width(), layout.toolbarHeight});
    const auto origin = ImGui::GetWindowPos();
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddCircle({origin.x + 32, origin.y + 30}, 11, IM_COL32(73, 221, 255, 255), 40, 1.8f);
    draw->AddEllipse({origin.x + 32, origin.y + 30}, {19, 5}, IM_COL32(110, 181, 225, 255), -.55f, 40,
                     1.5f);
    draw->AddCircleFilled({origin.x + 48, origin.y + 20}, 3.2f, IM_COL32(255, 171, 72, 255));
    ImGui::SetCursorPos({59, 19});
    ui::heading("OrbitLens");
    ImGui::SetCursorPos({157, 13});
    if (ui::button("Layers", 92, ImGui::IsPopupOpen("Display"), icon::stack_2))
        ImGui::OpenPopup("Display");
    ImGui::SetNextWindowPos({ImGui::GetItemRectMin().x, ImGui::GetItemRectMax().y + 6});
    ImGui::SetNextWindowSize({242, 0});
    if (ImGui::BeginPopup("Display")) {
        ui::section("VISUAL LAYERS");
        ui::toggle("Orbit paths", scene.paths);
        ui::toggle("Satellite IDs", scene.labels);
        ui::toggle("Simulated FOV", scene.showFootprint);
        ui::toggle("Sight lines", scene.lines);
        ui::toggle("Atmosphere", atmosphere);
        if (earth)
            ui::toggle("HYG stars", earth->showStars);
        ImGui::Separator();
        ui::section("INTERFACE");
        ui::toggle("Side panels", scene.panels);
        if (ui::toggle("Vertical sync", vsync_))
            glfwSwapInterval(vsync_ ? 1 : 0);
        ImGui::EndPopup();
    }
    ImGui::SameLine();
    if (earth) {
        auto& w = earth->weather;
        if (ui::button("Weather", 108, w.clouds || w.rain || ImGui::IsPopupOpen("Weather data"),
                       icon::world))
            ImGui::OpenPopup("Weather data");
        ImGui::SetNextWindowPos({ImGui::GetItemRectMin().x, ImGui::GetItemRectMax().y + 6});
        ImGui::SetNextWindowSize({286, 0});
        if (ImGui::BeginPopup("Weather data")) {
            ui::heading("Earth imagery");
            ui::tabs("Clear", "Clouds", w.clouds);
            ui::toggle("Precipitation", w.rain);
            ImGui::Separator();
            ui::section("NASA GIBS   /   LATEST AVAILABLE");
            ImGui::TextWrapped("VIIRS daily images use the previous day to fill gaps. IMERG estimates "
                               "rainfall. Observations are independent of replay.");
            if (!w.dates[0].empty())
                ImGui::Text("VIIRS   %s", w.dates[0].c_str());
            if (!w.dates[1].empty())
                ImGui::TextDisabled("Fallback   %s", w.dates[1].c_str());
            if (!w.dates[2].empty())
                ImGui::Text("IMERG   %s UTC", w.dates[2].substr(0, 16).c_str());
            if (w.failed)
                ImGui::TextColored(ui::amber, "Some maps unavailable");
            ImGui::BeginDisabled(w.source.busy() || (!w.clouds && !w.rain));
            if (ui::button(w.source.busy() ? "Updating..." : "Refresh maps", -1, false, icon::refresh))
                w.refresh = true;
            ImGui::EndDisabled();
            ImGui::EndPopup();
        }
        ImGui::SameLine();
    }
    if (ui::button("##panels", 38, scene.panels, icon::layout_sidebar))
        scene.panels = !scene.panels;
    ImGui::SetItemTooltip("Toggle side panels");
    bool compact = layout.width() < 1110;
    ImGui::SameLine(std::max(431.f, layout.width() * .5f - 159.f));
    if (ui::button("Reset view", 117, false, icon::focus_2)) {
        scene.track = false;
        camera.reset();
    }
    ImGui::SetItemTooltip("Reset view (R)");
    ImGui::SameLine();
    if (ui::button(compact ? "##rotation" : "Rotation", compact ? 38 : 101, false, icon::rotate)) {
        scene.track = false;
        camera.resetRotation();
    }
    ImGui::SetItemTooltip("Reset rotation");
    ImGui::SameLine();
    if (ui::button(compact ? "##zoom" : "Zoom", compact ? 38 : 91, false, icon::zoom_reset))
        camera.resetZoom();
    ImGui::SetItemTooltip("Reset zoom");
    ImGui::SetCursorPos({layout.width() - 221, 13});
    if (camera.detail()) {
        if (ui::button("Back to Earth", 129, true, icon::arrow_left))
            camera.inspect(false);
    } else {
        if (ui::button("True scale", 129, camera.trueScale(), icon::ruler))
            camera.toggleScale();
        ImGui::SetItemTooltip("Orbit radius: %s. Markers remain enlarged.",
                              camera.trueScale() ? "physical" : "38% of actual");
    }
    char fps[24];
    std::snprintf(fps, sizeof fps, "%.0f FPS", io.Framerate);
    ImGui::SetCursorPos({ImGui::GetWindowContentRegionMax().x - ImGui::CalcTextSize(fps).x, 21});
    ImGui::TextColored(ui::cyan, "%s", fps);
    ImGui::End();
    if (earth && (earth->weather.clouds || earth->weather.rain)) {
        auto& w = earth->weather;
        std::string status = "NASA GIBS";
        if (w.clouds && !w.dates[0].empty())
            status += "    VIIRS  " + w.dates[0];
        if (w.rain && !w.dates[2].empty())
            status += "    IMERG  " + w.dates[2].substr(0, 16) + "Z";
        if (w.source.busy())
            status += "    Updating...";
        else if (w.failed)
            status += "    Partial / offline";
        float width = ImGui::CalcTextSize(status.c_str()).x;
        auto* bg = ImGui::GetBackgroundDrawList();
        float x = (io.DisplaySize.x - width) / 2, y = layout.timelineTop() - 36;
        bg->AddRectFilled({x - 10, y - 4}, {x + width + 10, y + 21}, IM_COL32(7, 17, 29, 235), 6);
        bg->AddText({x, y}, IM_COL32(194, 221, 244, 255), status.c_str());
    }
}
} // namespace orbit
