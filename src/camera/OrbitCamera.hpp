#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace orbit {
class OrbitCamera {
    // Earth view uses Earth radii. Inspection uses metres around the satellite.
    static constexpr glm::vec3 home{0.65f, 0.49f, 5.65f};
    static constexpr glm::vec3 closeHome{0.19f, 0.22f, 19.f};
    glm::vec3 pose_ = home, target_ = home;
    bool actual_ = false, detail_ = false;
    glm::vec2 offset_{};
    float fit_ = 1;
    glm::mat4 projection(float aspect, float nearPlane) const {
        auto m = glm::perspective(glm::radians(47.f), aspect, nearPlane, 100.f);
        m[0][0] *= fit_;
        m[1][1] *= fit_;
        m[2][0] = -offset_.x;
        m[2][1] = -offset_.y;
        return m;
    }
    glm::vec3 satellite_{};
    glm::mat3 localToEarth_{1};
    glm::vec3 initial() const {
        if (detail_)
            return closeHome;
        return {home.x, home.y, actual_ ? 14.8f : home.z};
    }
    glm::vec3 direction() const {
        return {std::cos(pose_.y) * std::cos(pose_.x), std::cos(pose_.y) * std::sin(pose_.x),
                std::sin(pose_.y)};
    }

  public:
    static constexpr float minimumDistance = 2.3f;
    void frame(glm::vec2 offset, float fit) {
        offset_ = offset;
        fit_ = std::clamp(fit, .25f, 1.f);
    }
    bool detail() const { return detail_; }
    bool trueScale() const { return actual_; }
    double orbitScale() const { return actual_ ? 1. : .38; }
    void toggleScale() {
        actual_ = !actual_;
        if (!detail_)
            pose_.z = target_.z = initial().z;
    }
    void inspect(bool value) {
        detail_ = value;
        pose_ = target_ = initial();
    }
    void follow(glm::dvec3 p) {
        if (detail_) {
            satellite_ = glm::vec3(p / 6378137.);
            auto up = glm::normalize(satellite_);
            auto east = glm::normalize(glm::cross(glm::vec3(0, 0, 1), up));
            localToEarth_ = {up, east, glm::cross(up, east)};
            return;
        }
        target_.x = float(std::atan2(p.y, p.x));
        target_.y = float(std::atan2(p.z, std::hypot(p.x, p.y)));
        target_.z = std::max(target_.z, float(glm::length(p) / 6378137. * orbitScale()) + .2f);
        pose_ = target_;
    }
    void resetRotation() {
        auto origin = initial();
        pose_.x = origin.x + std::remainder(pose_.x - origin.x, 2.f * std::numbers::pi_v<float>);
        target_.x = origin.x;
        target_.y = origin.y;
    }
    void focus() { target_.z = actual_ ? 4.65f : 3.55f; }
    void resetZoom() { target_.z = initial().z; }
    void reset() {
        if (detail_)
            inspect(false);
        resetRotation();
        resetZoom();
    }
    void drag(float dx, float dy) {
        float scale = std::min(3.f, (pose_.z - 1.f) * .85f);
        target_.x -= dx * scale;
        target_.y = std::clamp(target_.y + dy * scale, -1.565f, 1.565f);
    }
    void zoom(float wheel) {
        float factor = std::exp(-.14f * wheel);
        target_.z = detail_ ? std::clamp(target_.z * factor, 6.f, 48.f)
                            : 1.f + std::clamp((target_.z - 1.f) * factor, minimumDistance - 1.f, 29.f);
    }
    void update(float seconds) { pose_ += (target_ - pose_) * (1.f - std::exp(-15.f * seconds)); }
    glm::vec3 eye() const {
        return detail_ ? satellite_ + localToEarth_ * direction() * (pose_.z / 6378137.f)
                       : pose_.z * direction();
    }
    glm::mat4 viewProjection(float aspect) const {
        const auto view = detail_
                              ? glm::lookAt(eye(), eye() - localToEarth_ * direction(), localToEarth_[2])
                              : glm::lookAt(eye(), glm::vec3(0), glm::vec3(0, 0, 1));
        return projection(aspect, .01f) * view;
    }
    glm::mat4 modelViewProjection(float aspect) const {
        return projection(aspect, .1f) *
               glm::lookAt(pose_.z * direction(), glm::vec3(0), glm::vec3(0, 0, 1));
    }
};
} // namespace orbit
