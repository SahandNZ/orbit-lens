#include "rendering/Diagnostics.hpp"
#include "simulation/Clock.hpp"
#include "rendering/Constellation.hpp"
#include <fstream>
#include <chrono>
#include "rendering/Earth.hpp"
#include "rendering/Window.hpp"
#include "ui/Overlay.hpp"
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) try {
    const bool smoke = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
    const bool bench = argc == 2 && std::string_view(argv[1]) == "--benchmark";
    const bool closeup = argc == 2 && std::string_view(argv[1]) == "--capture-closeup";
    const bool model = argc == 2 && std::string_view(argv[1]) == "--capture-model";
    const bool actual = argc == 2 && std::string_view(argv[1]) == "--capture-scale";
    const bool capture =
        actual || model || closeup || (argc == 2 && std::string_view(argv[1]) == "--capture");
    std::ifstream file(argc > 1 && !smoke && !bench && !capture ? argv[1] : ORBIT_ROOT "/data/gps.yuma");
    const auto fleet = orbit::parseYuma(file, 2450);
    orbit::Constellation scene;
    if (!smoke && !bench && !capture && argc > 1) {
        std::cout << "Loaded " << argv[1] << "\n";
    }
    orbit::Window window(!smoke && !bench && !capture);
    orbit::Overlay overlay(window.native());
    orbit::OrbitCamera camera;
    if (actual)
        camera.toggleScale();
    if (closeup) {
        camera.zoom(1000);
        camera.update(2);
    }
    orbit::Earth earth;
    orbit::Clock clock(fleet.front().epoch);
    if (argc > 1 && !smoke && !bench && !capture) {
        clock.reset();
        clock.paused = false;
    }
    double previous = glfwGetTime();
    int remaining = bench ? 150 : 3;
    std::vector<double> timings;
    if (capture || bench) {
        clock.reset();
        clock.seek(clock.epoch - 36000);
        clock.paused = capture;
    }
    // Start with a footprint on the visible hemisphere.
    const double initial = clock.live ? orbit::nowGps() : clock.gps;
    const auto axis = glm::normalize(glm::dvec3(camera.eye()));
    double best = -2;
    for (size_t i = 0; i < fleet.size(); ++i) {
        const auto score = glm::dot(axis, glm::normalize(fleet[i].position(initial)));
        if (score > best) {
            scene.selected = i;
            best = score;
        }
    }
    if (model)
        camera.inspect(true);
    while (!window.closing()) {
        glfwPollEvents();
        const auto size = window.framebufferSize();
        if (size.x <= 0 || size.y <= 0) {
            if (smoke || bench || capture)
                return 1;
            glfwWaitEventsTimeout(0.1);
            continue;
        }
        glViewport(0, 0, size.x, size.y);
        glClearColor(0.024f, 0.043f, 0.078f, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        overlay.begin(camera, scene);
        double now = glfwGetTime();
        clock.advance(now - previous, orbit::nowGps());
        previous = now;
        overlay.timeline(clock);
        overlay.panels(scene, camera, fleet, clock.gps);
        scene.draw(camera, fleet, clock.gps);
        const auto footprint =
            scene.showFootprint ? orbit::Footprint::nadir(fleet.at(scene.selected).position(clock.gps),
                                                          glm::radians(double(scene.fovDegrees)))
                                : orbit::Footprint{};
        earth.draw(camera, size, overlay.atmosphere, orbit::sunlight(clock.gps), footprint);
        overlay.finish();
        if (capture && remaining == 1)
            orbit::capture(size);
        window.present();
        if (bench) {
            glFinish();
            if (remaining <= 120)
                timings.push_back((glfwGetTime() - now) * 1000);
            if (remaining == 1) {
                std::sort(timings.begin(), timings.end());
                std::cout << size.x << "x" << size.y << " median " << timings[60] << " ms p95 "
                          << timings[113] << " ms\n";
            }
        }
        if (smoke || bench || capture) {
            if (glGetError() != GL_NO_ERROR)
                return 1;
            if (--remaining == 0)
                return 0;
        }
    }
    return (smoke || bench || capture) ? 1 : 0;
} catch (const std::exception& error) {
    std::cerr << "OrbitLens: " << error.what() << '\n';
    return 1;
}
