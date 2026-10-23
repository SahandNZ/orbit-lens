#include "Controls.hpp"
#include "camera/OrbitCamera.hpp"
#include "Overlay.hpp"
#include "rendering/Constellation.hpp"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>
#include <stdexcept>

namespace orbit {
Overlay::Overlay(GLFWwindow* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
#ifdef __APPLE__
    float scale = 1;
    glfwGetWindowContentScale(window, &scale, nullptr);
    ImGui::GetIO().Fonts->AddFontFromFileTTF("/System/Library/Fonts/Menlo.ttc", 14 * scale);
    ImGui::GetIO().Fonts->AddFontFromFileTTF("/System/Library/Fonts/Supplemental/Arial Bold.ttf",
                                             18 * scale);
    ImGui::GetIO().FontGlobalScale = 1 / scale;
#endif
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.Colors[ImGuiCol_MenuBarBg] = {0.055f, 0.09f, 0.14f, 1};
    style.Colors[ImGuiCol_CheckMark] = {0.2f, 0.84f, 0.96f, 1};
    style.FramePadding = {8, 7};
    style.ItemSpacing = {7, 6};
    style.PopupRounding = 7;
    style.ScrollbarSize = 7;
    style.GrabMinSize = 11;
    style.GrabRounding = 6;
    style.Colors[ImGuiCol_Text] = {.88f, .93f, .99f, 1};
    style.Colors[ImGuiCol_TextDisabled] = {.54f, .65f, .75f, 1};
    style.Colors[ImGuiCol_PopupBg] = {.046f, .085f, .135f, 1};
    style.Colors[ImGuiCol_ButtonHovered] = {.13f, .33f, .45f, 1};
    style.Colors[ImGuiCol_ButtonActive] = {.1f, .42f, .53f, 1};
    style.Colors[ImGuiCol_Separator] = {.14f, .22f, .30f, 1};
    style.Colors[ImGuiCol_HeaderHovered] = {.11f, .23f, .33f, 1};
    style.WindowPadding = {14, 12};
    style.WindowRounding = 6;
    style.FrameRounding = 6;
    style.Colors[ImGuiCol_WindowBg] = {.033f, .065f, .105f, .97f};
    style.Colors[ImGuiCol_Border] = {.14f, .24f, .32f, .65f};
    style.Colors[ImGuiCol_FrameBg] = {.08f, .145f, .21f, 1};
    style.Colors[ImGuiCol_Button] = {.09f, .19f, .28f, 1};
    style.Colors[ImGuiCol_Header] = {.08f, .34f, .45f, 1};
    style.Colors[ImGuiCol_SliderGrab] = {.27f, .82f, 1, 1};
    if (!ImGui_ImplGlfw_InitForOpenGL(window, true)) {
        ImGui::DestroyContext();
        throw std::runtime_error("ImGui GLFW backend failed");
    }
    if (!ImGui_ImplOpenGL3_Init("#version 410 core")) {
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        throw std::runtime_error("ImGui OpenGL backend failed");
    }
}

Overlay::~Overlay() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void Overlay::begin(OrbitCamera& camera, Constellation& scene) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    const auto& io = ImGui::GetIO();
    ui::panel("Toolbar", {0, 0}, {io.DisplaySize.x, 54});
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddCircle({30, 27}, 10, IM_COL32(73, 221, 255, 255), 40, 1.6f);
    draw->AddEllipse({30, 27}, {17, 5}, IM_COL32(110, 181, 225, 255), -.55f, 40, 1.4f);
    draw->AddCircleFilled({44, 18}, 3, IM_COL32(255, 171, 72, 255));
    ImGui::SetCursorPos({56, 18});
    ui::heading("OrbitLens");
    ImGui::SetCursorPos({158, 12});
    if (ui::button("Layers  +", 94, ImGui::IsPopupOpen("Layers")))
        ImGui::OpenPopup("Layers");
    ImGui::SetNextWindowPos({158, 48});
    if (ImGui::BeginPopup("Layers")) {
        ImGui::TextDisabled("DISPLAY");
        ImGui::MenuItem("Orbit paths", nullptr, &scene.paths);
        ImGui::MenuItem("Satellite IDs", nullptr, &scene.labels);
        ImGui::MenuItem("Simulated FOV", nullptr, &scene.showFootprint);
        ImGui::MenuItem("Sight lines", nullptr, &scene.lines);
        ImGui::MenuItem("Atmosphere", nullptr, &atmosphere);
        ImGui::Separator();
        ImGui::MenuItem("Side panels", nullptr, &scene.panels);
        if (ImGui::MenuItem("Vertical sync", nullptr, &vsync_))
            glfwSwapInterval(vsync_ ? 1 : 0);
        ImGui::EndPopup();
    }
    ImGui::SameLine();
    if (ui::button("Panels", 74, scene.panels))
        scene.panels = !scene.panels;
    ImGui::SameLine(365);
    if (ui::button("Reset view", 105)) {
        scene.track = false;
        camera.reset();
    }
    ImGui::SetItemTooltip("Restore rotation and zoom (R)");
    ImGui::SameLine();
    if (ui::button("Reset rotation", 134)) {
        scene.track = false;
        camera.resetRotation();
    }
    ImGui::SetItemTooltip("Restore the starting angle and keep zoom");
    ImGui::SameLine();
    if (ui::button("Reset zoom", 105))
        camera.resetZoom();
    ImGui::SetItemTooltip("Restore camera distance and keep orientation");
    ImGui::SetCursorPos({io.DisplaySize.x - 222, 12});
    if (camera.detail()) {
        if (ui::button("Back to Earth", 126, true))
            camera.inspect(false);
    } else {
        if (ui::button("True scale", 126, camera.trueScale()))
            camera.toggleScale();
        ImGui::SetItemTooltip("Orbit distances: %s. Satellite symbols remain enlarged.",
                              camera.trueScale() ? "actual" : "38% of actual");
    }
    ImGui::SetCursorPos({io.DisplaySize.x - 85, 20});
    ImGui::TextColored(ui::cyan, "%4.0f FPS", io.Framerate);
    ImGui::End();
    if (!io.WantCaptureMouse && io.DisplaySize.y > 0) {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
            camera.drag(io.MouseDelta.x / io.DisplaySize.y, io.MouseDelta.y / io.DisplaySize.y);
        camera.zoom(io.MouseWheel);
    }
    if (!io.WantCaptureKeyboard && ImGui::IsKeyPressed(ImGuiKey_R)) {
        scene.track = false;
        camera.reset();
    }
    camera.update(io.DeltaTime);
}

void Overlay::finish() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
} // namespace orbit
