#include "Window.hpp"
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <cstdio>
#include <stdexcept>

namespace orbit {
Window::Runtime::Runtime() {
    glfwSetErrorCallback([](int code, const char* reason) {
        std::fprintf(stderr, "GLFW %d: %s\n", code, reason);
    });
    if (!glfwInit()) throw std::runtime_error("GLFW initialization failed");
}

Window::Runtime::~Runtime() { glfwTerminate(); }

Window::Window(bool visible) : handle_(nullptr, glfwDestroyWindow) {
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_VISIBLE, visible ? GLFW_TRUE : GLFW_FALSE);
    handle_.reset(glfwCreateWindow(1200, 760, "OrbitLens", nullptr, nullptr));
    if (!handle_) throw std::runtime_error("Cannot create an OpenGL 4.1 Core window");
    glfwSetWindowSizeLimits(native(), 960, 650, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwMakeContextCurrent(native());
    if (!gladLoadGL(glfwGetProcAddress) || !GLAD_GL_VERSION_4_1)
        throw std::runtime_error("OpenGL 4.1 is required");
    glfwSwapInterval(visible ? 1 : 0);
    std::printf("OpenGL %s | %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));
}

glm::ivec2 Window::framebufferSize() const {
    glm::ivec2 size{};
    glfwGetFramebufferSize(native(), &size.x, &size.y);
    return size;
}

bool Window::closing() const {
    return glfwWindowShouldClose(native()) || glfwGetKey(native(), GLFW_KEY_ESCAPE) == GLFW_PRESS;
}

void Window::present() const { glfwSwapBuffers(native()); }
}
