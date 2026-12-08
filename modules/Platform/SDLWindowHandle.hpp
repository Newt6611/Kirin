#pragma once

#include "Math/Math.hpp"

#include <memory>

struct SDL_Window;

namespace kirin {

class Window;
struct WindowSpecification;

namespace detail {

std::unique_ptr<Window> CreateSDLRenderWindow(const WindowSpecification& specification);
SDL_Window* GetSDLWindowHandle(Window& window);
Vec2 GetSDLWindowLogicalSize(Window& window);

} // namespace detail
} // namespace kirin
