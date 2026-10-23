#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

namespace orbit {
class OrbitCamera {
    // Longitude, latitude (radians) and distance in Earth radii.
    static constexpr glm::vec3 home{0.65f, 0.49f, 3.25f};
    glm::vec3 pose_ = home;
    glm::vec3 target_ = home;

public:
    void reset() { target_ = home; }
    void drag(float dx, float dy) {
        const float scale = (pose_.z - 1.f) * 0.85f;
        target_.x -= dx * scale;
        target_.y = std::clamp(target_.y + dy * scale, -1.565f, 1.565f);
    }
    void zoom(float wheel) {
        target_.z = 1.f + std::clamp((target_.z - 1.f) * std::exp(-0.14f * wheel), 0.1f, 14.f);
    }
    void update(float seconds) {
        pose_ += (target_ - pose_) * (1.f - std::exp(-15.f * seconds));
    }
    [[nodiscard]] glm::vec3 eye() const {
        return pose_.z * glm::vec3(std::cos(pose_.y) * std::cos(pose_.x),
                                   std::cos(pose_.y) * std::sin(pose_.x), std::sin(pose_.y));
    }
    [[nodiscard]] glm::mat4 viewProjection(float aspect) const {
        const auto view = glm::lookAt(eye(), glm::vec3(0), glm::vec3(0, 0, 1));
        return glm::perspective(glm::radians(47.f), aspect, 0.01f, 100.f) * view;
    }
};
}
