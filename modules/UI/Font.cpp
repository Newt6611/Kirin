#include "UI/Font.hpp"

#include "Renderer/Renderer.hpp"

#include <ft2build.h>
#include FT_FREETYPE_H
#include <hb-ft.h>
#include <hb.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

namespace kirin::ui {
namespace {

constexpr std::uint32_t atlasWidth = 1024U;
constexpr std::uint32_t atlasHeight = 1024U;
constexpr std::uint32_t atlasPadding = 1U;

struct CachedGlyph {
    Rect source;
    float bearingX{};
    float bearingY{};
};

float FromFontUnits(hb_position_t value) {
    return static_cast<float>(value) / 64.0F;
}

} // namespace

class Font::Impl {
  public:
    Impl(const std::filesystem::path& path, std::uint32_t requestedPixelSize)
        : pixelSize(requestedPixelSize),
          pixels(static_cast<std::size_t>(atlasWidth) *
                 static_cast<std::size_t>(atlasHeight) * 4U) {
        if (pixelSize == 0U) {
            throw std::invalid_argument("Font pixel size must be greater than zero");
        }
        if (FT_Init_FreeType(&library) != 0) {
            throw std::runtime_error("FreeType initialization failed");
        }

        const std::string pathString = path.string();
        if (FT_New_Face(library, pathString.c_str(), 0, &face) != 0) {
            FT_Done_FreeType(library);
            library = nullptr;
            throw std::runtime_error("Failed to load font: " + pathString);
        }
        if (FT_Set_Pixel_Sizes(face, 0U, pixelSize) != 0) {
            FT_Done_Face(face);
            face = nullptr;
            FT_Done_FreeType(library);
            library = nullptr;
            throw std::runtime_error("Failed to set font size: " + pathString);
        }

        harfBuzzFont = hb_ft_font_create_referenced(face);
        if (harfBuzzFont == nullptr) {
            FT_Done_Face(face);
            face = nullptr;
            FT_Done_FreeType(library);
            library = nullptr;
            throw std::runtime_error("Failed to create HarfBuzz font");
        }
        hb_ft_font_set_load_flags(harfBuzzFont, FT_LOAD_DEFAULT);
    }

    ~Impl() {
        texture.reset();
        if (harfBuzzFont != nullptr) {
            hb_font_destroy(harfBuzzFont);
        }
        if (face != nullptr) {
            FT_Done_Face(face);
        }
        if (library != nullptr) {
            FT_Done_FreeType(library);
        }
    }

    const CachedGlyph& GetGlyph(std::uint32_t glyphIndex) {
        const std::unordered_map<std::uint32_t, CachedGlyph>::iterator existing =
            glyphs.find(glyphIndex);
        if (existing != glyphs.end()) {
            return existing->second;
        }
        if (FT_Load_Glyph(face, glyphIndex, FT_LOAD_DEFAULT) != 0 ||
            FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL) != 0) {
            throw std::runtime_error("Failed to rasterize font glyph");
        }

        const FT_Bitmap& bitmap = face->glyph->bitmap;
        const std::uint32_t width = bitmap.width;
        const std::uint32_t height = bitmap.rows;
        Rect source{};
        if (width > 0U && height > 0U) {
            if (nextX + width + atlasPadding > atlasWidth) {
                nextX = atlasPadding;
                nextY += rowHeight + atlasPadding;
                rowHeight = 0U;
            }
            if (nextY + height + atlasPadding > atlasHeight) {
                throw std::runtime_error("Font glyph atlas is full");
            }

            source = Rect{
                .x = static_cast<float>(nextX),
                .y = static_cast<float>(nextY),
                .width = static_cast<float>(width),
                .height = static_cast<float>(height),
            };
            for (std::uint32_t row = 0U; row < height; ++row) {
                const int sourceRow = bitmap.pitch >= 0
                                          ? static_cast<int>(row)
                                          : static_cast<int>(height - row - 1U);
                const unsigned char* sourcePixels =
                    bitmap.buffer + (sourceRow * std::abs(bitmap.pitch));
                for (std::uint32_t column = 0U; column < width; ++column) {
                    const std::size_t destination =
                        ((static_cast<std::size_t>(nextY + row) * atlasWidth) +
                         static_cast<std::size_t>(nextX + column)) *
                        4U;
                    pixels[destination] = std::byte{255};
                    pixels[destination + 1U] = std::byte{255};
                    pixels[destination + 2U] = std::byte{255};
                    pixels[destination + 3U] = std::byte{sourcePixels[column]};
                }
            }
            nextX += width + atlasPadding;
            rowHeight = std::max(rowHeight, height);
            textureDirty = true;
        }

