#include "Spacecraft.hpp"
#include "Earth.hpp"
#include "Sphere.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <stb_image.h>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>

namespace orbit {
namespace {
void attachShader(GLuint program, GLenum type, const char* path) {
    std::ifstream input(path);
    if (!input)
        throw std::runtime_error(std::string("Cannot read ") + path);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    const auto source = buffer.str();
    const auto* code = source.c_str();
    const GLuint shader = glCreateShader(type);
    glAttachShader(program, shader);
    glDeleteShader(shader); // The attached shader lives until the program is deleted.
    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);
    GLint ok{};
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        throw std::runtime_error(std::string(path) + ": " + log);
    }
}
} // namespace

Earth::Resources::~Resources() {
    glDeleteVertexArrays(1, &model);
    glDeleteBuffers(1, &parts);
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vertices);
    glDeleteBuffers(1, &indices);
    glDeleteTextures(1, &texture);
    glDeleteProgram(program);
}

Earth::Earth() {
    gpu_.program = glCreateProgram();
    attachShader(gpu_.program, GL_VERTEX_SHADER, ORBIT_ROOT "/shaders/earth.vert");
    attachShader(gpu_.program, GL_FRAGMENT_SHADER, ORBIT_ROOT "/shaders/earth.frag");
    glLinkProgram(gpu_.program);
    GLint ok{};
    glGetProgramiv(gpu_.program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048]{};
        glGetProgramInfoLog(gpu_.program, sizeof(log), nullptr, log);
        throw std::runtime_error(log);
    }

    const Sphere mesh;
    count_ = static_cast<GLsizei>(mesh.indices.size());
    glGenVertexArrays(1, &gpu_.vao);
    glBindVertexArray(gpu_.vao);
    glGenBuffers(1, &gpu_.vertices);
    glBindBuffer(GL_ARRAY_BUFFER, gpu_.vertices);
    glBufferData(GL_ARRAY_BUFFER, mesh.vertices.size() * sizeof(Vertex), mesh.vertices.data(),
                 GL_STATIC_DRAW);
    glGenBuffers(1, &gpu_.indices);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gpu_.indices);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, count_ * sizeof(unsigned), mesh.indices.data(),
                 GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, uv)));
    glBindVertexArray(0);

    const auto parts = spacecraft();
    modelCount_ = static_cast<GLsizei>(parts.size());
    glGenVertexArrays(1, &gpu_.model);
    glBindVertexArray(gpu_.model);
    glGenBuffers(1, &gpu_.parts);
    glBindBuffer(GL_ARRAY_BUFFER, gpu_.parts);
    glBufferData(GL_ARRAY_BUFFER, parts.size() * sizeof(PartVertex), parts.data(), GL_STATIC_DRAW);
    auto attribute = [](GLuint index, size_t offset) {
        glEnableVertexAttribArray(index);
        glVertexAttribPointer(index, 3, GL_FLOAT, GL_FALSE, sizeof(PartVertex),
                              reinterpret_cast<void*>(offset));
    };
    attribute(0, offsetof(PartVertex, point));
    attribute(2, offsetof(PartVertex, normal));
    attribute(3, offsetof(PartVertex, color));
    glBindVertexArray(0);
    int width{}, height{}, channels{};
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        stbi_load(ORBIT_ROOT "/assets/earth.jpg", &width, &height, &channels, 4), stbi_image_free);
    if (!pixels)
        throw std::runtime_error("Cannot decode assets/earth.jpg");
    glGenTextures(1, &gpu_.texture);
    glBindTexture(GL_TEXTURE_2D, gpu_.texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 pixels.get());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
}

void Earth::draw(const OrbitCamera& camera, glm::ivec2 size, bool atmosphere, glm::vec3 sun,
                 Footprint footprint, double gps) const {
    const auto vp = camera.viewProjection(float(size.x) / size.y);
    const auto uniform = [this](const char* name) { return glGetUniformLocation(gpu_.program, name); };
    glUseProgram(gpu_.program);
    glBindVertexArray(gpu_.vao);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gpu_.texture);
    weather.bind(gpu_.program);
    glUniform1i(uniform("spacecraft"), false);
    glUniform1i(uniform("surfaceMap"), 0);
    glUniformMatrix4fv(uniform("viewProjection"), 1, GL_FALSE, glm::value_ptr(vp));
    glUniformMatrix4fv(uniform("inverseVP"), 1, GL_FALSE, glm::value_ptr(glm::inverse(vp)));
    glUniform3fv(uniform("eye"), 1, glm::value_ptr(camera.eye()));
    glUniform3fv(uniform("sun"), 1, glm::value_ptr(sun));
    glUniform4f(uniform("footprint"), footprint.axis.x, footprint.axis.y, footprint.axis.z,
                footprint.halfAngle > 0 ? float(std::cos(footprint.halfAngle)) : 2.f);
    glUniform1i(uniform("cone"), false);
    glUniform2f(uniform("resolution"), size.x, size.y);
    glUniform1i(uniform("atmosphere"), atmosphere);
    glDisable(GL_DEPTH_TEST);
    glUniform1i(uniform("sky"), true);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    if (showStars)
        stars.draw(gpu_.program, vp, gps);
    glBindVertexArray(gpu_.vao);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glUniform1i(uniform("sky"), false);
    glDrawElements(GL_TRIANGLES, count_, GL_UNSIGNED_INT, nullptr);
    if (camera.detail()) {
        const auto modelVP = camera.modelViewProjection(float(size.x) / size.y);
        if (footprint.halfAngle > 0) {
            // Project the local aperture into the same clip space as the Earth rim.
            auto aperture = modelVP * glm::vec4(-1.17f, 0, 0, 1);
            aperture /= aperture.w;
            aperture.z = 0.f;
            constexpr int segments = 192;
            glUniform4fv(uniform("emitter"), 1, glm::value_ptr(aperture));
            glUniform1f(uniform("segments"), segments);
            glUniform1i(uniform("cone"), true);
            glDisable(GL_CULL_FACE);
            glDepthMask(GL_FALSE);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDrawArrays(GL_TRIANGLE_FAN, 0, segments + 2);
            glDisable(GL_BLEND);
            glDepthMask(GL_TRUE);
            glEnable(GL_CULL_FACE);
            glUniform1i(uniform("cone"), false);
        }
        // Separate local depth pass avoids subtracting nearly equal ECEF coordinates.
        glClear(GL_DEPTH_BUFFER_BIT);
        glBindVertexArray(gpu_.model);
        glUniform1i(uniform("spacecraft"), true);
        glUniformMatrix4fv(uniform("viewProjection"), 1, GL_FALSE, glm::value_ptr(modelVP));
        glDrawArrays(GL_TRIANGLES, 0, modelCount_);
    }
    glDisable(GL_CULL_FACE);
    glBindVertexArray(0);
    glUseProgram(0);
}
} // namespace orbit
