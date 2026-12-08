#pragma once

#include "ECS/ECS.hpp"

namespace kirin {

class Renderer;

class SpriteRenderSystem {
  public:
    SpriteRenderSystem() = delete;
    static void Render(Registry& registry, Renderer& renderer);
};

} // namespace kirin
