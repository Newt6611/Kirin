#pragma once

#include "Core/UUID.hpp"
#include "ECS/ECS.hpp"
#include "Math/Math.hpp"
#include "Renderer/RenderBackend.hpp"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace kirin {

struct IDComponent {
    UUID id;
};

struct NameComponent {
    std::string name;
};

struct LineRendererComponent {
    std::vector<Vec2> points;
    float thickness{1.0F};
    Color color{};
    bool closed{false};
};

struct SpriteRendererComponent {
    std::shared_ptr<Texture> texture;
    Rectangle source;
    Vec2 size{};
    Vec2 origin{0.5F, 0.5F};
    Color tint{};
    int layer{};
};

struct Transform2DComponent {
    Vec2 position{};
    float rotation{};
    Vec2 scale{1.0F, 1.0F};
};

struct Camera2DComponent {
    float zoom{1.0F};
    bool primary{false};
};

struct RelationshipComponent {
    EntityHandle parent{NullEntity};
    EntityHandle firstChild{NullEntity};
    EntityHandle lastChild{NullEntity};
    EntityHandle previousSibling{NullEntity};
    EntityHandle nextSibling{NullEntity};
    std::size_t childCount{};
};

} // namespace kirin
