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

struct SpriteCommand {
    const Texture* texture{};
    Rectangle source;
    Vec2 position;
    Vec2 size;
    Vec2 origin{0.5F, 0.5F};
    float rotation{};
    Color tint{};
    int layer{};
};

struct ScreenQuadCommand {
    Rectangle bounds;
    Rectangle source;
    Rectangle clip;
    Rectangle viewport;
    const Texture* texture{};
    Color color{};
};

class RenderBackend {
  public:
    virtual ~RenderBackend() = default;

    virtual void BeginFrame(Color clearColor, const Camera2D& camera) = 0;
    virtual void EndFrame() = 0;
    virtual std::unique_ptr<Texture>
    CreateTexture(const TextureSpecification& specification, std::span<const std::byte> data) = 0;
    virtual std::unique_ptr<Texture> CreateRenderTarget(const TextureSpecification& specification) = 0;
    virtual void SetRenderTarget(const Texture* target) = 0;
    virtual void Clear(Color color) = 0;
    virtual void SubmitSprites(std::span<const SpriteCommand> commands) = 0;
    virtual void SubmitLines(std::span<const LineCommand> commands) = 0;
    virtual void SubmitScreenQuads(std::span<const ScreenQuadCommand> commands) = 0;
    virtual std::string_view Name() const = 0;
};

} // namespace kirin
