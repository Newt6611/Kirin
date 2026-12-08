#pragma once

#include "Math/Math.hpp"

#include <cstdint>

namespace kirin {

enum class Key : std::int32_t {
    Unknown = 0,
    Escape,
    Enter,
    Space,
    Left,
    Right,
    Up,
    Down,
    Digit1,
    Digit2,
    Digit3,
    R,
    Backspace,
};

enum class MouseButton : std::uint8_t { Left = 1, Middle = 2, Right = 3 };

class Input {
  public:
    virtual ~Input() = default;
    virtual bool IsKeyPressed(Key key) const = 0;
    virtual Vec2 MousePosition() const = 0;
    virtual bool IsMouseButtonPressed(MouseButton button) const = 0;
};

} // namespace kirin
