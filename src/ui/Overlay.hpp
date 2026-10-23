#pragma once
struct GLFWwindow;

namespace orbit {
class OrbitCamera;
class Overlay {
    bool vsync_ = true;
public:
    explicit Overlay(GLFWwindow* window);
    ~Overlay();
    Overlay(const Overlay&) = delete;
    Overlay& operator=(const Overlay&) = delete;
    bool atmosphere = true;
    void begin(OrbitCamera& camera);
    void finish();
};
}
