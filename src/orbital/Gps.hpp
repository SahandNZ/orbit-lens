#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <istream>
#include <numbers>

namespace orbit {
constexpr double tau = 2 * std::numbers::pi;
constexpr double radius = 6378137.0;
constexpr double weekSeconds = 604800;
struct Satellite {
    int prn, health;
    double e, toa, inclination, rate, a, node, perigee, mean, epoch;
    double motion() const;
    glm::dvec3 point(double gps, double eccentricAnomaly) const;
    glm::dvec3 position(double gps) const;
    glm::dvec3 velocity(double gps) const;
};
double kepler(double mean, double e);
std::vector<Satellite> parseYuma(std::istream& in, int referenceWeek);
} // namespace orbit
