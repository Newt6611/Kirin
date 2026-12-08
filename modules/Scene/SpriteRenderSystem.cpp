#include "Scene/SpriteRenderSystem.hpp"

#include "Renderer/Renderer.hpp"
#include "Scene/Components.hpp"

#include <cmath>

namespace {

struct WorldTransform {
    kirin::Vec2 position;
    float rotation{};
    kirin::Vec2 scale{1.0F, 1.0F};
};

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

WorldTransform BuildWorldTransform(kirin::Registry& registry,
                                   kirin::EntityHandle entity) {
    const kirin::Transform2DComponent& local =
        registry.get<kirin::Transform2DComponent>(entity);
    WorldTransform result{
        .position = local.position,
        .rotation = local.rotation,
        .scale = local.scale,
    };
    kirin::EntityHandle parent =
        registry.get<kirin::RelationshipComponent>(entity).parent;
    while (parent != kirin::NullEntity) {
        const kirin::Transform2DComponent& parentTransform =
            registry.get<kirin::Transform2DComponent>(parent);
        result.position = TransformPoint(result.position, parentTransform);
        result.rotation += parentTransform.rotation;
        result.scale.x *= parentTransform.scale.x;
        result.scale.y *= parentTransform.scale.y;
        parent = registry.get<kirin::RelationshipComponent>(parent).parent;
    }
    return result;
}

} // namespace

namespace kirin {

void SpriteRenderSystem::Render(Registry& registry, Renderer& renderer) {
    registry
        .view<Transform2DComponent, RelationshipComponent,
              SpriteRendererComponent>()
        .each([&registry, &renderer](EntityHandle entity,
                                    const Transform2DComponent&,
                                    const RelationshipComponent&,
                                    const SpriteRendererComponent& sprite) {
            if (!sprite.texture) {
                return;
            }

            Rectangle source = sprite.source;
            if (source.width <= 0.0F || source.height <= 0.0F) {
                source = Rectangle{
                    .x = 0.0F,
                    .y = 0.0F,
                    .width = static_cast<float>(sprite.texture->Width()),
                    .height = static_cast<float>(sprite.texture->Height()),
                };
            }

            Vec2 size = sprite.size;
            if (size.x <= 0.0F || size.y <= 0.0F) {
                size = Vec2{source.width, source.height};
            }
            const WorldTransform transform = BuildWorldTransform(registry, entity);
            size.x *= std::abs(transform.scale.x);
            size.y *= std::abs(transform.scale.y);

            renderer.SubmitSprite(SpriteCommand{
                .texture = sprite.texture.get(),
                .source = source,
                .position = transform.position,
                .size = size,
                .origin = sprite.origin,
                .rotation = transform.rotation,
                .tint = sprite.tint,
                .layer = sprite.layer,
            });
        });
}

} // namespace kirin
