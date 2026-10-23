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

namespace {
struct RunOptions {
    std::string_view argument;
    bool smoke() const { return argument == "--smoke-test"; }
    bool benchmark() const { return argument == "--benchmark"; }
    bool capture() const {
        constexpr std::string_view modes[] = {"--capture",       "--capture-closeup", "--capture-model",
                                              "--capture-scale", "--capture-weather", "--capture-small",
                                              "--capture-live"};
        return std::find(std::begin(modes), std::end(modes), argument) != std::end(modes);
    }
    bool interactive() const { return !smoke() && !benchmark() && !capture(); }
    bool hasFile() const { return interactive() && !argument.empty(); }
};

void prepareWeather(orbit::Weather& weather) {
    weather.clouds = true;
    weather.rain = true;
    weather.update();
    while (weather.source.busy()) {
        glfwWaitEventsTimeout(.1);
        weather.update();
    }
    if (weather.failed)
        throw std::runtime_error("Incomplete NASA weather capture");
}

size_t initialSelection(const std::vector<orbit::Satellite>& fleet, const orbit::OrbitCamera& camera,
                        double gps) {
    const auto axis = glm::normalize(glm::dvec3(camera.eye()));
    auto score = [&](const auto& sat) { return glm::dot(axis, glm::normalize(sat.position(gps))); };
    auto nearest = std::max_element(fleet.begin(), fleet.end(),
                                    [&](const auto& a, const auto& b) { return score(a) < score(b); });
    return size_t(nearest - fleet.begin());
}
} // namespace

int main(int argc, char** argv) try {
    const RunOptions options{argc > 1 ? argv[1] : ""};
    if (argc > 2 || (options.hasFile() && options.argument.starts_with("--")))
        throw std::invalid_argument("Expected a single YUMA path or a supported diagnostic option");
    const bool bench = options.benchmark(), capture = options.capture();
    std::ifstream file(options.hasFile() ? argv[1] : ORBIT_ROOT "/data/gps.yuma");
    const auto fleet = orbit::parseYuma(file, 2450);
    orbit::Constellation scene;
    orbit::Window window(options.interactive());
    if (options.argument == "--capture-small")
        glfwSetWindowSize(window.native(), 960, 650);
    orbit::Overlay overlay(window.native());
    orbit::OrbitCamera camera;
    if (options.argument == "--capture-scale")
        camera.toggleScale();
    if (options.argument == "--capture-closeup") {
        camera.zoom(1000);
        camera.update(2);
    }
    orbit::Earth earth;
    if (options.argument == "--capture-weather")
        prepareWeather(earth.weather);
    orbit::Clock clock(fleet.front().epoch);
    if (options.hasFile()) {
        clock.replay();
    }
    double previous = glfwGetTime();
    int remaining = bench ? 150 : 3;
    std::vector<double> timings;
    if ((capture || bench) && options.argument != "--capture-live") {
        clock.reset();
        clock.seek(clock.epoch - 36000);
        clock.paused = capture;
    }
    scene.selected = initialSelection(fleet, camera, clock.live ? orbit::nowGps() : clock.gps);
    if (options.argument == "--capture-model")
        camera.inspect(true);
    while (!window.closing()) {
        glfwPollEvents();
        const auto size = window.framebufferSize();
        if (size.x <= 0 || size.y <= 0) {
            if (!options.interactive())
                return 1;
            glfwWaitEventsTimeout(0.1);
            continue;
        }
        glViewport(0, 0, size.x, size.y);
        glClearColor(0.024f, 0.043f, 0.078f, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        earth.weather.update();
        overlay.begin(camera, scene, &earth);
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
        earth.draw(camera, size, overlay.atmosphere, orbit::sunlight(clock.gps), footprint, clock.gps);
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
        if (!options.interactive()) {
            if (glGetError() != GL_NO_ERROR)
                return 1;
            if (--remaining == 0)
                return 0;
        }
    }
    return (!options.interactive()) ? 1 : 0;
} catch (const std::exception& error) {
    std::cerr << "OrbitLens: " << error.what() << '\n';
    return 1;
}
