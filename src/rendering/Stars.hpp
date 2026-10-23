#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
namespace orbit {
class Stars {
    GLuint vao{}, buffer{};
    GLsizei count{};

  public:
    Stars();
    Stars(const Stars&) = delete;
    Stars& operator=(const Stars&) = delete;
    ~Stars();
    void draw(GLuint program, const glm::mat4& vp, double gps) const;
};
} // namespace orbit
