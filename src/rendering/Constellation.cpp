#include "Constellation.hpp"
#include <cstdio>
#include <optional>

namespace orbit {
namespace {
struct Projection {
    ImVec2 size;
    glm::vec3 eye;
    glm::mat4 vp;
    double scale;
    std::optional<ImVec2> operator()(glm::dvec3 meters) const {
        // Scale the entire ellipse about the geocentre, including its marker.
        return projectWorld(glm::vec3(meters * (scale / radius)));
    }
    std::optional<ImVec2> projectWorld(glm::vec3 point) const {
        auto ray = point - eye;
        float t = glm::clamp(-glm::dot(ray, eye) / glm::dot(ray, ray), 0.f, 1.f);
        auto closest = eye + t * ray;
        if (glm::dot(closest, closest) < 0.99999f)
            return {};
        auto clip = vp * glm::vec4(point, 1);
        if (clip.w <= 0.01f)
            return {};
        return ImVec2{(1 + clip.x / clip.w) * size.x * .5f, (1 - clip.y / clip.w) * size.y * .5f};
    }
};
} // namespace

void Constellation::draw(const OrbitCamera& camera, const std::vector<Satellite>& fleet, double gps) {
    if (camera.detail())
        return;
    auto size = ImGui::GetIO().DisplaySize;
    auto* draw = ImGui::GetBackgroundDrawList();
    Projection project{size, camera.eye(), camera.viewProjection(size.x / size.y), camera.orbitScale()};
    const auto& io = ImGui::GetIO();
    if (!io.WantCaptureMouse && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        float nearest = 13;
        for (size_t i = 0; i < fleet.size(); ++i) {
            auto p = project(fleet[i].position(gps));
            if (!p)
                continue;
            auto distance = std::hypot(p->x - io.MousePos.x, p->y - io.MousePos.y);
            if (distance < nearest) {
                if (ImGui::IsMouseDoubleClicked(0))
                    inspectRequested = true;
                nearest = distance;
                selected = i;
            }
        }
    }
    const auto active = fleet.at(selected).prn;
    if (paths)
        for (const auto& sat : fleet) {
            std::optional<ImVec2> last;
            for (int j = 0; j <= 144; ++j) {
                auto p = project(sat.point(gps, tau * j / 144));
                if (p && last)
                    draw->AddLine(*last, *p,
                                  sat.prn == active ? IM_COL32(255, 161, 64, 230)
                                                    : IM_COL32(87, 169, 215, 51),
                                  sat.prn == active ? 1.8f : 1.f);
                last = p;
            }
        }
    if (showFootprint) {
        const auto position = fleet.at(selected).position(gps);
        auto center = project.projectWorld(glm::normalize(glm::vec3(position)));
        if (center) {
            draw->AddCircleFilled(*center, 3, IM_COL32(255, 187, 87, 255));
            if (auto icon = project(position)) {
                for (int i = 0; i < 12; ++i) {
                    auto at = [&](float t) {
                        return ImVec2{center->x + (icon->x - center->x) * t,
                                      center->y + (icon->y - center->y) * t};
                    };
                    draw->AddLine(at(i / 12.f), at((i + .5f) / 12.f), IM_COL32(255, 187, 87, 185));
                }
            }
        }
    }
    if (lines) {
        auto site = project.projectWorld(glm::vec3(observer.up() * 1.001));
        if (site) {
            for (const auto& sat : fleet) {
                auto point = sat.position(gps);
                auto end = project(point);
                if (!sat.health && end && observer.look(point).elevation >= observer.mask)
                    draw->AddLine(*site, *end, IM_COL32(91, 241, 171, 165), 1.3f);
            }
            draw->AddCircleFilled(*site, 4, IM_COL32(91, 241, 171, 255));
        }
    }
    std::vector<ImVec2> markers, placed;
    for (const auto& sat : fleet) {
        if (auto point = project(sat.position(gps)))
            markers.push_back(*point);
    }
    for (const auto& sat : fleet) {
        auto p = project(sat.position(gps));
        if (!p)
            continue;
        auto [x, y] = *p;
        if (sat.prn == active)
            draw->AddCircle(*p, 13, IM_COL32(255, 161, 64, 255), 32, 1.6f);
        const auto tint =
            sat.prn == active || sat.health ? IM_COL32(255, 146, 76, 255) : IM_COL32(89, 218, 255, 255);
        draw->AddCircleFilled(*p, 8, IM_COL32(0, 16, 30, 210));
        draw->AddRectFilled({x - 8, y - 2}, {x + 8, y + 2}, tint);
        draw->AddRectFilled({x - 3, y - 4}, {x + 3, y + 4}, IM_COL32_WHITE, 1);
        if (labels) {
            char label[12];
            std::snprintf(label, sizeof label, "G%02d", sat.prn);
            for (ImVec2 origin : {ImVec2{x + 11, y - 7}, ImVec2{x - 36, y - 7}, ImVec2{x - 12, y - 24},
                                  ImVec2{x - 12, y + 10}}) {
                if (std::any_of(markers.begin(), markers.end(), [&](ImVec2 q) {
                        return std::abs(q.x - origin.x - 12) < 22 && std::abs(q.y - origin.y - 7) < 14;
                    }))
                    continue;
                if (std::any_of(placed.begin(), placed.end(), [&](ImVec2 q) {
                        return std::abs(q.x - origin.x) < 26 && std::abs(q.y - origin.y) < 15;
                    }))
                    continue;
                placed.push_back(origin);
                draw->AddText({origin.x + 1, origin.y + 1}, IM_COL32_BLACK, label);
                draw->AddText(origin, tint, label);
                break;
            }
        }
    }
}
} // namespace orbit
