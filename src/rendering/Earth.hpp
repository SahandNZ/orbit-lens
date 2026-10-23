#pragma once
#include "gnss/Footprint.hpp"
#include "camera/OrbitCamera.hpp"
#include <glad/gl.h>

namespace orbit {
class Earth {
    struct Resources {
        GLuint model{}, parts{}, vao{}, vertices{}, indices{}, texture{}, program{};
        ~Resources();
    } gpu_;
    GLsizei modelCount_{}, count_{};

  public:
    Earth();
    Earth(const Earth&) = delete;
    Earth& operator=(const Earth&) = delete;
    void draw(const OrbitCamera& camera, glm::ivec2 size, bool atmosphere,
              glm::vec3 sun = {0.9759f, -0.19518f, 0.09759f}, Footprint footprint = {}) const;
};
} // namespace orbit
