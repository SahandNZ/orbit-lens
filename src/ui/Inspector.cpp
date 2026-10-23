#include "Controls.hpp"
#include "gnss/Footprint.hpp"
#include "Overlay.hpp"
#include "rendering/Constellation.hpp"
#include <cstdio>

namespace orbit {
namespace {
void groundPanel(Constellation& scene, const std::vector<Satellite>& fleet, double gps) {
    auto& site = scene.observer;
    ImGui::TextDisabled("GROUND OBSERVER");
    auto input = [](const char* name, double& value, double lo, double hi, const char* format) {
        ImGui::SetNextItemWidth(110);
        ImGui::DragScalar(name, ImGuiDataType_Double, &value, .1f, &lo, &hi, format,
                          ImGuiSliderFlags_AlwaysClamp);
    };
    input("Latitude", site.latitude, -90, 90, "%.4f deg");
    input("Longitude", site.longitude, -180, 180, "%.4f deg");
    input("Height", site.altitude, -500, 100000, "%.0f m");
    input("Mask", site.mask, 0, 90, "%.1f deg");
    ImGui::Checkbox("Sight lines", &scene.lines);
    const auto look = site.look(fleet.at(scene.selected).position(gps));
    ImGui::Text("Az %05.1f    El %+.1f deg", look.azimuth, look.elevation);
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
    const float height = size.y - 166;
    if (scene.panels) {
        ui::panel("Fleet", {12, 66}, {204, height});
        ui::heading("GPS satellites");
        ImGui::SameLine(158);
        ImGui::TextColored(ui::cyan, "%02zu", fleet.size());
        ImGui::Spacing();
        if (ui::button("All", 66, !visibleOnly_))
            visibleOnly_ = false;
        ImGui::SameLine();
        if (ui::button("Visible", 101, visibleOnly_))
            visibleOnly_ = true;
        ImGui::Spacing();
        ImGui::TextDisabled(" PRN     ELEVATION");
        ImGui::Separator();
        ImGui::BeginChild("Satellites");
        int shown = 0;
        for (size_t i = 0; i < fleet.size(); ++i) {
            const auto& sat = fleet[i];
            auto el = scene.observer.look(sat.position(gps)).elevation;
            bool visible = !sat.health && el >= scene.observer.mask;
            if (visibleOnly_ && !visible)
                continue;
            ++shown;
            ImGui::PushID(int(i));
            auto pos = ImGui::GetCursorScreenPos();
            if (ImGui::Selectable("##row", i == scene.selected, ImGuiSelectableFlags_AllowDoubleClick,
                                  {0, 23})) {
                scene.selected = i;
                if (ImGui::IsMouseDoubleClicked(0))
                    scene.inspectRequested = true;
            }
            auto* draw = ImGui::GetWindowDrawList();
            char id[12], angle[16];
            std::snprintf(id, sizeof id, "G%02d", sat.prn);
            std::snprintf(angle, sizeof angle, "%+5.1f", el);
            const auto tint = visible ? ui::green : ImVec4{.52f, .62f, .72f, 1};
            draw->AddCircleFilled({pos.x + 8, pos.y + 11}, 3.5f,
                                  ImGui::GetColorU32(sat.health ? ui::amber : tint));
            draw->AddText({pos.x + 21, pos.y + 4},
                          ImGui::GetColorU32(i == scene.selected ? ui::amber : ImVec4{.88f, .94f, 1, 1}),
                          id);
            draw->AddText({pos.x + 61, pos.y + 4}, ImGui::GetColorU32(tint), angle);
            draw->AddRectFilled({pos.x + 111, pos.y + 9}, {pos.x + 160, pos.y + 13},
                                IM_COL32(42, 63, 81, 255), 2);
            if (el > 0)
                draw->AddRectFilled({pos.x + 111, pos.y + 9},
                                    {pos.x + 111 + float(el) * 49 / 90, pos.y + 13},
                                    ImGui::GetColorU32(tint), 2);
            ImGui::SetItemTooltip("%s  /  %.1f deg\nDouble-click to inspect",
                                  sat.health ? "Unhealthy"
                                  : visible  ? "Visible"
                                             : "Below mask",
                                  el);
            ImGui::PopID();
        }
        if (!shown)
            ImGui::TextDisabled("No visible satellites");
        ImGui::EndChild();
        ImGui::End();

        ui::panel("Inspector", {size.x - 268, 66}, {256, height});
        auto& sat = fleet.at(scene.selected);
        auto p = sat.position(gps);
        char name[40];
        std::snprintf(name, sizeof name, "GPS   /   G%02d", sat.prn);
        ui::heading(name);
        ImGui::SameLine(146);
        ui::dot(sat.health ? ui::amber : ui::green);
        ImGui::TextDisabled("%s", sat.health ? "Check" : "Healthy");
        ImGui::Spacing();
        if (ui::button("Satellite", 108, !observerTab_))
            observerTab_ = false;
        ImGui::SameLine();
        if (ui::button("Observer", 108, observerTab_))
            observerTab_ = true;
        ImGui::Separator();
        if (observerTab_) {
            groundPanel(scene, fleet, gps);
        } else {
            if (ui::button(camera.detail() ? "Back to Earth" : "Zoom to sat", 123, camera.detail())) {
                camera.inspect(!camera.detail());
                scene.track = false;
            }
            ImGui::SameLine();
            ImGui::BeginDisabled(camera.detail());
            if (ui::button(scene.track ? "Tracking" : "Track", 93, scene.track))
                scene.track = !scene.track;
            ImGui::EndDisabled();
            ImGui::Spacing();
            if (camera.detail())
                ImGui::TextColored(ui::amber, "Illustrative 3D model");
            auto value = [](const char* label, const char* format, double number) {
                ImGui::TextDisabled("%s", label);
                ImGui::SameLine(126);
                ImGui::Text(format, number);
            };
            ImGui::TextColored(ui::cyan, "ORBITAL ELEMENTS");
            value("Altitude", "%.1f km", (glm::length(p) - radius) / 1000);
            value("ECEF speed", "%.3f km/s", glm::length(sat.velocity(gps)) / 1000);
            value("Period", "%.3f h", tau / sat.motion() / 3600);
            value("Inclination", "%.2f deg", glm::degrees(sat.inclination));
            value("Eccentricity", "%.6f", sat.e);
            ImGui::Spacing();
            ImGui::TextColored(ui::cyan, "ECEF POSITION   /   KM");
            value("X", "%+.2f", p.x / 1000);
            value("Y", "%+.2f", p.y / 1000);
            value("Z", "%+.2f", p.z / 1000);
            ImGui::Separator();
            ImGui::Checkbox("Simulated FOV", &scene.showFootprint);
            ImGui::SetItemTooltip(
                "Hypothetical camera pointing straight down.\nGPS almanacs contain no imaging data.");
            ImGui::SameLine();
            if (ui::button("Focus", 72)) {
                camera.inspect(false);
                camera.focus();
                scene.showFootprint = true;
                scene.track = true;
            }
            ImGui::BeginDisabled(!scene.showFootprint);
            ImGui::TextDisabled("Field of view");
            ImGui::SameLine(126);
            ImGui::Text("%.1f deg", scene.fovDegrees);
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("##angle", &scene.fovDegrees, 2, 24, "", ImGuiSliderFlags_AlwaysClamp);
            auto footprint = Footprint::nadir(p, glm::radians(double(scene.fovDegrees)));
            value("Ground radius", "%.0f km", footprint.halfAngle * radius / 1000);
            ImGui::EndDisabled();
            ImGui::Separator();
            auto look = scene.observer.look(p);
            ImGui::TextColored(ui::cyan, "OBSERVER ANGLES");
            ImGui::Text("Az %05.1f    El %+.1f deg", look.azimuth, look.elevation);
            ImGui::Spacing();
            ui::dot(look.elevation >= scene.observer.mask && !sat.health ? ui::green : ui::amber);
            ImGui::TextDisabled("%s", sat.health                              ? "Unhealthy"
                                      : look.elevation >= scene.observer.mask ? "Above elevation mask"
                                                                              : "Below elevation mask");
        }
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
        auto* draw = ImGui::GetForegroundDrawList();
        char hint[100];
        std::snprintf(hint, sizeof hint, "G%02d   /   3D MODEL     Drag to rotate   +   Scroll to zoom",
                      fleet.at(scene.selected).prn);
        draw->AddText({(size.x - ImGui::CalcTextSize(hint).x) / 2, 75}, IM_COL32(175, 225, 248, 255),
                      hint);
    }
}
} // namespace orbit
