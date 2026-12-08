#pragma once

#include "Renderer/RenderBackend.hpp"
#include "UI/Geometry.hpp"
#include "UI/UIDrawList.hpp"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string_view>
#include <vector>

namespace kirin::ui {

struct GlyphLayout {
    Rect bounds;
    Rect source;
};

struct TextLayout {
    Size size;
    std::vector<GlyphLayout> glyphs;
};

class Font final : public UITextureSource,
                   public std::enable_shared_from_this<Font> {
  public:
    static std::shared_ptr<Font> Load(const std::filesystem::path& path,
                                      std::uint32_t pixelSize);

    ~Font() override;
    Font(const Font&) = delete;
    Font& operator=(const Font&) = delete;
    Font(Font&&) = delete;
    Font& operator=(Font&&) = delete;

    TextLayout Layout(std::string_view text);
    std::uint32_t PixelSize() const;
    const Texture& Resolve(Renderer& renderer) override;

  private:
    class Impl;

    Font(const std::filesystem::path& path, std::uint32_t pixelSize);

    std::unique_ptr<Impl> impl_;
};

} // namespace kirin::ui
