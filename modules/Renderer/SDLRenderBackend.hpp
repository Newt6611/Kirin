#pragma once

#include <memory>

namespace kirin {

class RenderBackend;
class Window;

namespace detail {

std::unique_ptr<RenderBackend> CreateSDLRenderBackend(Window& window);

} // namespace detail
} // namespace kirin
