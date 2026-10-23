#include "rendering/Earth.hpp"
#include <fstream>
#include <vector>
#include "rendering/Window.hpp"
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <gtest/gtest.h>
#include <array>

TEST(Window, CreatesCoreContextAndRendersToBackBuffer) {
    orbit::Window window(false);
    ASSERT_EQ(glfwGetCurrentContext(), window.native());
    EXPECT_TRUE(GLAD_GL_VERSION_4_1);
    GLint profile{};
    glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
    EXPECT_NE(profile & GL_CONTEXT_CORE_PROFILE_BIT, 0);
    const auto size = window.framebufferSize();
    ASSERT_GT(size.x, 0);
    ASSERT_GT(size.y, 0);
    glClearColor(0.25f, 0.5f, 0.75f, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    std::array<GLubyte, 4> pixel{};
    glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
    EXPECT_NEAR(pixel[0], 64, 1);
    EXPECT_NEAR(pixel[1], 128, 1);
    EXPECT_NEAR(pixel[2], 191, 1);
    EXPECT_FALSE(window.closing());
    glfwSetWindowShouldClose(window.native(), GLFW_TRUE);
    EXPECT_TRUE(window.closing());
}

TEST(Earth, TexturedGlobeAgainstDarkSky) {
    orbit::Window window(false);
    orbit::Earth earth;
    orbit::OrbitCamera camera;
    camera.zoom(5.9f);
    camera.update(2);
    constexpr int w = 800, h = 500;
    glViewport(0, 0, w, h);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    earth.draw(camera, {w, h}, true);
    std::vector<unsigned char> pixels(w * h * 3);
    glReadPixels(0, 0, w, h, GL_BGR, GL_UNSIGNED_BYTE, pixels.data());
    ASSERT_EQ(glGetError(), GL_NO_ERROR);
    double center{}, sky{};
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const auto green = pixels[(y * w + x) * 3 + 1];
            if (x < 100)
                sky += green;
            if (x >= 350 && x < 450 && y >= 200 && y < 300)
                center += green;
        }
    }
    EXPECT_LT(sky / (100 * h), 10);
    EXPECT_GT(center / 10000, 25);
    std::array<unsigned char, 18> header{0, 0, 2, 0,       0,       0,       0,       0,  0,
                                         0, 0, 0, w % 256, w / 256, h % 256, h / 256, 24, 0};
    std::ofstream frame("preview.tga", std::ios::binary);
    frame.write(reinterpret_cast<const char*>(header.data()), header.size());
    frame.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
}

#include "rendering/Constellation.hpp"
#include "ui/Overlay.hpp"
TEST(Constellation, PicksFrontMarkerAndRejectsOccludedMarker) {
    orbit::Window window(false);
    orbit::Overlay overlay(window.native());
    orbit::OrbitCamera camera;
    orbit::Constellation scene;
    std::ifstream input(ORBIT_ROOT "/data/gps.yuma");
    const auto fleet = orbit::parseYuma(input, 2450);
    const auto time = fleet.front().epoch;
    for (int direction : {-1, 1}) {
        camera.follow(fleet[3].position(time) * double(direction));
        overlay.begin(camera, scene);
        auto& io = ImGui::GetIO();
        io.WantCaptureMouse = false;
        io.MousePos = {io.DisplaySize.x / 2, io.DisplaySize.y / 2};
        io.MouseClicked[0] = true;
        io.MouseDown[0] = true;
        io.MouseDownDuration[0] = 0;
        scene.draw(camera, fleet, time);
        overlay.finish();
        if (direction < 0)
            EXPECT_NE(scene.selected, 3u);
        else
            EXPECT_EQ(scene.selected, 3u);
    }
}

TEST(Earth, ConeWidensTowardsTheFootprintAndSwitchesOff) {
    orbit::Window window(false);
    orbit::Earth earth;
    orbit::OrbitCamera camera;
    const glm::dvec3 satellite{4.16 * orbit::radius, 0, 0};
    camera.inspect(true);
    camera.follow(satellite);
    const auto footprint = orbit::Footprint::nadir(satellite, glm::radians(12.));
    const glm::ivec2 size{800, 500};
    glViewport(0, 0, size.x, size.y);
    auto clip = camera.viewProjection(1.6f) * glm::vec4(footprint.axis, 1);
    auto hit = (glm::vec2(clip) / clip.w + 1.f) * glm::vec2(size) * .5f;
    auto middle = glm::mix(glm::vec2(size) * .5f, hit, .5f);
    auto side = glm::normalize(glm::vec2(hit.y - size.y * .5f, size.x * .5f - hit.x));
    auto sample = [&](orbit::Footprint sensor, glm::vec2 point) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        earth.draw(camera, size, false, {-1, 0, 0}, sensor);
        std::array<GLubyte, 4> pixel{};
        glReadPixels(int(point.x), int(point.y), 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
        EXPECT_EQ(glGetError(), GL_NO_ERROR);
        return pixel;
    };
    auto offAxis = middle + side * 20.f;
    auto lit = sample(footprint, offAxis);
    auto dark = sample({}, offAxis);
    EXPECT_GT(int(lit[0]), int(dark[0]) + 25);
    EXPECT_LT(sample(footprint, middle)[0], 220);
    EXPECT_EQ(sample(footprint, middle + side * 60.f), sample({}, middle + side * 60.f));
    EXPECT_EQ(sample(orbit::Footprint::nadir(satellite, glm::radians(3.)), offAxis), dark);
}

