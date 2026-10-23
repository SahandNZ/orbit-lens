#include "Controls.hpp"
#include "gnss/Footprint.hpp"
#include "Overlay.hpp"
#include "rendering/Constellation.hpp"
#include <cstdio>

namespace orbit {
namespace {
void groundPanel(Constellation& scene, const std::vector<Satellite>& fleet, double gps) {
    auto& site = scene.observer;
    ui::section("GROUND OBSERVER");
    auto input = [](const char* name, double& value, double lo, double hi, const char* format) {
        ImGui::SetNextItemWidth(110);
        ImGui::DragScalar(name, ImGuiDataType_Double, &value, .1f, &lo, &hi, format,
                          ImGuiSliderFlags_AlwaysClamp);
    };
    input("Latitude", site.latitude, -90, 90, "%.4f deg");
    input("Longitude", site.longitude, -180, 180, "%.4f deg");
    input("Height", site.altitude, -500, 100000, "%.0f m");
    input("Mask", site.mask, 0, 90, "%.1f deg");
    ui::toggle("Sight lines", scene.lines);
    const auto look = site.look(fleet.at(scene.selected).position(gps));
    ImGui::Text("Azimuth %.1f°     Elevation %+.1f°", look.azimuth, look.elevation);
    auto origin = ImGui::GetCursorScreenPos();
    ImVec2 center{origin.x + ImGui::GetContentRegionAvail().x / 2, origin.y + 80};
    auto* plot = ImGui::GetWindowDrawList();
    const auto grid = IM_COL32(53, 90, 117, 255);
    for (int i = 1; i <= 3; ++i)
        plot->AddCircle(center, 21.f * i, grid, 64);
    plot->AddLine({center.x - 63, center.y}, {center.x + 63, center.y}, grid);
    plot->AddLine({center.x, center.y - 63}, {center.x, center.y + 63}, grid);
    plot->AddText({center.x - 3, center.y - 79}, IM_COL32_WHITE, "N");
    plot->AddText({center.x + 66, center.y - 7}, IM_COL32_WHITE, "E");
    int visible = 0;
    std::vector<ImVec2> placed;
    for (size_t i = 0; i < fleet.size(); ++i) {
        auto a = site.look(fleet[i].position(gps));
        if (fleet[i].health || a.elevation < site.mask)
            continue;
        ++visible;
        double r = 63 * (1 - a.elevation / 90), theta = glm::radians(a.azimuth);
        ImVec2 p{center.x + float(r * sin(theta)), center.y - float(r * cos(theta))};
        auto tint = i == scene.selected ? IM_COL32(255, 166, 74, 255) : IM_COL32(91, 241, 171, 255);
        plot->AddCircleFilled(p, 3, tint);
        char id[8];
        std::snprintf(id, sizeof id, "%02d", fleet[i].prn);
        for (float offset : {-7.f, -21.f, 7.f}) {
            ImVec2 label{p.x + 4, p.y + offset};
            if (std::any_of(placed.begin(), placed.end(), [&](ImVec2 q) {
                    return std::abs(label.x - q.x) < 17 && std::abs(label.y - q.y) < 14;
                }))
                continue;
            placed.push_back(label);
            plot->AddText(label, tint, id);
            break;
        }
        if (ImGui::IsMouseHoveringRect({p.x - 5, p.y - 6}, {p.x + 16, p.y + 6}) &&
            ImGui::IsWindowHovered()) {
            ImGui::SetTooltip("G%02d   Az %.1f   El %.1f", fleet[i].prn, a.azimuth, a.elevation);
            if (ImGui::IsMouseClicked(0))
                scene.selected = i;
        }
    }
    ImGui::Dummy({200, 147});
    ImGui::TextColored({.36f, .94f, .67f, 1}, "%02d visible above mask", visible);
}
} // namespace

void Overlay::panels(Constellation& scene, OrbitCamera& camera, const std::vector<Satellite>& fleet,
                     double gps) {
    const auto size = ImGui::GetIO().DisplaySize;
    const ui::Layout layout{size};
    const float height = layout.sideHeight();
    // Centre both camera passes in the usable viewport, including on narrow windows.
    const float width =
        size.x - (scene.panels ? layout.fleetWidth + layout.inspectorWidth + 2 * layout.gap : 0.f);
    const float coverage = camera.detail() ? .84f : .765f;
    camera.frame({scene.panels ? (layout.fleetWidth - layout.inspectorWidth) / size.x : 0.f,
                  (layout.timelineHeight - layout.toolbarHeight) / size.y},
                 (width - 52.f) / (coverage * size.y));
    if (scene.panels) {
        ui::panel("Fleet", {layout.gap, layout.sideTop()}, {layout.fleetWidth, height});
        ui::heading("Constellation");
        char count[16];
        std::snprintf(count, sizeof count, "%02zu", fleet.size());
        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - ImGui::CalcTextSize(count).x);
        ImGui::TextColored(ui::cyan, "%s", count);
        ImGui::Spacing();
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##search", "Search PRN", search_, sizeof search_);
        if (search_[0]) {
            ImGui::SameLine(172);
            if (ImGui::SmallButton(icon::x))
                search_[0] = 0;
        }
        ui::tabs("All GPS", "Visible", visibleOnly_);
        ui::section("SATELLITE");
        ImGui::SameLine(126);
        ui::section("ELEVATION");
        ImGui::Separator();
        ImGui::BeginChild("Satellites");
        int shown = 0;
        for (size_t i = 0; i < fleet.size(); ++i) {
            const auto& sat = fleet[i];
            auto el = scene.observer.look(sat.position(gps)).elevation;
            bool visible = !sat.health && el >= scene.observer.mask;
            if (visibleOnly_ && !visible)
                continue;
            char id[12];
            std::snprintf(id, sizeof id, "G%02d", sat.prn);
            std::string query = search_;
            if (!query.empty() && query[0] == 'g')
                query[0] = 'G';
            if (std::string_view(id).find(query) == std::string_view::npos)
                continue;
            ++shown;
            ImGui::PushID(int(i));
            auto pos = ImGui::GetCursorScreenPos();
            if (ImGui::Selectable("##row", i == scene.selected, ImGuiSelectableFlags_AllowDoubleClick,
                                  {0, 27})) {
                scene.selected = i;
                if (ImGui::IsMouseDoubleClicked(0))
                    scene.inspectRequested = true;
            }
            auto* draw = ImGui::GetWindowDrawList();
            if (i == scene.selected && lastSelection_ != int(i)) {
                ImGui::SetScrollHereY(.5f);
                lastSelection_ = int(i);
            }
            ui::hand();
            char angle[20];
            std::snprintf(angle, sizeof angle, "%+.1f°", el);
            auto tint = sat.health ? ui::amber : visible ? ui::green : ui::muted;
            auto color = ImGui::GetColorU32(tint);
            draw->AddText({pos.x + 6, pos.y + 4},
                          ImGui::GetColorU32(i == scene.selected ? ui::amber : tint), icon::satellite);
            draw->AddText({pos.x + 32, pos.y + 4},
                          ImGui::GetColorU32(i == scene.selected ? ui::amber : ImVec4{.88f, .93f, 1, 1}),
                          id);
            for (int j = 0; j < 4; ++j) {
                float x = pos.x + 78 + 5 * j;
                draw->AddRectFilled({x, pos.y + 16 - 3 * j}, {x + 3, pos.y + 20},
                                    visible && el > j * 21 ? color : IM_COL32(48, 65, 86, 255), 1);
            }
            draw->AddText({pos.x + 168 - ImGui::CalcTextSize(angle).x, pos.y + 4}, color, angle);
            ImGui::SetItemTooltip("%s  /  %.1f deg\nDouble-click to inspect",
                                  sat.health ? "Unhealthy"
                                  : visible  ? "Visible"
                                             : "Below mask",
                                  el);
            ImGui::PopID();
        }
        if (!shown)
            ImGui::TextDisabled("No matching satellites");
        ImGui::EndChild();
        ImGui::End();

        ui::panel("Inspector", {layout.inspectorLeft(), layout.sideTop()},
                  {layout.inspectorWidth, height});
        auto& sat = fleet.at(scene.selected);
        auto p = sat.position(gps);
        char name[40];
        std::snprintf(name, sizeof name, "GPS   /   G%02d", sat.prn);
        ui::heading(name);
        ImGui::SameLine(166);
        ui::dot(sat.health ? ui::amber : ui::green);
        ImGui::TextColored(sat.health ? ui::amber : ui::green, "%s", sat.health ? "Check" : "Healthy");
        ImGui::Spacing();
        ui::tabs("Satellite", "Observer", observerTab_);
        ImGui::BeginChild(observerTab_ ? "Observer details" : "Satellite details");
        if (observerTab_) {
            groundPanel(scene, fleet, gps);
        } else {
            const auto rowWidth = ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x;
            if (ui::button(camera.detail() ? "Earth" : "Inspect", rowWidth - 99, false,
                           camera.detail() ? icon::world : icon::zoom_in, true)) {
                camera.inspect(!camera.detail());
                scene.track = false;
            }
            ImGui::SameLine();
            ImGui::BeginDisabled(camera.detail());
            if (ui::button(scene.track ? "Tracking" : "Track", 99, scene.track, icon::current_location))
                scene.track = !scene.track;
            ImGui::EndDisabled();
            if (camera.detail())
                ImGui::TextColored(ui::amber, "Illustrative 3D model");
            auto value = [](const char* label, const char* format, double number) {
                ImGui::TextDisabled("%s", label);
                char text[48];
                std::snprintf(text, sizeof text, format, number);
                ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - ImGui::CalcTextSize(text).x);
                ImGui::TextUnformatted(text);
            };
            ui::section("ORBITAL ELEMENTS");
            value("Altitude", "%.1f km", (glm::length(p) - radius) / 1000);
            value("ECEF speed", "%.3f km/s", glm::length(sat.velocity(gps)) / 1000);
            value("Period", "%.3f h", tau / sat.motion() / 3600);
            value("Inclination", "%.2f deg", glm::degrees(sat.inclination));
            value("Eccentricity", "%.6f", sat.e);
            ImGui::Spacing();
            ImGui::Separator();
            ui::section("ECEF POSITION    /    KM");
            value("X", "%+.2f", p.x / 1000);
            value("Y", "%+.2f", p.y / 1000);
            value("Z", "%+.2f", p.z / 1000);
            ImGui::Separator();
            ui::toggle("Simulated FOV", scene.showFootprint, rowWidth - 80);
            ImGui::SetItemTooltip(
                "Hypothetical camera pointing straight down.\nGPS almanacs contain no imaging data.");
            ImGui::SameLine();
            if (ui::button("Focus", 80, false, icon::crosshair)) {
                camera.inspect(false);
                camera.focus();
                scene.showFootprint = true;
                scene.track = true;
            }
            ImGui::BeginDisabled(!scene.showFootprint);
            value("Field of view", "%.1f°", scene.fovDegrees);
            ui::slider("##angle", scene.fovDegrees, 2, 24);
            auto footprint = Footprint::nadir(p, glm::radians(double(scene.fovDegrees)));
            value("Ground radius", "%.0f km", footprint.halfAngle * radius / 1000);
            ImGui::EndDisabled();
            ImGui::Separator();
            auto look = scene.observer.look(p);
            ui::section("OBSERVER ANGLES");
            ImGui::Text("Azimuth %.1f°     Elevation %+.1f°", look.azimuth, look.elevation);
            ui::dot(look.elevation >= scene.observer.mask && !sat.health ? ui::green : ui::amber);
            ImGui::TextDisabled("%s", sat.health                              ? "Unhealthy"
                                      : look.elevation >= scene.observer.mask ? "Above elevation mask"
                                                                              : "Below elevation mask");
        }
        ImGui::EndChild();
        ImGui::End();
    }
    if (scene.inspectRequested) {
        scene.inspectRequested = false;
        camera.inspect(true);
        scene.track = false;
        observerTab_ = false;
    }
    if (scene.track || camera.detail())
        camera.follow(fleet.at(scene.selected).position(gps));
    if (camera.detail()) {
        auto* draw = ImGui::GetBackgroundDrawList();
        char hint[100];
        std::snprintf(hint, sizeof hint, "G%02d   /   3D MODEL     Drag to rotate   +   Scroll to zoom",
                      fleet.at(scene.selected).prn);
        draw->AddText({(size.x - ImGui::CalcTextSize(hint).x) / 2, layout.sideTop() + 4},
                      IM_COL32(175, 225, 248, 255), hint);
    }
}
} // namespace orbit
