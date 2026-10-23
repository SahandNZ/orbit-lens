#include "camera/OrbitCamera.hpp"
#include "rendering/Sphere.hpp"
#include <gtest/gtest.h>

TEST(Sphere, ClosedSeamAndOutwardFaces) {
    const orbit::Sphere mesh;
    const auto& v = mesh.vertices;
    const auto& idx = mesh.indices;
    ASSERT_EQ(idx.size(), 6 * mesh.columns * (mesh.rows - 1));
    for (unsigned y = 0; y <= mesh.rows; ++y) {
        const auto left = y * (mesh.columns + 1);
        EXPECT_EQ(v.at(left).position, v.at(left + mesh.columns).position);
        EXPECT_EQ(v.at(left).uv.x, 0);
        EXPECT_EQ(v.at(left + mesh.columns).uv.x, 1);
    }
    for (size_t i = 0; i < idx.size(); i += 3) {
        const auto a = v.at(idx[i]).position;
        const auto b = v.at(idx[i+1]).position;
        const auto c = v.at(idx[i+2]).position;
        ASSERT_GT(glm::dot(a, glm::cross(b-a, c-a)), 0.f);
    }
}

TEST(Camera, ZoomLimitsPolesAndReset) {
    orbit::OrbitCamera camera;
    const auto home = camera.eye();
    camera.drag(1, 100);
    camera.zoom(1000);
    camera.update(2);
    EXPECT_NEAR(glm::length(camera.eye()), 1.1f, 1e-5f);
    EXPECT_TRUE(std::isfinite(glm::determinant(camera.viewProjection(1.5f))));
    camera.zoom(-1000);
    camera.update(2);
    EXPECT_NEAR(glm::length(camera.eye()), 15.f, 1e-5f);
    camera.reset();
    camera.update(2);
    EXPECT_LT(glm::distance(camera.eye(), home), 1e-5f);
}
