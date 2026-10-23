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
    ImVec2 center{origin.x + 102, origin.y + 80};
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
    auto& io = ImGui::GetIO();
    const auto size = io.DisplaySize;
    constexpr auto flags =
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings;
    const ImVec4 cyan{.35f, .86f, 1, 1};
    const ImVec4 orange{1, .66f, .32f, 1};
    const float height = std::max(100.f, size.y - 130);
    if (size.x > 690 && size.y > 300 && scene.panels) {
        ImGui::SetNextWindowPos({12, 38});
        ImGui::SetNextWindowSize({164, height});
        ImGui::Begin("Fleet", nullptr, flags);
        ImGui::TextColored(cyan, "GPS   /   %02zu", fleet.size());
        ImGui::Spacing();
        ImGui::Checkbox("Orbits", &scene.paths);
        ImGui::SameLine();
        ImGui::Checkbox("IDs", &scene.labels);
        ImGui::Separator();
        ImGui::BeginChild("Satellites");
        for (size_t i = 0; i < fleet.size(); ++i) {
            const auto& sat = fleet[i];
            char text[48];
            std::snprintf(text, sizeof text, " G%02d    %s", sat.prn,
                          sat.health ? "CHECK"
                          : scene.observer.look(sat.position(gps)).elevation >= scene.observer.mask
                              ? "IN VIEW"
                              : "GPS");
            if (ImGui::Selectable(text, i == scene.selected, 0, {0, 19}))
                scene.selected = i;
        }
        ImGui::EndChild();
        ImGui::End();

        ImGui::SetNextWindowPos({size.x - 244, 38});
        ImGui::SetNextWindowSize({232, height});
        ImGui::Begin("Inspector", nullptr, flags);
        const auto& sat = fleet.at(scene.selected);
        auto p = sat.position(gps) / 1000.;
        ImGui::TextColored(orange, "GPS  /  PRN %02d", sat.prn);
        ImGui::SameLine();
        ImGui::TextDisabled("%s", sat.health ? "   UNHEALTHY" : "   HEALTHY");
        ImGui::Checkbox("Track satellite", &scene.track);
        ImGui::Separator();
        ImGui::TextDisabled("ORBITAL ELEMENTS");
        ImGui::Text("Altitude     %9.1f km", glm::length(p) - radius / 1000);
        ImGui::Text("ECEF speed   %9.3f km/s", glm::length(sat.velocity(gps)) / 1000);
        ImGui::Text("Period       %9.3f h", tau / sat.motion() / 3600);
        ImGui::Text("Inclination  %9.3f deg", glm::degrees(sat.inclination));
        ImGui::Text("Eccentricity %9.6f", sat.e);
        ImGui::Spacing();
        ImGui::TextDisabled("ECEF POSITION   /   KM");
        ImGui::Text("X  %+12.2f\nY  %+12.2f\nZ  %+12.2f", p.x, p.y, p.z);
        ImGui::Separator();
        groundPanel(scene, fleet, gps);
        ImGui::End();
    }
    if (ImGui::IsKeyPressed(ImGuiKey_R) && !io.WantCaptureKeyboard)
        scene.track = false;
    if (scene.track)
        camera.follow(fleet.at(scene.selected).position(gps));
}
} // namespace orbit
