#pragma once
#include "orbital/Gps.hpp"
#include <cmath>

namespace orbit {
struct Look {
    double azimuth, elevation;
};

struct Observer {
    double latitude = 35.6892, longitude = 51.389, altitude = 1200, mask = 5;
    glm::dvec3 up() const {
        auto lat = glm::radians(latitude), lon = glm::radians(longitude);
        return {cos(lat) * cos(lon), cos(lat) * sin(lon), sin(lat)};
    }
    glm::dvec3 position() const {
        constexpr double e2 = 6.69437999014e-3;
        auto normal = up();
        double n = radius / sqrt(1 - e2 * normal.z * normal.z);
        return normal * glm::dvec3(n + altitude, n + altitude, n * (1 - e2) + altitude);
    }
    Look look(glm::dvec3 point) const {
        const double lon = glm::radians(longitude);
        const glm::dvec3 east{-sin(lon), cos(lon), 0};
        const auto delta = point - position(), vertical = up();
        double e = glm::dot(delta, east), n = glm::dot(delta, glm::cross(vertical, east));
        return {fmod(glm::degrees(atan2(e, n)) + 360., 360.),
                glm::degrees(atan2(glm::dot(delta, vertical), hypot(e, n)))};
    }
};
} // namespace orbit
