#pragma once

#include "Math/Math.hpp"

namespace kirin::ui {

struct Size {
    float width{};
    float height{};

    constexpr bool operator==(const Size&) const = default;
};

struct Rect {
    float x{};
    float y{};
    float width{};
    float height{};

    bool Contains(Vec2 point) const;
    constexpr bool operator==(const Rect&) const = default;
};

struct Insets {
    float left{};
    float top{};
    float right{};
    float bottom{};

    static Insets All(float value);
    float Horizontal() const;
    float Vertical() const;
};

struct Constraints {
    float minWidth{};
    float maxWidth{};
    float minHeight{};
    float maxHeight{};

    static Constraints Tight(Size size);
    static Constraints Loose(Size size);
    Size Constrain(Size size) const;
    Constraints Deflate(Insets insets) const;
    constexpr bool operator==(const Constraints&) const = default;
};

Rect Intersect(Rect left, Rect right);

} // namespace kirin::ui
