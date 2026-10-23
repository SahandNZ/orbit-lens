#pragma once
#include <glm/vec2.hpp>
#include <memory>

struct GLFWwindow;

namespace orbit {
class Window {
    struct Runtime {
        Runtime();
        ~Runtime();
    };
    // Members are destroyed in reverse order. GLFW must outlive its window.
    Runtime runtime_;
    std::unique_ptr<GLFWwindow, void (*)(GLFWwindow*)> handle_;

public:
    explicit Window(bool visible = true);
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    [[nodiscard]] GLFWwindow* native() const noexcept { return handle_.get(); }
    [[nodiscard]] glm::ivec2 framebufferSize() const;
    [[nodiscard]] bool closing() const;
    void present() const;
};
}