TEST(Constellation, SelectsVisiblePathOnReleaseButIgnoresDragAndHiddenPaths) {
    orbit::Window window(false);
    orbit::Overlay overlay(window.native());
    orbit::OrbitCamera camera;
    orbit::Constellation scene;
    std::ifstream input(ORBIT_ROOT "/data/gps.yuma");
    auto fleet = orbit::parseYuma(input, 2450);
    fleet.resize(2);
    const double time = fleet[1].epoch;
    camera.follow(fleet[1].point(time, fleet[1].mean + orbit::tau / 4));
    auto click = [&](float drag) {
        for (bool press : {true, false}) {
            overlay.begin(camera, scene);
            auto& io = ImGui::GetIO();
            io.MousePos = {io.DisplaySize.x / 2, io.DisplaySize.y / 2};
            io.WantCaptureMouse = false;
            io.MouseDown[0] = press;
            io.MouseDownDuration[0] = press ? 0.f : -1.f;
            io.MouseReleased[0] = !press;
            io.MouseDragMaxDistanceSqr[0] = drag * drag;
            scene.draw(camera, fleet, time);
            overlay.finish();
        }
    };
    scene.paths = false;
    click(0);
    EXPECT_EQ(scene.selected, 0u);
    scene.paths = true;
    click(25);
    EXPECT_EQ(scene.selected, 0u);
    click(0);
    EXPECT_EQ(scene.selected, 1u);
}

TEST(Toolbar, SelectCloudsThenClearWithoutChangingCamera) {
    orbit::Window window(false);
    orbit::Overlay overlay(window.native());
    orbit::OrbitCamera camera;
    orbit::Constellation scene;
    orbit::Earth earth;
    auto start = camera.eye();
    auto frame = [&](float x, float y, bool down) {
        auto& io = ImGui::GetIO();
        io.AddMousePosEvent(x, y);
        io.AddMouseButtonEvent(0, down);
        overlay.begin(camera, scene, &earth);
        overlay.finish();
    };
    auto click = [&](float x, float y) {
        frame(x, y, false);
        frame(x, y, true);
        frame(x, y, false);
        frame(x, y, false);
    };
    click(300, 30);
    click(450, 122);
    EXPECT_TRUE(earth.weather.clouds);
    click(305, 122);
    EXPECT_FALSE(earth.weather.clouds);
    EXPECT_EQ(start, camera.eye());
}

#include "simulation/Clock.hpp"
TEST(Timeline, ResumeLiveFromReplayAndPause) {
    orbit::Window window(false);
    orbit::Overlay overlay(window.native());
    orbit::OrbitCamera camera;
    orbit::Constellation scene;
    orbit::Clock clock(orbit::nowGps() + 2 * 86400);
    auto frame = [&](float x, bool down) {
        auto& io = ImGui::GetIO();
        io.AddMousePosEvent(x, 688);
        io.AddMouseButtonEvent(0, down);
        overlay.begin(camera, scene);
        clock.advance(1. / 60, orbit::nowGps());
        overlay.timeline(clock);
        overlay.finish();
    };
    auto click = [&](float x) {
        frame(x, false);
        frame(x, true);
        frame(x, false);
        frame(x, false);
    };
    click(155);
    ASSERT_FALSE(clock.live);
    EXPECT_EQ(clock.speed, 60);
    click(58);
    EXPECT_TRUE(clock.live);
    EXPECT_DOUBLE_EQ(clock.offset(), 0);
    EXPECT_FALSE(clock.paused);
    EXPECT_NEAR(clock.gps, orbit::nowGps(), 1);
    EXPECT_EQ(clock.speed, 1);
    click(268);
    EXPECT_TRUE(clock.paused);
    click(268);
    EXPECT_FALSE(clock.paused);
    EXPECT_EQ(clock.speed, 1);
    clock.speed = -600;
    clock.paused = true;
    click(58);
    EXPECT_TRUE(clock.live);
    EXPECT_DOUBLE_EQ(clock.offset(), 0);
    EXPECT_FALSE(clock.paused);
    EXPECT_EQ(clock.speed, 1);
}
