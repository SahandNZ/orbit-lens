#include "Gps.hpp"
#include <cmath>
#include <array>
#include <set>
#include <sstream>
#include <stdexcept>

namespace orbit {
double kepler(double mean, double e) {
    if (!(e >= 0 && e < 1) || !std::isfinite(mean))
        throw std::domain_error("Invalid orbit");
    const double m = std::remainder(mean, tau);
    double E = e < .8 ? m : std::copysign(tau / 2, m);
    for (int i = 0; i < 48; ++i) {
        double step = (E - e * std::sin(E) - m) / (1 - e * std::cos(E));
        E -= step;
        if (std::abs(step) < 1e-13)
            return E;
    }
    throw std::runtime_error("Kepler iteration failed");
}

double Satellite::motion() const {
    return std::sqrt(3.986005e14 / (a * a * a));
}

glm::dvec3 Satellite::point(double gps, double E) const {
    constexpr double rotation = 7.2921151467e-5;
    const double omega = node + (rate - rotation) * (gps - epoch) - rotation * toa;
    const double x = a * (std::cos(E) - e), y = a * std::sqrt(1 - e * e) * std::sin(E);
    const double u = x * std::cos(perigee) - y * std::sin(perigee);
    const double v = x * std::sin(perigee) + y * std::cos(perigee);
    return {u * std::cos(omega) - v * std::cos(inclination) * std::sin(omega),
            u * std::sin(omega) + v * std::cos(inclination) * std::cos(omega),
            v * std::sin(inclination)};
}

glm::dvec3 Satellite::position(double gps) const {
    return point(gps, kepler(mean + motion() * (gps - epoch), e));
}

glm::dvec3 Satellite::velocity(double gps) const {
    return position(gps + .5) - position(gps - .5);
}

std::vector<Satellite> parseYuma(std::istream& in, int referenceWeek) {
    constexpr std::array keys{"ID",
                              "Health",
                              "Eccentricity",
                              "Time of Applicability",
                              "Orbital Inclination",
                              "Rate of Right Ascen",
                              "SQRT(A)",
                              "Right Ascen at Week",
                              "Argument of Perigee",
                              "Mean Anom",
                              "Af0",
                              "Af1",
                              "week"};
    std::array<double, keys.size()> f{};
    std::vector<Satellite> result;
    std::set<int> seen;
    size_t index = 0;
    for (std::string line; std::getline(in, line);) {
        auto start = line.find_first_not_of(" \t\r");
        if (start == line.npos || line[start] == '*')
            continue;
        auto colon = line.find(':');
        if (colon == line.npos || !line.substr(start, colon - start).starts_with(keys[index]))
            throw std::runtime_error("Expected YUMA field " + std::string(keys[index]));
        std::istringstream value(line.substr(colon + 1));
        char extra;
        if (!(value >> f[index]) || value >> extra || !std::isfinite(f[index]))
            throw std::runtime_error("Invalid YUMA value");
        if (++index != keys.size())
            continue;
        index = 0;
        if (f[0] < 1 || f[0] > 32 || f[1] < 0 || f[1] > 255 || f[2] < 0 || f[2] >= 1 || f[3] < 0 ||
            f[3] >= weekSeconds || f[6] < 5000 || f[6] > 5300 || f[12] < 0 || f[12] > 9999 ||
            f[0] != std::floor(f[0]) || f[1] != std::floor(f[1]) || f[12] != std::floor(f[12]) ||
            !seen.insert(int(f[0])).second)
            throw std::runtime_error("Invalid GPS record or duplicate PRN");
        double week = f[12];
        if (week < 1024)
            week += 1024 * std::round((referenceWeek - week) / 1024);
        result.push_back({int(f[0]), int(f[1]), f[2], f[3], f[4], f[5], f[6] * f[6], f[7], f[8], f[9],
                          week * weekSeconds + f[3]});
    }
    if (index || result.empty())
        throw std::runtime_error("Missing or incomplete YUMA file");
    return result;
}
} // namespace orbit
