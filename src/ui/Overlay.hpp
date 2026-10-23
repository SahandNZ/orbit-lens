#pragma once
#include "orbital/Gps.hpp"
struct GLFWwindow;

namespace orbit {
class OrbitCamera;
class Overlay {
    char search_[16]{};
    int lastSelection_ = -1;
    bool visibleOnly_ = false, observerTab_ = false;
    void toolbar(OrbitCamera&, struct Constellation&, class Earth*);
    bool vsync_ = true;

  public:
    explicit Overlay(GLFWwindow* window);
    ~Overlay();
    Overlay(const Overlay&) = delete;
    Overlay& operator=(const Overlay&) = delete;
    bool atmosphere = true;
    void begin(OrbitCamera& camera, struct Constellation& scene, class Earth* earth = nullptr);
    void panels(Constellation& scene, OrbitCamera& camera, const std::vector<Satellite>& fleet,
                double gps);
    void timeline(struct Clock& clock);
    void finish();
};
} // namespace orbit
