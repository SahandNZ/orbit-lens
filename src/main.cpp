#include "rendering/Earth.hpp"
#include "rendering/Window.hpp"
#include "ui/Overlay.hpp"
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) try {
    const bool smoke = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
    orbit::Window window(!smoke);
    orbit::Overlay overlay(window.native());
    orbit::OrbitCamera camera;
    orbit::Earth earth;
    int remaining = 3;
    while (!window.closing()) {
        glfwPollEvents();
        const auto size = window.framebufferSize();
        if (size.x <= 0 || size.y <= 0) {
            if (smoke) return 1;
            glfwWaitEventsTimeout(0.1);
            continue;
        }
        glViewport(0, 0, size.x, size.y);
        glClearColor(0.024f, 0.043f, 0.078f, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        overlay.begin(camera);
        earth.draw(camera, size, overlay.atmosphere);
        overlay.finish();
        window.present();
        if (smoke) {
            if (glGetError() != GL_NO_ERROR) return 1;
            if (--remaining == 0) return 0;
        }
    }
    return smoke ? 1 : 0;
} catch (const std::exception& error) {
    std::cerr << "OrbitLens: " << error.what() << '\n';
    return 1;
}
