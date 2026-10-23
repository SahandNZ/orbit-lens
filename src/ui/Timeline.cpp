#include "Controls.hpp"
#include <cstdio>
#include "Overlay.hpp"
#include "simulation/Clock.hpp"
#include <imgui.h>
#include <ctime>

namespace orbit {
void Overlay::timeline(Clock& clock) {
    const auto& io = ImGui::GetIO();
    ui::panel("Timeline", {0, io.DisplaySize.y - 88}, {io.DisplaySize.x, 88});
    if (ui::button("Live", 65, clock.live)) {
        clock.live = true;
        clock.paused = false;
        clock.gps = nowGps();
    }
    ImGui::SameLine();
    if (ui::button("Replay", 80, !clock.live)) {
        clock.reset();
        clock.paused = false;
    }
    ImGui::SameLine();
    if (ui::button(clock.paused ? "Play" : "Pause", 76) ||
        (!io.WantCaptureKeyboard && ImGui::IsKeyPressed(ImGuiKey_Space)))
        clock.toggle();
    ImGui::SameLine();
    if (ui::button("Reset time", 98))
        clock.reset();
    ImGui::SameLine();
    ImGui::SetNextItemWidth(96);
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
    ImGui::SetCursorPos({480, 20});
    const auto color = clock.live ? ui::green : clock.paused ? ui::amber : ui::cyan;
    ui::dot(color);
    ImGui::TextColored(color, "%s", clock.live ? "LIVE" : clock.paused ? "PAUSED" : "REPLAY");
    ImGui::SameLine(568);
    ImGui::TextUnformatted(time);
    double days = (clock.gps - clock.epoch) / 86400.;
    ImGui::SetCursorPos({io.DisplaySize.x - 197, 20});
    ImGui::TextColored(std::abs(days) > 7 ? ui::amber : ImVec4(.6f, .72f, .84f, 1),
                       std::abs(days) > 7 ? "OUT OF RANGE  %+.1f d" : "YUMA   /   ToA %+.1f d", days);
    ImGui::SetCursorPos({14, 53});
    ImGui::TextDisabled("-7 d");
    ImGui::SameLine();
    const float width = io.DisplaySize.x - 110;
    auto start = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##timeline", {width, 20});
    const float t = std::clamp((io.MousePos.x - start.x) / width, 0.f, 1.f);
    if (ImGui::IsItemActive())
        clock.seek(clock.epoch + (t - .5) * 14 * 86400);
    if (ImGui::IsItemHovered() || ImGui::IsItemActive())
        ImGui::SetTooltip("ToA %+.2f h", (t - .5f) * 336);
    auto* draw = ImGui::GetWindowDrawList();
    float x = start.x, y = start.y + 8;
    float cursor =
        x + width * std::clamp(float((clock.gps - clock.epoch) / (14 * 86400) + .5), 0.f, 1.f);
    draw->AddLine({x, y}, {x + width, y}, IM_COL32(54, 80, 101, 255), 4);
    draw->AddLine({x, y}, {cursor, y}, IM_COL32(53, 170, 212, 255), 4);
    for (int i = 0; i <= 56; ++i) {
        float tick = x + width * i / 56;
        float height = i % 4 ? 2 : 6;
        draw->AddLine({tick, y - height}, {tick, y + height}, IM_COL32(130, 163, 191, 220));
    }
    draw->AddCircleFilled({cursor, y}, 7, IM_COL32(80, 213, 252, 255));
    draw->AddCircleFilled({cursor, y}, 3, IM_COL32_WHITE);
    ImGui::SameLine();
    ImGui::TextDisabled("+7 d");
    ImGui::End();
}
} // namespace orbit
