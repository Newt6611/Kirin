#include "UI/Geometry.hpp"

#include <algorithm>

namespace kirin::ui {

bool Rect::Contains(Vec2 point) const {
    return point.x >= x && point.y >= y && point.x < x + width &&
           point.y < y + height;
}

Insets Insets::All(float value) {
    return Insets{
        .left = value,
        .top = value,
        .right = value,
        .bottom = value,
    };
}

float Insets::Horizontal() const {
    return left + right;
}

float Insets::Vertical() const {
    return top + bottom;
}

Constraints Constraints::Tight(Size size) {
    return Constraints{
        .minWidth = size.width,
        .maxWidth = size.width,
        .minHeight = size.height,
        .maxHeight = size.height,
    };
}

Constraints Constraints::Loose(Size size) {
    return Constraints{
        .minWidth = 0.0F,
        .maxWidth = size.width,
        .minHeight = 0.0F,
        .maxHeight = size.height,
    };
}

Size Constraints::Constrain(Size size) const {
    return Size{
        .width = std::clamp(size.width, minWidth, maxWidth),
        .height = std::clamp(size.height, minHeight, maxHeight),
    };
}

Constraints Constraints::Deflate(Insets insets) const {
    const float horizontal = insets.Horizontal();
    const float vertical = insets.Vertical();
    return Constraints{
        .minWidth = std::max(minWidth - horizontal, 0.0F),
        .maxWidth = std::max(maxWidth - horizontal, 0.0F),
        .minHeight = std::max(minHeight - vertical, 0.0F),
        .maxHeight = std::max(maxHeight - vertical, 0.0F),
    };
}

Rect Intersect(Rect left, Rect right) {
    const float intersectionLeft = std::max(left.x, right.x);
    const float intersectionTop = std::max(left.y, right.y);
    const float intersectionRight =
        std::min(left.x + left.width, right.x + right.width);
    const float intersectionBottom =
        std::min(left.y + left.height, right.y + right.height);
    return Rect{
        .x = intersectionLeft,
        .y = intersectionTop,
        .width = std::max(intersectionRight - intersectionLeft, 0.0F),
        .height = std::max(intersectionBottom - intersectionTop, 0.0F),
    };
}

} // namespace kirin::ui
