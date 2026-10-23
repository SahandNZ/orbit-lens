#pragma once
#include <chrono>
#include <cmath>
#include <glm/glm.hpp>

namespace orbit {
constexpr double gpsUnixEpoch = 315964800;
constexpr double gpsMinusUtc = 18; // Modern GPS dates, since January 2017.
inline double nowGps() {
    using namespace std::chrono;
    return duration<double>(system_clock::now().time_since_epoch()).count() - gpsUnixEpoch + gpsMinusUtc;
}
struct Clock {
    const double epoch;
    double gps, speed = 1;

  private:
    double origin_;
    bool anchoredToLive_ = true;

  public:
    bool live = true, paused = false;
    explicit Clock(double start) : epoch(start), gps(start), origin_(start) {}
    void goLive(double now) {
        live = true;
        paused = false;
        speed = 1;
        anchoredToLive_ = true;
        origin_ = gps = now;
    }
    // Keep the last live origin fixed during scrubbing or pause.
    double offset() const { return gps - origin_; }
    bool liveOrigin() const { return anchoredToLive_; }
    void seekOffset(double seconds) { seek(origin_ + seconds); }
    void advance(double elapsed, double now) {
        if (live)
            origin_ = gps = now;
        else if (!paused)
            gps += elapsed * speed;
    }
    void seek(double when) {
        live = false;
        gps = when;
    }
    void reset() {
        origin_ = epoch;
        anchoredToLive_ = false;
        seek(epoch);
        paused = true;
        speed = 60;
    }
    void replay() {
        reset();
        paused = false;
    }
    void toggle() {
        live = false;
        paused = !paused;
    }
};

// Low-precision solar longitude, obliquity and Greenwich sidereal angle.
inline glm::vec3 sunlight(double gps) {
    const double days = (gps + gpsUnixEpoch - gpsMinusUtc - 946728000.) / 86400.;
    const double g = glm::radians(357.529 + 0.98560028 * days);
    const double l = glm::radians(280.459 + 0.98564736 * days + 1.915 * sin(g) + .020 * sin(2 * g));
    const double tilt = glm::radians(23.439 - .00000036 * days);
    const double theta = glm::radians(280.46061837 + 360.98564736629 * days);
    const double x = cos(l), y = sin(l) * cos(tilt);
    return {x * cos(theta) + y * sin(theta), y * cos(theta) - x * sin(theta), sin(l) * sin(tilt)};
}
} // namespace orbit
