#pragma once
struct GLFWwindow;

namespace orbit {
class Overlay {
    bool vsync_ = true;
public:
    explicit Overlay(GLFWwindow* window);
    ~Overlay();
    Overlay(const Overlay&) = delete;
    Overlay& operator=(const Overlay&) = delete;
    void draw();
};
}
