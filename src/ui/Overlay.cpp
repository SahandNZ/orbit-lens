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
    ImGui::GetIO().FontGlobalScale = 1 / scale;
#endif
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.Colors[ImGuiCol_MenuBarBg] = {0.055f, 0.09f, 0.14f, 1};
    style.Colors[ImGuiCol_CheckMark] = {0.2f, 0.84f, 0.96f, 1};
    style.FramePadding = {5, 4};
    style.WindowPadding = {10, 10};
    style.WindowRounding = 6;
    style.FrameRounding = 3;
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
    if (ImGui::BeginMainMenuBar()) {
        ImGui::TextColored({0.29f, 0.86f, 1, 1}, " ORBITLENS ");
        ImGui::Separator();
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Side panels", nullptr, &scene.panels);
            ImGui::MenuItem("Orbit paths", nullptr, &scene.paths);
            ImGui::MenuItem("Satellite IDs", nullptr, &scene.labels);
            ImGui::MenuItem("Atmosphere", nullptr, &atmosphere);
            if (ImGui::MenuItem("Reset camera", "R")) {
                scene.track = false;
                camera.reset();
            }
            bool sync = vsync_;
            if (ImGui::MenuItem("Vertical sync", nullptr, &sync)) {
                vsync_ = sync;
                glfwSwapInterval(sync ? 1 : 0);
            }
            ImGui::EndMenu();
        }
        if (io.DisplaySize.x > 790) {
            ImGui::Separator();
            ImGui::TextDisabled("GPS    /    ECEF    /    Instantaneous orbits");
        }
        if (io.DisplaySize.x > 420) {
            ImGui::SameLine(io.DisplaySize.x - 218);
            ImGui::TextDisabled("%.0f x %.0f px   %5.1f FPS",
                                io.DisplaySize.x * io.DisplayFramebufferScale.x,
                                io.DisplaySize.y * io.DisplayFramebufferScale.y, io.Framerate);
        }
        ImGui::EndMainMenuBar();
    }
    if (!io.WantCaptureMouse && io.DisplaySize.y > 0) {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
            camera.drag(io.MouseDelta.x / io.DisplaySize.y, io.MouseDelta.y / io.DisplaySize.y);
        camera.zoom(io.MouseWheel);
    }
    if (!io.WantCaptureKeyboard && ImGui::IsKeyPressed(ImGuiKey_R))
        camera.reset();
    camera.update(io.DeltaTime);
}

void Overlay::finish() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
} // namespace orbit
