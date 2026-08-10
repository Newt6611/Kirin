#pragma once

#include "Core/Window.hpp"
#include "Platform/OpenGLContext.hpp"

#include <memory>

namespace kirin {

class Platform {
  public:
    Platform() = delete;
    static std::unique_ptr<Window>
    CreateWindow(const WindowSpecification& specification);
    static std::unique_ptr<OpenGLContext> CreateOpenGLContext(Window& window);
    static std::string ClipboardText();
    static bool SetClipboardText(std::string_view text);
};

} // namespace kirin