        const std::pair<std::unordered_map<std::uint32_t, CachedGlyph>::iterator,
                        bool>
            inserted = glyphs.emplace(
                glyphIndex,
                CachedGlyph{
                    .source = source,
                    .bearingX = static_cast<float>(face->glyph->bitmap_left),
                    .bearingY = static_cast<float>(face->glyph->bitmap_top),
                });
        return inserted.first->second;
    }

    FT_Library library{};
    FT_Face face{};
    hb_font_t* harfBuzzFont{};
    std::uint32_t pixelSize{};
    std::vector<std::byte> pixels;
    std::unordered_map<std::uint32_t, CachedGlyph> glyphs;
    std::unique_ptr<Texture> texture;
    std::uint32_t nextX{atlasPadding};
    std::uint32_t nextY{atlasPadding};
    std::uint32_t rowHeight{};
    bool textureDirty{true};
};

std::shared_ptr<Font> Font::Load(const std::filesystem::path& path,
                                 std::uint32_t pixelSize) {
    return std::shared_ptr<Font>(new Font(path, pixelSize));
}

Font::Font(const std::filesystem::path& path, std::uint32_t pixelSize)
    : impl_(std::make_unique<Impl>(path, pixelSize)) {
}

Font::~Font() = default;

TextLayout Font::Layout(std::string_view text) {
    TextLayout layout;
    const float ascender =
        static_cast<float>(impl_->face->size->metrics.ascender) / 64.0F;
    const float lineHeight =
        static_cast<float>(impl_->face->size->metrics.height) / 64.0F;
    layout.size.height = lineHeight;
    if (text.empty()) {
        return layout;
    }

    hb_buffer_t* buffer = hb_buffer_create();
    if (buffer == nullptr) {
        throw std::runtime_error("Failed to create HarfBuzz buffer");
    }
    if (text.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        hb_buffer_destroy(buffer);
        throw std::invalid_argument("Text is too long to shape");
    }
    hb_buffer_add_utf8(buffer, text.data(), static_cast<int>(text.size()), 0,
                       static_cast<int>(text.size()));
    hb_buffer_guess_segment_properties(buffer);
    hb_shape(impl_->harfBuzzFont, buffer, nullptr, 0U);

    unsigned int glyphCount = 0U;
    const hb_glyph_info_t* glyphInfo =
        hb_buffer_get_glyph_infos(buffer, &glyphCount);
    const hb_glyph_position_t* glyphPositions =
        hb_buffer_get_glyph_positions(buffer, &glyphCount);

    float cursorX = 0.0F;
    float minimumX = 0.0F;
    float maximumX = 0.0F;
    layout.glyphs.reserve(glyphCount);
    for (unsigned int index = 0U; index < glyphCount; ++index) {
        const CachedGlyph& glyph = impl_->GetGlyph(glyphInfo[index].codepoint);
        const float positionX = cursorX + FromFontUnits(glyphPositions[index].x_offset) +
                                glyph.bearingX;
        const float positionY = ascender -
                                FromFontUnits(glyphPositions[index].y_offset) -
                                glyph.bearingY;
        if (glyph.source.width > 0.0F && glyph.source.height > 0.0F) {
            layout.glyphs.push_back(GlyphLayout{
                .bounds =
                    {
                        .x = positionX,
                        .y = positionY,
                        .width = glyph.source.width,
                        .height = glyph.source.height,
                    },
                .source = glyph.source,
            });
            minimumX = std::min(minimumX, positionX);
            maximumX = std::max(maximumX, positionX + glyph.source.width);
        }
        cursorX += FromFontUnits(glyphPositions[index].x_advance);
    }
    hb_buffer_destroy(buffer);

    if (minimumX < 0.0F) {
        for (GlyphLayout& glyph : layout.glyphs) {
            glyph.bounds.x -= minimumX;
        }
    }
    layout.size.width = std::max(cursorX, maximumX) - minimumX;
    return layout;
}

std::uint32_t Font::PixelSize() const {
    return impl_->pixelSize;
}

const Texture& Font::Resolve(Renderer& renderer) {
    if (!impl_->texture || impl_->textureDirty) {
        impl_->texture = renderer.CreateTexture(
            TextureSpecification{
                .width = atlasWidth,
                .height = atlasHeight,
            },
            impl_->pixels);
        impl_->textureDirty = false;
    }
    return *impl_->texture;
}

} // namespace kirin::ui
