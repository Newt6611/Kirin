#pragma once

#include "Math/Math.hpp"
#include "Renderer/RenderBackend.hpp"

#include <cstddef>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

namespace kirin {

class Renderer {
  public:
    explicit Renderer(std::unique_ptr<RenderBackend> backend);
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&) = default;
    Renderer& operator=(Renderer&&) = default;

    void BeginFrame(const Camera2D& camera, Color clearColor = {0, 0, 0, 255});
    void EndFrame();
    std::unique_ptr<Texture> CreateTexture(const TextureSpecification& specification,
                                           std::span<const std::byte> data);
    std::unique_ptr<Texture> CreateRenderTarget(const TextureSpecification& specification);
    // Keep the target alive until EndRenderTarget. Sample it in a following pass.
    void BeginRenderTarget(const Texture& target, Color clearColor = {0, 0, 0, 255});
    void EndRenderTarget();
    void SubmitSprite(const SpriteCommand& command);
    void SubmitLine(Vec2 start, Vec2 end, float thickness,
                    Color color = {255, 255, 255, 255});

    // Queue world-space outlines between BeginFrame() and EndFrame().
    void DrawLine(Vec2 start, Vec2 end, float thickness = 1.0F, Color color = {});
    void DrawRectangle(Rectangle bounds, float thickness = 1.0F, Color color = {});
    void DrawCircle(Vec2 center, float radius, float thickness = 1.0F,
                    Color color = {}, std::size_t segments = 32U);

    void SubmitSolidRectangle(Rectangle bounds, Color color, Rectangle clip,
                              Rectangle viewport);
    void SubmitTexturedRectangle(const Texture& texture, Rectangle source,
                                 Rectangle bounds, Color tint, Rectangle clip,
                                 Rectangle viewport);
    std::string_view BackendName() const;

  private:
    std::unique_ptr<RenderBackend> backend_;
    std::vector<SpriteCommand> spriteCommands_;
    std::vector<LineCommand> lineCommands_;
    std::vector<ScreenQuadCommand> screenQuadCommands_;
    const Texture* renderTarget_{nullptr};
    bool frameActive_{false};

    void Flush();
};

} // namespace kirin
