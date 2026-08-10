#pragma once

#include "ECS/ECS.hpp"

namespace kirin {

class Renderer;

class LineRenderSystem {
  public:
    LineRenderSystem() = delete;
    static void Render(Registry& registry, Renderer& renderer);
};

} // namespace kirin
