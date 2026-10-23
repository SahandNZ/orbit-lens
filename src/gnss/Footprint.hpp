#pragma once
#include "orbital/Gps.hpp"
#include <cmath>
#include <algorithm>

namespace orbit {
// Nadir-pointing circular sensor on a spherical Earth. Angles are in radians.
struct Footprint {
    glm::dvec3 axis{};
    double halfAngle = 0;
    static Footprint nadir(glm::dvec3 position, double fullFov) {
        double ratio = glm::length(position) / radius;
        if (ratio <= 1 || fullFov <= 0)
            return {};
        double cone = std::min(fullFov * .5, std::asin(1 / ratio));
        return {glm::normalize(position), std::asin(std::min(1., ratio * std::sin(cone))) - cone};
    }
};
} // namespace orbit
