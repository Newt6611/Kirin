#pragma once

#include "Input/Input.hpp"

#include <cstdint>
#include <variant>

namespace kirin {

struct WindowResizeEvent { std::uint32_t width{}; std::uint32_t height{}; };
struct WindowCloseEvent {};
struct KeyPressedEvent { Key key{Key::Unknown}; bool repeated{}; };
struct KeyReleasedEvent { Key key{Key::Unknown}; };
struct MouseMovedEvent { float x{}; float y{}; };
struct MouseScrolledEvent { float xOffset{}; float yOffset{}; };
struct MouseButtonPressedEvent { MouseButton button{MouseButton::Left}; };
struct MouseButtonReleasedEvent { MouseButton button{MouseButton::Left}; };
struct GamepadConnectedEvent { std::uint32_t id{}; };

using Event = std::variant<WindowResizeEvent, WindowCloseEvent, KeyPressedEvent,
                           KeyReleasedEvent, MouseMovedEvent, MouseScrolledEvent,
                           MouseButtonPressedEvent, MouseButtonReleasedEvent,
                           GamepadConnectedEvent>;

} // namespace kirin
