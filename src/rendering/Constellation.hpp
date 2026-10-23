#pragma once
#include "gnss/Observer.hpp"
#include "orbital/Gps.hpp"
#include "camera/OrbitCamera.hpp"
#include <imgui.h>
#include <optional>

namespace orbit {
struct Constellation {
    std::optional<size_t> pressedOrbit;
    Observer observer;
    bool inspectRequested = false;
    bool showFootprint = true;
    float fovDegrees = 12.f;
    bool lines = false;
    size_t selected = 0;
    bool track = false, panels = true;
    bool paths = true, labels = true;
    void draw(const OrbitCamera& camera, const std::vector<Satellite>& fleet, double gps);
};
} // namespace orbit
