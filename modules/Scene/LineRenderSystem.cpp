#include "Scene/LineRenderSystem.hpp"

#include "Renderer/Renderer.hpp"
#include "Scene/Components.hpp"

#include <cmath>
#include <cstddef>

namespace {

kirin::Vec2 TransformPoint(kirin::Vec2 point,
                           const kirin::Transform2DComponent& transform) {
    const float scaledX = point.x * transform.scale.x;
    const float scaledY = point.y * transform.scale.y;
    const float cosine = std::cos(transform.rotation);
    const float sine = std::sin(transform.rotation);
    return kirin::Vec2{
        .x = (scaledX * cosine) - (scaledY * sine) + transform.position.x,
        .y = (scaledX * sine) + (scaledY * cosine) + transform.position.y,
    };
}

kirin::Vec2 ToWorldPoint(kirin::Registry& registry, kirin::EntityHandle entity,
                         kirin::Vec2 point) {
    kirin::EntityHandle current = entity;
    while (current != kirin::NullEntity) {
        point = TransformPoint(point,
                               registry.get<kirin::Transform2DComponent>(current));
        current = registry.get<kirin::RelationshipComponent>(current).parent;
    }
    return point;
}

} // namespace

namespace kirin {

void LineRenderSystem::Render(Registry& registry, Renderer& renderer) {
    registry.view<Transform2DComponent, RelationshipComponent,
                  LineRendererComponent>()
        .each([&registry, &renderer](EntityHandle entity,
                                    const Transform2DComponent&,
                                    const RelationshipComponent&,
                                    const LineRendererComponent& line) {
            if (line.points.size() < 2U) {
                return;
            }

            for (std::size_t index = 1; index < line.points.size(); ++index) {
                const Vec2 start = ToWorldPoint(registry, entity, line.points[index - 1]);
                const Vec2 end = ToWorldPoint(registry, entity, line.points[index]);
                renderer.SubmitLine(start, end, line.thickness, line.color);
            }

            if (line.closed) {
                const Vec2 start = ToWorldPoint(registry, entity, line.points.back());
                const Vec2 end = ToWorldPoint(registry, entity, line.points.front());
                renderer.SubmitLine(start, end, line.thickness, line.color);
            }
        });
}

} // namespace kirin
