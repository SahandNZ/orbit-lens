#include "rendering/Earth.hpp"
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
    auto& io = ImGui::GetIO();
    float scale = 1;
    glfwGetWindowContentScale(window, &scale, nullptr);
    scale = std::max(scale, 1.f);
    ImFontConfig config;
    config.OversampleH = 3;
    io.Fonts->AddFontFromFileTTF(ORBIT_ROOT "/assets/fonts/Lato-Regular.ttf", 17 * scale, &config);
    static const ImWchar glyphs[] = {0xe000, 0xfaff, 0};
    ImFontConfig icons;
    icons.MergeMode = true;
    icons.PixelSnapH = true;
    icons.GlyphOffset.y = 2 * scale;
    io.Fonts->AddFontFromFileTTF(ORBIT_ROOT "/assets/fonts/Tabler.ttf", 18 * scale, &icons, glyphs);
    io.Fonts->AddFontFromFileTTF(ORBIT_ROOT "/assets/fonts/Lato-Bold.ttf", 21 * scale, &config);
    io.Fonts->AddFontFromFileTTF(ORBIT_ROOT "/assets/fonts/Lato-Bold.ttf", 14 * scale, &config);
    io.FontGlobalScale = 1 / scale;
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.Colors[ImGuiCol_MenuBarBg] = {0.055f, 0.09f, 0.14f, 1};
    style.Colors[ImGuiCol_CheckMark] = {0.2f, 0.84f, 0.96f, 1};
    style.FramePadding = {8, 7};
    style.ItemSpacing = {7, 5};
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
    style.WindowPadding = {15, 13};
    style.WindowRounding = 11;
    style.FrameRounding = 7;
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

void Overlay::begin(OrbitCamera& camera, Constellation& scene, Earth* earth) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    const auto& io = ImGui::GetIO();
    toolbar(camera, scene, earth);
    if (!io.WantCaptureMouse && io.DisplaySize.y > 0) {
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Left))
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
