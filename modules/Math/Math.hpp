#pragma once

namespace kirin {

struct Vec2 {
    float x{0.0F};
    float y{0.0F};

    constexpr bool operator==(const Vec2&) const = default;
};

} // namespace kirin
