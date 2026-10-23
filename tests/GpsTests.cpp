#include "orbital/Gps.hpp"
#include <fstream>
#include <gtest/gtest.h>

using namespace orbit;
TEST(Gps, KeplerAndInput) {
    for (double e : {0., .01, .8, .999})
        for (double m : {0., -.1, 1., 3., 100.}) {
            double E = kepler(m, e);
            EXPECT_NEAR(E - e * sin(E), std::remainder(m, tau), 1e-12);
        }
    EXPECT_THROW(kepler(0, 1), std::domain_error);
    std::istringstream broken("ID: 1");
    EXPECT_THROW(parseYuma(broken, 2450), std::runtime_error);
    std::ifstream file("data/gps.yuma");
    auto fleet = parseYuma(file, 2450);
    ASSERT_EQ(fleet.size(), 32u);
    EXPECT_EQ(fleet.front().epoch, 2450 * weekSeconds + 503808);
    EXPECT_LT(glm::length(fleet.front().velocity(2451 * weekSeconds)), 5000);
}

TEST(Gps, IndependentPreciseOrbits) {
    std::ifstream yuma("data/reference.yuma"), refs("data/igs.txt");
    auto fleet = parseYuma(yuma, 2400);
    int seconds, prn, count = 0, exceptions = 0;
    double x, y, z, sum = 0, worst = 0;
    while (refs >> seconds >> prn >> x >> y >> z) {
        auto it = std::find_if(fleet.begin(), fleet.end(), [&](auto& s) { return s.prn == prn; });
        if (it == fleet.end() || it->health)
            continue;
        double error =
            glm::length(it->position(2400 * weekSeconds + seconds) / 1000. - glm::dvec3(x, y, z));
        // Keep the three anomalous G06 samples in the regression report.
        if (prn == 6) {
            EXPECT_LT(error, 55);
            ++exceptions;
        } else
            EXPECT_LT(error, 5);
        worst = std::max(worst, error);
        sum += error * error;
        ++count;
    }
    ASSERT_EQ(count, 96);
    EXPECT_EQ(exceptions, 3);
    std::cout << count << " samples, RMS km " << sqrt(sum / count) << ", max km " << worst << '\n';
    EXPECT_LT(sqrt(sum / count), 8);
}

#include "simulation/Clock.hpp"
TEST(Clock, ReplaySeekLiveAndPause) {
    orbit::Clock clock(100);
    clock.advance(1, 321);
    EXPECT_EQ(clock.gps, 321);
    clock.toggle();
    clock.advance(4, 325);
    EXPECT_EQ(clock.gps, 321);
    clock.reset();
    clock.toggle();
    clock.advance(2, 400);
    EXPECT_EQ(clock.gps, 220);
    clock.seek(300);
    clock.speed = -60;
    clock.advance(1, 500);
    EXPECT_EQ(clock.gps, 240);
    EXPECT_NEAR(glm::length(sunlight(1450000000)), 1, 1e-5);
}

#include "gnss/Observer.hpp"
TEST(Observer, HorizonCardinalsAndZenith) {
    orbit::Observer site{0, 0, 0, 0};
    EXPECT_DOUBLE_EQ(site.position().x, radius);
    EXPECT_DOUBLE_EQ(site.look({radius, 10, 0}).azimuth, 90);
    EXPECT_DOUBLE_EQ(site.look({radius, 0, 10}).azimuth, 0);
    EXPECT_DOUBLE_EQ(site.look({radius, -10, 0}).azimuth, 270);
    EXPECT_DOUBLE_EQ(site.look({radius, 0, -10}).elevation, 0);
    EXPECT_DOUBLE_EQ(site.look({radius + 10, 0, 0}).elevation, 90);
    EXPECT_LT(site.look({-radius, 0, 0}).elevation, 0);
    site.latitude = 90;
    EXPECT_NEAR(site.position().z, 6356752.314, 0.01);
}

TEST(Gps, ReplayReproducesPositionAcrossWeekBoundary) {
    std::ifstream input("data/gps.yuma");
    const auto fleet = parseYuma(input, 2450);
    const auto& sat = fleet.front();
    orbit::Clock clock(sat.epoch);
    clock.replay();
    clock.seek(2451 * weekSeconds - 30);
    clock.advance(1, 0);
    const auto expected = sat.position(clock.gps);
    clock.reset();
    clock.seek(2451 * weekSeconds + 30);
    EXPECT_EQ(expected, sat.position(clock.gps));
    EXPECT_LT(
        glm::length(sat.position(2451 * weekSeconds + 0.5) - sat.position(2451 * weekSeconds - 0.5)),
        5000);
}

#include "gnss/Footprint.hpp"
TEST(Footprint, NadirConeAndHorizon) {
    glm::dvec3 satellite{4 * radius, 0, 0};
    auto footprint = Footprint::nadir(satellite, glm::radians(12.));
    double a = footprint.halfAngle;
    auto edge = radius * glm::dvec3(cos(a), sin(a), 0);
    EXPECT_NEAR(glm::degrees(acos(glm::dot(glm::normalize(edge - satellite), -footprint.axis))), 6.,
                1e-9);
    EXPECT_NEAR(Footprint::nadir(satellite, tau / 2).halfAngle, acos(.25), 1e-7);
    EXPECT_EQ(Footprint::nadir(satellite, 0).halfAngle, 0);
}

#include "simulation/Sky.hpp"
TEST(Sky, EquatorialAxesAndJ2000GreenwichRotation) {
    using namespace orbit;
    EXPECT_LT(glm::distance(equatorial(6, 0), glm::dvec3(0, 1, 0)), 1e-12);
    const double j2000 = 946728000. - gpsUnixEpoch + gpsMinusUtc;
    auto meridian = equatorial(280.46061837 / 15., 0);
    auto x = skyRotation(j2000) * glm::dvec4(meridian, 0);
    EXPECT_NEAR(x.x, 1., 1e-10);
    EXPECT_NEAR(x.y, 0., 1e-10);
    auto west = skyRotation(j2000 + 86164.09 / 4) * glm::dvec4(meridian, 0);
    EXPECT_NEAR(west.y, -1., 1e-6);
}

TEST(Clock, LiveStaysCentredEvenWhenAlmanacEpochIsInTheFuture) {
    orbit::Clock clock(300000);
    clock.reset();
    clock.speed = -600;
    clock.goLive(100000);
    EXPECT_DOUBLE_EQ(clock.offset(), 0);
    clock.advance(3, 100003);
    EXPECT_DOUBLE_EQ(clock.gps, 100003);
    EXPECT_DOUBLE_EQ(clock.offset(), 0);
    clock.seekOffset(-60);
    EXPECT_DOUBLE_EQ(clock.gps, 99943);
    EXPECT_FALSE(clock.live);
    clock.goLive(100004);
    clock.toggle();
    clock.advance(1, 100005);
    EXPECT_DOUBLE_EQ(clock.gps, 100004);
    clock.reset();
    EXPECT_FALSE(clock.liveOrigin());
    EXPECT_DOUBLE_EQ(clock.gps, 300000);
    EXPECT_DOUBLE_EQ(clock.offset(), 0);
}
