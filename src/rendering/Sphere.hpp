#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <vector>
#include <cmath>

namespace orbit {
struct Vertex {
    glm::vec3 position;
    glm::vec2 uv;
};

struct Sphere {
    static constexpr unsigned columns = 256, rows = 128;
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;

    Sphere() {
        vertices.reserve((columns + 1) * (rows + 1));
        indices.reserve(columns * (rows - 1) * 6);
        for (unsigned y = 0; y <= rows; ++y) {
            const float v = float(y) / rows;
            const float lat = (0.5f - v) * glm::pi<float>();
            const float r = y == 0 || y == rows ? 0.f : std::cos(lat);
            for (unsigned x = 0; x <= columns; ++x) {
                const float u = float(x) / columns;
                // Duplicate the antimeridian position with distinct texture coordinates.
                const float lon = ((x == columns ? 0.f : u) - 0.5f) * glm::two_pi<float>();
                vertices.push_back({{r * std::cos(lon), r * std::sin(lon), std::sin(lat)}, {u, v}});
                if (y == rows || x == columns) continue;
                const unsigned a = y * (columns + 1) + x, b = a + columns + 1;
                if (y > 0) indices.insert(indices.end(), {a, b, a + 1});
                if (y + 1 < rows) indices.insert(indices.end(), {a + 1, b, b + 1});
            }
        }
    }
};
}
