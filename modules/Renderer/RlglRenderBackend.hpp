#pragma once

#include "Platform/OpenGLContext.hpp"
#include "Renderer/RenderBackend.hpp"

namespace kirin {

class RlglRenderBackend final : public RenderBackend {
  public:
    explicit RlglRenderBackend(std::unique_ptr<OpenGLContext> context);
    ~RlglRenderBackend() override;

    RlglRenderBackend(const RlglRenderBackend&) = delete;
    RlglRenderBackend& operator=(const RlglRenderBackend&) = delete;
    RlglRenderBackend(RlglRenderBackend&&) = delete;
    RlglRenderBackend& operator=(RlglRenderBackend&&) = delete;

    void BeginFrame(Color clearColor, const Camera2D& camera) override;
    void EndFrame() override;
    std::unique_ptr<Texture>
    CreateTexture(const TextureSpecification& specification,
                  std::span<const std::byte> data) override;
    void SubmitSprites(std::span<const SpriteCommand> commands) override;
    void SubmitLines(std::span<const LineCommand> commands) override;
    void SubmitScreenQuads(std::span<const ScreenQuadCommand> commands) override;
    std::string_view Name() const override;

  private:
    std::unique_ptr<OpenGLContext> context_;
};

} // namespace kirin
