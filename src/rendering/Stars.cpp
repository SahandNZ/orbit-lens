#include "Stars.hpp"
#include "simulation/Sky.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <vector>
#include <stdexcept>
namespace orbit {
Stars::Stars() {
    struct Star {
        glm::vec3 direction;
        glm::vec2 photometry;
    };
    std::ifstream file(ORBIT_ROOT "/data/stars.txt");
    std::vector<Star> data;
    double ra, dec;
    float magnitude, index;
    while (file >> ra >> dec >> magnitude >> index)
        data.push_back({glm::vec3(equatorial(ra, dec)), {magnitude, index}});
    if (data.empty())
        throw std::runtime_error("Missing HYG star catalogue");
    count = static_cast<GLsizei>(data.size());
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(Star), data.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Star), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Star),
                          reinterpret_cast<void*>(offsetof(Star, photometry)));
    glBindVertexArray(0);
}
Stars::~Stars() {
    glDeleteBuffers(1, &buffer);
    glDeleteVertexArrays(1, &vao);
}
void Stars::draw(GLuint program, const glm::mat4& vp, double gps) const {
    const auto matrix = vp * glm::mat4(skyRotation(gps));
    glUniformMatrix4fv(glGetUniformLocation(program, "skyMatrix"), 1, GL_FALSE, glm::value_ptr(matrix));
    auto mode = glGetUniformLocation(program, "stars");
    glUniform1i(mode, true);
    glBindVertexArray(vao);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glDrawArrays(GL_POINTS, 0, count);
    glDisable(GL_BLEND);
    glDisable(GL_PROGRAM_POINT_SIZE);
    glUniform1i(mode, false);
}
} // namespace orbit
