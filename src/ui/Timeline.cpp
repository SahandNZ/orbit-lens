#include "Controls.hpp"
#include <cstdio>
#include "Overlay.hpp"
#include "simulation/Clock.hpp"
#include <imgui.h>
#include <ctime>

namespace orbit {
void Overlay::timeline(Clock& clock) {
    const auto& io = ImGui::GetIO();
    const ui::Layout layout{io.DisplaySize};
    ui::panel("Timeline", {layout.gap, layout.timelineTop()}, {layout.width(), layout.timelineHeight});
    if (ui::button("Live", 83, clock.live, icon::broadcast)) {
        clock.goLive(nowGps());
    }
    ImGui::SameLine();
    if (ui::button("Replay", 94, !clock.live, icon::refresh)) {
        clock.replay();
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
    std::snprintf(rate, sizeof rate, "%+.0fx", clock.speed);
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
    ImGui::SameLine(581);
    ImGui::TextUnformatted(time);
    constexpr double day = 86400., range = 7 * day;
    const bool stale = std::abs(clock.gps - clock.epoch) > range;
    const char* reference = clock.live ? "Now" : clock.liveOrigin() ? "Live start" : "ToA";
    char offset[48];
    if (clock.live)
        std::snprintf(offset, sizeof offset, "Now   0 s");
    else if (std::abs(clock.offset()) < 3600)
        std::snprintf(offset, sizeof offset, "%s   %+.0f s", reference, clock.offset());
    else
        std::snprintf(offset, sizeof offset, "%s   %+.2f h", reference, clock.offset() / 3600);
    const float right = ImGui::GetWindowContentRegionMax().x;
    std::string status = stale ? "Stale YUMA  |  " : "";
    status += offset;
    if (stale && layout.width() < 1050)
        status = "Stale  |  " + std::string(offset);
    ImGui::SetCursorPos({right - ImGui::CalcTextSize(status.c_str()).x, 21});
    ImGui::TextColored(stale ? ui::amber : ui::muted, "%s", status.c_str());
    ImGui::SetItemTooltip("YUMA epoch offset: %+.2f days", (clock.gps - clock.epoch) / day);

    const float pad = ImGui::GetStyle().WindowPadding.x;
    const float gutter = ImGui::CalcTextSize("+7 d").x + 12;
    const float width = layout.width() - 2 * (pad + gutter);
    ImGui::SetCursorPos({pad, 59});
    ImGui::TextDisabled("-7 d");
    ImGui::SetCursorPos({pad + gutter, 57});
    const auto start = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##timeline", {width, 20});
    const double t = std::clamp((io.MousePos.x - start.x) / width, 0.f, 1.f);
    const double seconds = std::abs(t - .5) * width < 3 ? 0 : (t - .5) * 2 * range;
    if (ImGui::IsItemActive())
        clock.seekOffset(seconds);
    if (ImGui::IsItemHovered() || ImGui::IsItemActive())
        ImGui::SetTooltip("%s %+.2f h", reference, seconds / 3600.);
    auto* draw = ImGui::GetWindowDrawList();
    float x = start.x, y = start.y + 10;
    float cursor = x + width * std::clamp(float(clock.offset() / (2 * range) + .5), 0.f, 1.f);
    draw->AddLine({x, y}, {x + width, y}, IM_COL32(54, 80, 101, 255), 4);
    draw->AddLine({x, y}, {cursor, y}, IM_COL32(53, 170, 212, 255), 4);
    for (int i = 0; i <= 56; ++i) {
        float tick = x + width * i / 56;
        float height = i % 4 ? 2 : 6;
        draw->AddLine({tick, y - height}, {tick, y + height}, IM_COL32(130, 163, 191, 220));
    }
    draw->AddCircleFilled({cursor, y}, 7, IM_COL32(80, 213, 252, 255));
    draw->AddCircleFilled({cursor, y}, 3, IM_COL32_WHITE);
    ImGui::SetCursorPos({right - ImGui::CalcTextSize("+7 d").x, 59});
    ImGui::TextDisabled("+7 d");
    ImGui::End();
}
} // namespace orbit
