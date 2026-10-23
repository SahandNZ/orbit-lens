#pragma once
#include <array>
#include <atomic>
#include <future>
#include <vector>
#include <string>
#include <chrono>
#include <optional>

namespace orbit {
struct Raster {
    std::string date;
    int width{}, height{};
    std::vector<unsigned char> pixels;
};
struct Observations {
    Raster today, previous, precipitation;
};
class Gibs {
    std::atomic<bool> stop_{false};
    std::future<Observations> job_;
    std::chrono::steady_clock::time_point next_{};

  public:
    Gibs();
    ~Gibs();
    bool busy() const { return job_.valid(); }
    std::optional<Observations> poll(bool enabled, bool refresh);
};
} // namespace orbit
