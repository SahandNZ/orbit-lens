#include <cstdio>
#include "Overlay.hpp"
#include "simulation/Clock.hpp"
#include <imgui.h>
#include <ctime>

namespace orbit {
void Overlay::timeline(Clock& clock) {
    const auto& io = ImGui::GetIO();
    ImGui::SetNextWindowPos({0, io.DisplaySize.y - 82});
    ImGui::SetNextWindowSize({io.DisplaySize.x, 82});
    ImGui::Begin("Timeline", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);
    if (ImGui::Button("Live")) {
        clock.live = true;
        clock.paused = false;
        clock.gps = nowGps();
    }
    ImGui::SameLine();
    if (ImGui::Button("Replay")) {
        clock.reset();
        clock.paused = false;
    }
    ImGui::SameLine();
    if (ImGui::Button(clock.paused ? "Play" : "Pause") ||
        (!io.WantCaptureKeyboard && ImGui::IsKeyPressed(ImGuiKey_Space)))
        clock.toggle();
    ImGui::SameLine();
    if (ImGui::Button("Reset"))
        clock.reset();
    ImGui::SameLine();
    ImGui::SetNextItemWidth(90);
    char rate[32];
    std::snprintf(rate, sizeof rate, "%+.0fx", clock.live ? 1 : clock.speed);
    if (ImGui::BeginCombo("##speed", rate)) {
        for (int speed : {-3600, -600, -60, -1, 1, 10, 60, 600, 3600}) {
            std::snprintf(rate, sizeof rate, "%+dx", speed);
            if (ImGui::Selectable(rate)) {
                clock.speed = speed;
                clock.live = false;
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    auto stamp = std::time_t(clock.gps + gpsUnixEpoch);
    char time[48]{};
    if (auto t = std::gmtime(&stamp))
        std::strftime(time, sizeof time, "%Y-%m-%d  %H:%M:%S GPS", t);
    ImGui::TextColored({.32f, .86f, 1, 1}, "%s   %s",
                       clock.live     ? "LIVE"
                       : clock.paused ? "PAUSED"
                                      : "REPLAY",
                       time);
    ImGui::SameLine();
    double days = (clock.gps - clock.epoch) / 86400;
    if (io.DisplaySize.x > 950)
        ImGui::TextColored(std::abs(days) > 7 ? ImVec4(1, .55f, .22f, 1) : ImVec4(.6f, .7f, .82f, 1),
                           "  YUMA prediction   ToA %+.1f d  %s", days,
                           std::abs(days) > 7 ? "OUT OF RANGE" : "");
    float hours = float(days * 24);
    ImGui::SetNextItemWidth(-1);
    if (ImGui::SliderFloat("##time", &hours, -168, 168, "ToA %+.2f hours", ImGuiSliderFlags_AlwaysClamp))
        clock.seek(clock.epoch + hours * 3600.);
    ImGui::End();
}
} // namespace orbit
