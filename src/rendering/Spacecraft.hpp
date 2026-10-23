#pragma once
#include <glm/glm.hpp>
#include <vector>

namespace orbit {
struct PartVertex {
    glm::vec3 point, normal, color;
};

// Illustrative GPS bus in metres. Local X points away from Earth.
inline std::vector<PartVertex> spacecraft() {
    using V = glm::vec3;
    std::vector<PartVertex> mesh;
    auto box = [&](V center, V size, V color) {
        const glm::mat3 axes(1);
        for (int i = 0; i < 3; ++i)
            for (float sign : {-1.f, 1.f}) {
                V normal = axes[i] * sign;
                V c = center + normal * size * .5f;
                V u = axes[(i + 1) % 3] * size * .5f, v = axes[(i + 2) % 3] * size * .5f * sign;
                for (auto p : {c - u - v, c + u - v, c + u + v, c - u - v, c + u + v, c - u + v})
                    mesh.push_back({p, normal, color});
            }
    };
    const V metal{.7, .77, .84}, gold{.95, .62, .23}, dark{.13, .17, .22};
    box({0, 0, 0}, {1.8, 2, 2.3}, gold);
    box({0, 0, 0}, {.42, 3.5, .36}, metal);
    for (float side : {-1.f, 1.f}) {
        box({side * .94f, 0, 0}, {.12, 2.08, 2.36}, metal);
        box({side * 1.03f, 0, 0}, {.07, 1.77, 2.05}, dark);
        for (int j = 0; j < 4; ++j)
            for (int k = 0; k < 4; ++k)
                box({side * 1.10f, (j - 1.5f) * .4f, (k - 1.5f) * .46f}, {.13, .34, .38},
                    side > 0 ? gold : metal);
        for (float z : {-1.16f, 1.16f})
            box({0, side * .94f, z}, {2, .12, .12}, metal);
        for (int segment = 0; segment < 3; ++segment) {
            float y = side * (2.37f + 1.57f * segment);
            box({0, y, 0}, {.09, 1.54, 2.12}, metal);
            for (int j = 0; j < 6; ++j)
                for (int k = 0; k < 8; ++k) {
                    V cell = (j + k) % 2 ? V{.11, .25, .51} : V{.09, .21, .46};
                    box({0, y + (j - 2.5f) * .25f, (k - 3.5f) * .255f}, {.11, .235, .24}, cell);
                }
        }
        box({.36, side * .72f, 1.47}, {.06, .06, .64}, metal);
        box({.36, side * .72f, 1.82}, {.22, .22, .09}, gold);
    }
    return mesh;
}
} // namespace orbit
