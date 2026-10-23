#include "Controls.hpp"
#include <cstdio>
#include "Overlay.hpp"
#include "simulation/Clock.hpp"
#include <imgui.h>
#include <ctime>

namespace orbit {
void Overlay::timeline(Clock& clock) {
    const auto& io = ImGui::GetIO();
    ui::panel("Timeline", {0, io.DisplaySize.y - 96}, {io.DisplaySize.x, 96});
    if (ui::button("Live", 83, clock.live, icon::broadcast)) {
        clock.live = true;
        clock.paused = false;
        clock.gps = nowGps();
    }
    ImGui::SameLine();
    if (ui::button("Replay", 94, !clock.live, icon::refresh)) {
        clock.reset();
        clock.paused = false;
    }
    ImGui::SameLine();
    if (ui::button("##previous", 36, false, icon::player_skip_back))
        clock.seek(clock.gps - 60);
    ImGui::SetItemTooltip("Back 1 minute");
    ImGui::SameLine();
    if (ui::button("##transport", 48, false,
                   clock.paused ? icon::player_play_filled : icon::player_pause_filled, true) ||
        (!io.WantCaptureKeyboard && ImGui::IsKeyPressed(ImGuiKey_Space)))
        clock.toggle();
    ImGui::SetItemTooltip("Play or pause (Space)");
    ImGui::SameLine();
    if (ui::button("##next", 36, false, icon::player_skip_forward))
        clock.seek(clock.gps + 60);
    ImGui::SetItemTooltip("Forward 1 minute");
    ImGui::SameLine();
    if (ui::button("##resetTime", 36, false, icon::clock))
        clock.reset();
    ImGui::SetItemTooltip("Reset simulation time");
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
    ImGui::SetCursorPos({500, 21});
    const auto color = clock.live ? ui::green : clock.paused ? ui::amber : ui::cyan;
    ui::dot(color);
    ImGui::TextColored(color, "%s", clock.live ? "LIVE" : clock.paused ? "PAUSED" : "REPLAY");
    ImGui::SameLine(590);
    ImGui::TextUnformatted(time);
    double days = (clock.gps - clock.epoch) / 86400.;
    ImGui::SetCursorPos({io.DisplaySize.x - 166, 21});
    ImGui::TextColored(std::abs(days) > 7 ? ui::amber : ImVec4(.6f, .72f, .84f, 1),
                       std::abs(days) > 7 ? "OUT OF RANGE  %+.1f d" : "YUMA   /   ToA %+.1f d", days);
    ImGui::SetCursorPos({16, 59});
    ImGui::TextDisabled("-7 d");
    ImGui::SameLine();
    const float width = io.DisplaySize.x - 102;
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
