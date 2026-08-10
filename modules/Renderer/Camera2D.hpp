#pragma once

#include "Math/Math.hpp"

namespace kirin {

struct Camera2D {
    Vec2 position{};
    float rotation{0.0F};
    float zoom{1.0F};
};

} // namespace kirin
