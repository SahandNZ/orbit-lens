#include "camera/OrbitCamera.hpp"
#include "Overlay.hpp"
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
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.Colors[ImGuiCol_MenuBarBg] = {0.055f, 0.09f, 0.14f, 1};
    style.Colors[ImGuiCol_CheckMark] = {0.2f, 0.84f, 0.96f, 1};
    style.FramePadding = {8, 8};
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

void Overlay::begin(OrbitCamera& camera) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    const auto& io = ImGui::GetIO();
    if (ImGui::BeginMainMenuBar()) {
        ImGui::TextColored({0.29f, 0.86f, 1, 1}, " ORBITLENS ");
        ImGui::Separator();
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Atmosphere", nullptr, &atmosphere);
            if (ImGui::MenuItem("Reset camera", "R")) camera.reset();
            bool sync = vsync_;
            if (ImGui::MenuItem("Vertical sync", nullptr, &sync)) {
                vsync_ = sync;
                glfwSwapInterval(sync ? 1 : 0);
            }
            ImGui::EndMenu();
        }
        if (io.DisplaySize.x > 380) {
            ImGui::SameLine(io.DisplaySize.x - 185);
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
    if (!io.WantCaptureKeyboard && ImGui::IsKeyPressed(ImGuiKey_R)) camera.reset();
    camera.update(io.DeltaTime);
}

void Overlay::finish() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
}
