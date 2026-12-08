#pragma once

#include "Renderer/RenderBackend.hpp"

#include <memory>

namespace kirin::ui {

class Font;

struct Theme {
    std::shared_ptr<Font> font;
    Color textColor{240, 242, 247, 255};
};

} // namespace kirin::ui
