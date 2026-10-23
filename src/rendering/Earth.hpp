#pragma once
#include "camera/OrbitCamera.hpp"
#include <glad/gl.h>

namespace orbit {
class Earth {
    struct Resources {
        GLuint vao{}, vertices{}, indices{}, texture{}, program{};
        ~Resources();
    } gpu_;
    GLsizei count_{};

public:
    Earth();
    Earth(const Earth&) = delete;
    Earth& operator=(const Earth&) = delete;
    void draw(const OrbitCamera& camera, glm::ivec2 size, bool atmosphere) const;
};
}
