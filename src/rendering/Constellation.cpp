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
    std::optional<ImVec2> operator()(glm::dvec3 meters, bool through = false) const {
        // Scale the entire ellipse about the geocentre, including its marker.
        return projectWorld(glm::vec3(meters * (scale / radius)), through);
    }
    std::optional<ImVec2> projectWorld(glm::vec3 point, bool through = false) const {
        auto ray = point - eye;
        float t = glm::clamp(-glm::dot(ray, eye) / glm::dot(ray, ray), 0.f, 1.f);
        auto closest = eye + t * ray;
        if (!through && glm::dot(closest, closest) < 0.99999f)
            return {};
        auto clip = vp * glm::vec4(point, 1);
        if (clip.w <= 0.01f)
            return {};
        return ImVec2{(1 + clip.x / clip.w) * size.x * .5f, (1 - clip.y / clip.w) * size.y * .5f};
    }
};
struct Segment {
    ImVec2 a, b;
    size_t index;
};
std::optional<size_t> pick(Constellation& scene, const Projection& project,
                           const std::vector<Satellite>& fleet, double gps,
                           std::vector<Segment>& segments) {
    const auto& io = ImGui::GetIO();
    const bool interactive = !io.WantCaptureMouse && ImGui::IsMousePosValid();
    std::optional<size_t> marker, hover;
    float bestMarker = 13.f, bestLine = 6.f * 6.f;

    if (scene.paths)
        segments.reserve(fleet.size() * 144);
    for (size_t i = 0; i < fleet.size(); ++i) {
        const auto& sat = fleet[i];
        if (auto p = project(sat.position(gps)); interactive && p) {
            float distance = std::hypot(p->x - io.MousePos.x, p->y - io.MousePos.y);
            if (distance < bestMarker) {
                marker = i;
                bestMarker = distance;
            }
        }
        if (!scene.paths)
            continue;
        std::optional<ImVec2> last;
        for (int j = 0; j <= 144; ++j) {
            auto p = project(sat.point(gps, tau * j / 144));
            if (p && last) {
                segments.push_back({*last, *p, i});
                if (interactive) {
                    glm::vec2 line{p->x - last->x, p->y - last->y};
                    glm::vec2 cursor{io.MousePos.x - last->x, io.MousePos.y - last->y};
                    float t = glm::clamp(glm::dot(line, cursor) / std::max(1e-6f, glm::dot(line, line)),
                                         0.f, 1.f);
                    auto offset = cursor - t * line;
                    float distance = glm::dot(offset, offset);
                    if (distance < bestLine) {
                        bestLine = distance;
                        hover = i;
                    }
                }
            }
            last = p;
        }
    }
    if (marker)
        hover = marker;
    if (hover && !ImGui::IsMouseDragging(0)) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImGui::SetTooltip("G%02d   %s", fleet[*hover].prn, marker ? "Satellite" : "Orbit");
    }
    if (ImGui::IsMouseClicked(0)) {
        scene.pressedOrbit = hover;
        if (marker)
            scene.selected = *marker;
        if (hover && ImGui::IsMouseDoubleClicked(0)) {
            scene.selected = *hover;
            scene.inspectRequested = true;
        }
    }
    if (ImGui::IsMouseReleased(0)) {
        if (interactive && scene.pressedOrbit &&
            io.MouseDragMaxDistanceSqr[0] < io.MouseDragThreshold * io.MouseDragThreshold)
            scene.selected = *scene.pressedOrbit;
        scene.pressedOrbit.reset();
    }
    return hover;
}
void drawPaths(ImDrawList* draw, const std::vector<Segment>& segments, size_t selected,
               std::optional<size_t> hover) {

    for (auto& seg : segments) {
        bool hot = hover == seg.index, chosen = selected == seg.index;
        auto color = chosen ? IM_COL32(255, 161, 64, 245)
                     : hot  ? IM_COL32(108, 227, 255, 245)
                            : IM_COL32(87, 169, 215, 61);
        draw->AddLine(seg.a, seg.b, color, hot ? 2.5f : chosen ? 1.8f : 1.f);
    }
}
void drawOccludedPath(ImDrawList* draw, const Projection& project, const Satellite& sat, double gps) {
    // Only the selected orbit gets a dashed continuation behind the globe.
    {

        std::optional<ImVec2> last;
        float arc = 0;
        for (int j = 0; j <= 576; ++j) {
            auto point = sat.point(gps, tau * j / 576);
            auto p = project(point, true);
            if (p && last && !project(point)) {
                float len = std::hypot(p->x - last->x, p->y - last->y);
                if (std::fmod(arc, 9.f) < 5.f)
                    draw->AddLine(*last, *p, IM_COL32(255, 180, 100, 150), 1.45f);
                arc += len;
            }
            last = p;
        }
    }
}
void drawLinks(ImDrawList* draw, const Projection& project, const Constellation& scene,
               const std::vector<Satellite>& fleet, double gps) {
    if (scene.showFootprint) {
        const auto position = fleet.at(scene.selected).position(gps);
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
    if (scene.lines) {
        auto site = project.projectWorld(glm::vec3(scene.observer.up() * 1.001));
        if (site) {
            for (const auto& sat : fleet) {
                auto point = sat.position(gps);
                auto end = project(point);
                if (!sat.health && end && scene.observer.look(point).elevation >= scene.observer.mask)
                    draw->AddLine(*site, *end, IM_COL32(91, 241, 171, 165), 1.3f);
            }
            draw->AddCircleFilled(*site, 4, IM_COL32(91, 241, 171, 255));
        }
    }
}
void drawMarkers(ImDrawList* draw, const Projection& project, const std::vector<Satellite>& fleet,
                 double gps, int active, bool labels) {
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
} // namespace
void Constellation::draw(const OrbitCamera& camera, const std::vector<Satellite>& fleet, double gps) {
    if (camera.detail())
        return;
    auto size = ImGui::GetIO().DisplaySize;
    auto* draw = ImGui::GetBackgroundDrawList();
    Projection project{size, camera.eye(), camera.viewProjection(size.x / size.y), camera.orbitScale()};
    std::vector<Segment> segments;
    auto hover = pick(*this, project, fleet, gps, segments);
    if (paths) {
        drawPaths(draw, segments, selected, hover);
        drawOccludedPath(draw, project, fleet.at(selected), gps);
    }
    drawLinks(draw, project, *this, fleet, gps);
    drawMarkers(draw, project, fleet, gps, fleet.at(selected).prn, labels);
}
} // namespace orbit
