#pragma once
#include "Icons.hpp"
#include "Layout.hpp"
#include <imgui.h>
#include <string>
#include <algorithm>

namespace orbit::ui {
constexpr ImVec4 cyan{.31f, .86f, 1, 1}, amber{1, .68f, .32f, 1}, green{.38f, .91f, .71f, 1};
constexpr ImVec4 muted{.58f, .68f, .79f, 1}, ink{.025f, .085f, .125f, 1};
constexpr auto flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                       ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove |
                       ImGuiWindowFlags_NoSavedSettings;
inline void panel(const char* title, ImVec2 pos, ImVec2 size) {
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(size);
    ImGui::Begin(title, nullptr, flags);
}
inline void heading(const char* text) {
    ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[1]);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
}
inline void dot(ImVec4 color) {
    auto p = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddCircleFilled({p.x + 4, p.y + 8}, 3.5f, ImGui::GetColorU32(color));
    ImGui::Dummy({8, 16});
    ImGui::SameLine();
}
inline void hand() {
    if (ImGui::IsItemHovered())
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
}
inline bool button(const char* label, float width, bool active = false, const char* symbol = "",
                   bool primary = false) {
    std::string caption = symbol;
    if (*symbol && *label && *label != '#')
        caption += "  ";
    caption += label;
    auto fill = primary ? cyan : active ? ImVec4{.06f, .23f, .31f, 1} : ImVec4{.073f, .119f, .18f, 1};
    ImGui::PushStyleColor(ImGuiCol_Button, fill);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
                          primary ? ImVec4{.57f, .94f, 1, 1} : ImVec4{.13f, .24f, .34f, 1});
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,
                          primary ? ImVec4{.2f, .72f, .91f, 1} : ImVec4{.08f, .32f, .42f, 1});
    ImGui::PushStyleColor(ImGuiCol_Text, primary ? ink : active ? cyan : ImVec4{.84f, .90f, .97f, 1});
    bool result = ImGui::Button(caption.c_str(), {width, 33});
    if (!primary) {
        auto stroke = active || ImGui::IsItemHovered() ? ImVec4{.18f, .56f, .69f, .82f}
                                                       : ImVec4{.22f, .31f, .41f, .68f};
        ImGui::GetWindowDrawList()->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                                            ImGui::GetColorU32(stroke), 7);
    }
    hand();
    ImGui::PopStyleColor(4);
    return result;
}
inline void tabs(const char* first, const char* second, bool& value) {
    auto p = ImGui::GetCursorScreenPos();
    float w = ImGui::GetContentRegionAvail().x;
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(p, {p.x + w, p.y + 35}, IM_COL32(4, 12, 22, 255), 8);
    for (int i = 0; i < 2; ++i) {
        auto label = i ? second : first;
        ImVec2 a{p.x + i * w / 2 + 3, p.y + 3};
        ImGui::SetCursorScreenPos(a);
        if (ImGui::InvisibleButton(label, {w / 2 - 6, 29}))
            value = i;
        hand();
        if (value == i || ImGui::IsItemHovered())
            draw->AddRectFilled(a, {a.x + w / 2 - 6, a.y + 29},
                                value == i ? IM_COL32(31, 57, 76, 255) : IM_COL32(20, 36, 52, 255), 6);
        float text = ImGui::CalcTextSize(label).x;
        draw->AddText({a.x + w / 4 - 3 - text / 2, a.y + 6},
                      ImGui::GetColorU32(value == i ? cyan : muted), label);
    }
    ImGui::Dummy({1, 1});
}
inline bool toggle(const char* label, bool& value, float width = 0) {
    auto p = ImGui::GetCursorScreenPos();
    if (!width)
        width = ImGui::GetContentRegionAvail().x;
    bool changed = ImGui::InvisibleButton(label, {width, 26});
    if (changed)
        value = !value;
    hand();
    auto* draw = ImGui::GetWindowDrawList();
    bool hover = ImGui::IsItemHovered();
    draw->AddText({p.x, p.y + 5},
                  ImGui::GetColorU32(hover ? cyan : ImGui::GetStyleColorVec4(ImGuiCol_Text)), label);
    float x = p.x + width - 34;
    draw->AddRectFilled({x, p.y + 4}, {x + 34, p.y + 22},
                        ImGui::GetColorU32(value ? cyan : ImVec4{.21f, .29f, .38f, 1}), 9);
    draw->AddCircleFilled({x + (value ? 25 : 9), p.y + 13}, 6, ImGui::GetColorU32(value ? ink : muted),
                          24);
    return changed;
}
inline void section(const char* text) {
    ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[2]);
    ImGui::TextColored(muted, "%s", text);
    ImGui::PopFont();
}
inline void slider(const char* id, float& value, float lo, float hi) {
    auto p = ImGui::GetCursorScreenPos();
    float width = ImGui::GetContentRegionAvail().x;
    ImGui::InvisibleButton(id, {width, 18});
    hand();
    if (ImGui::IsItemActive())
        value =
            lo + (hi - lo) * std::clamp((ImGui::GetIO().MousePos.x - p.x - 7) / (width - 14), 0.f, 1.f);
    auto* draw = ImGui::GetWindowDrawList();
    float x = p.x + 7 + (width - 14) * (value - lo) / (hi - lo);
    float y = p.y + 9;
    draw->AddRectFilled({p.x, y - 2}, {p.x + width, y + 2}, IM_COL32(49, 70, 92, 255), 2);
    draw->AddRectFilled({p.x, y - 2}, {x, y + 2}, ImGui::GetColorU32(cyan), 2);
    draw->AddCircleFilled({x, y}, ImGui::IsItemHovered() ? 8 : 6, ImGui::GetColorU32(cyan), 32);
    draw->AddCircleFilled({x, y}, 3, ImGui::GetColorU32(ink), 16);
}
} // namespace orbit::ui
