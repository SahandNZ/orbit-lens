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
        const auto b = v.at(idx[i + 1]).position;
        const auto c = v.at(idx[i + 2]).position;
        ASSERT_GT(glm::dot(a, glm::cross(b - a, c - a)), 0.f);
    }
}

TEST(Camera, ZoomLimitsPolesAndReset) {
    orbit::OrbitCamera camera;
    const auto home = camera.eye();
    camera.drag(1, 100);
    camera.zoom(1000);
    camera.update(2);
    EXPECT_NEAR(glm::length(camera.eye()), 2.3f, 1e-5f);
    const auto closest = camera.eye();
    camera.zoom(1000);
    camera.update(2);
    EXPECT_LT(glm::distance(camera.eye(), closest), 1e-5f);
    EXPECT_TRUE(std::isfinite(glm::determinant(camera.viewProjection(1.5f))));
    camera.zoom(-1000);
    camera.update(2);
    EXPECT_NEAR(glm::length(camera.eye()), 30.f, 1e-5f);
    camera.reset();
    camera.update(2);
    EXPECT_LT(glm::distance(camera.eye(), home), 1e-5f);
}

TEST(Camera, TracksSatelliteAcrossLongitudeWrap) {
    orbit::OrbitCamera camera;
    camera.zoom(1000);
    camera.update(2);
    for (auto position : {glm::dvec3(-4, .01, .5), glm::dvec3(-4, -.01, .5)}) {
        camera.follow(position);
        auto clip = camera.viewProjection(1.5f) * glm::vec4(position * camera.orbitScale(), 1);
        ASSERT_GT(clip.w, 0);
        EXPECT_NEAR(clip.x / clip.w, 0, 1e-5);
        EXPECT_NEAR(clip.y / clip.w, 0, 1e-5);
    }
}

TEST(Camera, IndependentResetsPreserveOtherAxis) {
    orbit::OrbitCamera camera;
    const auto home = camera.eye();
    camera.drag(6.5f, -.2f);
    camera.zoom(4);
    camera.update(2);
    const auto distance = glm::length(camera.eye());
    camera.resetRotation();
    camera.update(2);
    EXPECT_NEAR(glm::length(camera.eye()), distance, 1e-5f);
    EXPECT_LT(glm::distance(glm::normalize(camera.eye()), glm::normalize(home)), 1e-5f);
    camera.drag(.5f, .2f);
    camera.update(2);
    const auto direction = glm::normalize(camera.eye());
    camera.resetZoom();
    camera.update(2);
    EXPECT_NEAR(glm::length(camera.eye()), glm::length(home), 1e-5f);
    EXPECT_LT(glm::distance(glm::normalize(camera.eye()), direction), 1e-5f);
}

TEST(Camera, TrueScaleAndSpacecraftInspection) {
    orbit::OrbitCamera camera;
    EXPECT_DOUBLE_EQ(camera.orbitScale(), .38);
    camera.toggleScale();
    EXPECT_DOUBLE_EQ(camera.orbitScale(), 1.);
    glm::dvec3 position(26600000, 0, 0);
    camera.inspect(true);
    camera.follow(position);
    EXPECT_NEAR(glm::length(camera.eye()), glm::length(position) / 6378137., 1e-5);
    camera.zoom(1000);
    camera.drag(.1f, .1f);
    camera.update(2);
    auto clip = camera.modelViewProjection(1.5f) * glm::vec4(0, 0, 0, 1);
    EXPECT_NEAR(clip.w, 6.f, 1e-4f);
    camera.reset();
    EXPECT_FALSE(camera.detail());
    EXPECT_TRUE(camera.trueScale());
}
