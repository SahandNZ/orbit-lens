#include <algorithm>
#include "Gibs.hpp"
#include <curl/curl.h>
#include <stb_image.h>
#include <memory>
#include <ctime>
#include <iostream>

namespace orbit {
namespace {
constexpr auto service =
    "https://gibs.earthdata.nasa.gov/wms/epsg4326/best/wms.cgi?SERVICE=WMS&VERSION=1.3.0&";
constexpr auto clouds = "VIIRS_NOAA20_CorrectedReflectance_TrueColor";
constexpr auto rain = "IMERG_Precipitation_Rate_30min";

size_t append(char* buffer, size_t size, size_t count, void* output) {
    auto& data = *static_cast<std::string*>(output);
    auto bytes = size * count;
    if (data.size() + bytes > 48 * 1024 * 1024)
        return 0;
    try {
        data.append(buffer, bytes);
    } catch (...) {
        return 0;
    }
    return bytes;
}
int cancelled(void* state, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
    return static_cast<std::atomic<bool>*>(state)->load();
}
std::string get(const std::string& query, std::atomic<bool>& stop) {
    std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> handle(curl_easy_init(), curl_easy_cleanup);
    CURL* c = handle.get();
    if (!c || stop)
        throw std::runtime_error("Download unavailable");
    auto url = service + query;
    std::string data;
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, append);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &data);
    curl_easy_setopt(c, CURLOPT_FAILONERROR, 1L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 50L);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 8L);
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, cancelled);
    curl_easy_setopt(c, CURLOPT_XFERINFODATA, &stop);
    auto code = curl_easy_perform(c);
    if (code != CURLE_OK)
        throw std::runtime_error(curl_easy_strerror(code));
    return data;
}

std::string latest(const std::string& xml, const std::string& layer) {
    const auto start = xml.find("<Name>" + layer + "</Name>");
    auto key = xml.find("default=\"", start);
    if (key >= xml.find("</Layer>", start))
        throw std::runtime_error("Missing imagery time");
    key += 9;
    auto date = xml.substr(key, xml.find('"', key) - key);
    if ((date.size() != 10 && date.size() != 20) ||
        date.find_first_not_of("0123456789-TZ:") != date.npos)
        throw std::runtime_error("Invalid imagery time");
    return date;
}

Raster fetch(const std::string& layer, const std::string& date, int width, std::atomic<bool>& stop) {
    try {
        auto bytes =
            get("REQUEST=GetMap&CRS=EPSG:4326&BBOX=-90,-180,90,180&WIDTH=" + std::to_string(width) +
                    "&HEIGHT=" + std::to_string(width / 2) +
                    "&FORMAT=image/png&TRANSPARENT=TRUE&STYLES=&LAYERS=" + layer + "&TIME=" + date,
                stop);
        int w, h, n;
        auto data = reinterpret_cast<const stbi_uc*>(bytes.data());
        if (!stbi_info_from_memory(data, int(bytes.size()), &w, &h, &n) || w != width || h != width / 2)
            throw std::runtime_error("Unexpected map dimensions");
        std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
            stbi_load_from_memory(data, int(bytes.size()), &w, &h, &n, 4), stbi_image_free);
        if (!pixels)
            throw std::runtime_error("Map decode failed");
        // Some VIIRS swaths encode missing coverage as opaque black.
        bool covered = false;
        for (int i = 0; i < w * h * 4; i += 4) {
            auto* pixel = pixels.get() + i;
            if (layer == clouds && std::max({pixel[0], pixel[1], pixel[2]}) < 9)
                pixel[3] = 0;
            covered |= pixel[3] > 0;
        }
        if (covered)
            return {date, w, h, {pixels.get(), pixels.get() + w * h * 4}};
    } catch (const std::exception& e) {
        std::cerr << layer << " " << e.what() << '\n';
    }
    return {};
}
Observations download(std::atomic<bool>& stop) {
    auto xml = get("REQUEST=GetCapabilities", stop);
    const auto date = latest(xml, clouds);
    std::tm t{};
    t.tm_year = std::stoi(date.substr(0, 4)) - 1900;
    t.tm_mon = std::stoi(date.substr(5, 2)) - 1;
    t.tm_mday = std::stoi(date.substr(8, 2)) - 1;
    t.tm_hour = 12;
    t.tm_isdst = -1;
    std::mktime(&t);
    char yesterday[16]{};
    std::strftime(yesterday, sizeof yesterday, "%Y-%m-%d", &t);
    return {fetch(clouds, date, 2048, stop), fetch(clouds, yesterday, 2048, stop),
            fetch(rain, latest(xml, rain), 2048, stop)};
}
} // namespace
Gibs::Gibs() {
    curl_global_init(CURL_GLOBAL_DEFAULT);
}
Gibs::~Gibs() {
    stop_ = true;
    if (busy())
        job_.wait();
    curl_global_cleanup();
}
std::optional<Observations> Gibs::poll(bool enabled, bool refresh) {
    using namespace std::chrono;
    if (busy()) {
        if (job_.wait_for(seconds(0)) != std::future_status::ready)
            return {};
        try {
            return job_.get();
        } catch (const std::exception& e) {
            std::cerr << "GIBS: " << e.what() << '\n';
            return Observations{};
        }
    }
    if (enabled && (refresh || steady_clock::now() >= next_)) {
        next_ = steady_clock::now() + minutes(30);
        job_ = std::async(std::launch::async, download, std::ref(stop_));
    }
    return {};
}
} // namespace orbit
