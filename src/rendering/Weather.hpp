#pragma once
#include "weather/Gibs.hpp"
#include <glad/gl.h>

namespace orbit {
struct Weather {
    bool clouds = false, rain = false, refresh = false, failed = false;
    std::array<std::string, 3> dates;
    Gibs source;
    std::array<GLuint, 3> textures{};
    Weather() = default;
    Weather(const Weather&) = delete;
    Weather& operator=(const Weather&) = delete;
    ~Weather();
    void update();
    void bind(GLuint program) const;
};
} // namespace orbit
