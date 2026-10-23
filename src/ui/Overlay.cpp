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

void Overlay::draw() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    const auto& io = ImGui::GetIO();
    if (ImGui::BeginMainMenuBar()) {
        ImGui::TextColored({0.29f, 0.86f, 1, 1}, " ORBITLENS ");
        ImGui::Separator();
        if (ImGui::BeginMenu("View")) {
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
    if (io.DisplaySize.x > 240 && io.DisplaySize.y > 180) {
        auto* canvas = ImGui::GetBackgroundDrawList();
        const ImVec2 center{io.DisplaySize.x / 2, io.DisplaySize.y / 2 - 12};
        canvas->AddCircle(center, 24, IM_COL32(53, 207, 240, 255), 64, 2);
        canvas->AddEllipse(center, {46, 12}, IM_COL32(114, 160, 198, 255), -0.5f, 80, 1.5f);
        canvas->AddCircleFilled({center.x + 40, center.y - 22}, 4, IM_COL32(255, 157, 78, 255));
        const char* label = "OpenGL 4.1 Core ready";
        canvas->AddText({center.x - ImGui::CalcTextSize(label).x / 2, center.y + 44},
                        IM_COL32(154, 180, 206, 255), label);
    }
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
}
