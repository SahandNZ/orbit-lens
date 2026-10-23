#pragma once
#include "Clock.hpp"
#include <glm/gtc/matrix_transform.hpp>

namespace orbit {
inline glm::dvec3 equatorial(double raHours, double degrees) {
    const double a = glm::radians(raHours * 15), d = glm::radians(degrees);
    return {cos(a) * cos(d), sin(a) * cos(d), sin(d)};
}
inline glm::dmat4 skyRotation(double gps) {
    const double days = (gps + gpsUnixEpoch - gpsMinusUtc - 946728000.) / 86400.;
    const double t = days / 36525.;
    // J2000 mean equator to mean equator of date, then Greenwich sidereal rotation.
    const double zeta = glm::radians((2306.2181 * t + .30188 * t * t + .017998 * t * t * t) / 3600.);
    const double z = glm::radians((2306.2181 * t + 1.09468 * t * t + .018203 * t * t * t) / 3600.);
    const double theta = glm::radians((2004.3109 * t - .42665 * t * t - .041833 * t * t * t) / 3600.);
    const double gmst = glm::radians(
        fmod(280.46061837 + 360.98564736629 * days + .000387933 * t * t - t * t * t / 38710000., 360.));
    constexpr glm::dvec3 pole{0, 0, 1};
    auto m = glm::rotate(glm::dmat4(1), z - gmst, pole);
    m = glm::rotate(m, -theta, glm::dvec3(0, 1, 0));
    return glm::rotate(m, zeta, pole);
}
} // namespace orbit
