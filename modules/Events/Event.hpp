#pragma once

#include "Input/Input.hpp"

#include <cstdint>
#include <optional>
#include <variant>

namespace kirin {

struct WindowResizeEvent { std::uint32_t width{}; std::uint32_t height{}; };
struct WindowCloseEvent {};
struct WindowFocusLostEvent {};
struct KeyPressedEvent { Key key{Key::Unknown}; bool repeated{}; };
struct KeyReleasedEvent { Key key{Key::Unknown}; };
struct MouseMovedEvent { float x{}; float y{}; };
struct MouseScrolledEvent { float xOffset{}; float yOffset{}; };
struct MouseButtonPressedEvent {
    MouseButton button{MouseButton::Left};
    // Logical window coordinates at the time of the event.
    std::optional<Vec2> position{};
};
struct MouseButtonReleasedEvent {
    MouseButton button{MouseButton::Left};
    // Logical window coordinates at the time of the event.
    std::optional<Vec2> position{};
};
struct GamepadConnectedEvent { std::uint32_t id{}; };

using Event = std::variant<WindowResizeEvent, WindowCloseEvent, WindowFocusLostEvent,
                           KeyPressedEvent,
                           KeyReleasedEvent, MouseMovedEvent, MouseScrolledEvent,
                           MouseButtonPressedEvent, MouseButtonReleasedEvent,
                           GamepadConnectedEvent>;

} // namespace kirin
