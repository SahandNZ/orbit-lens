#pragma once
#include <imgui.h>

namespace orbit::ui {
constexpr ImVec4 cyan{.31f, .86f, 1, 1}, amber{1, .68f, .32f, 1}, green{.38f, .91f, .71f, 1};
constexpr auto flags =
    ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings;
inline void panel(const char* title, ImVec2 pos, ImVec2 size) {
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(size);
    ImGui::Begin(title, nullptr, flags);
}
inline bool button(const char* label, float width, bool active = false) {
    if (active) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{.065f, .29f, .38f, 1});
        ImGui::PushStyleColor(ImGuiCol_Text, cyan);
    }
    bool pressed = ImGui::Button(label, {width, 30});
    if (active)
        ImGui::PopStyleColor(2);
    return pressed;
}
inline void heading(const char* text) {
    const auto& fonts = ImGui::GetIO().Fonts->Fonts;
    ImGui::PushFont(fonts[fonts.Size - 1]);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
}
inline void dot(ImVec4 color) {
    auto p = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddCircleFilled({p.x + 5, p.y + 7}, 3.5f, ImGui::GetColorU32(color));
    ImGui::Dummy({10, 14});
    ImGui::SameLine();
}
} // namespace orbit::ui
