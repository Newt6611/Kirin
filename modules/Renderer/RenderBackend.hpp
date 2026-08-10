#pragma once

#include "Math/Math.hpp"
#include "Renderer/Camera2D.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>

namespace kirin {

struct Color {
    std::uint8_t red{255};
    std::uint8_t green{255};
    std::uint8_t blue{255};
    std::uint8_t alpha{255};
};

struct Rectangle {
    float x{};
    float y{};
    float width{};
    float height{};
};

struct TextureSpecification {
    std::uint32_t width{};
    std::uint32_t height{};
};

class Texture {
  public:
    virtual ~Texture() = default;
    virtual std::uint32_t Width() const = 0;
    virtual std::uint32_t Height() const = 0;
};

struct LineCommand {
    Vec2 start;
    Vec2 end;
    float thickness{1.0F};
    Color color{};
};

class RenderBackend {
  public:
    virtual ~RenderBackend() = default;

    virtual void BeginFrame(Color clearColor, const Camera2D& camera) = 0;
    virtual void EndFrame() = 0;
    virtual std::unique_ptr<Texture>
    CreateTexture(const TextureSpecification& specification, std::span<const std::byte> data) = 0;
    virtual void DrawTexture(const Texture& texture, Rectangle source, Rectangle destination,
                             float rotation, Color tint) = 0;
    virtual void SubmitLines(std::span<const LineCommand> commands) = 0;
    virtual std::string_view Name() const = 0;
};

} // namespace kirin
