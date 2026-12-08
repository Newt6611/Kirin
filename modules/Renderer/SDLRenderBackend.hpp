#pragma once

#include "Renderer/RenderBackend.hpp"

#include <vector>

struct SDL_FPoint;
struct SDL_Renderer;
struct SDL_Texture;
struct SDL_Vertex;
struct SDL_Window;

namespace kirin {

class Window;

namespace detail {

class SDLRenderBackend final : public RenderBackend {
  public:
    explicit SDLRenderBackend(SDL_Window* window);
    ~SDLRenderBackend() override;

    SDLRenderBackend(const SDLRenderBackend&) = delete;
    SDLRenderBackend& operator=(const SDLRenderBackend&) = delete;

    void BeginFrame(Color clearColor, const Camera2D& camera) override;
    void EndFrame() override;
    std::unique_ptr<Texture>
    CreateTexture(const TextureSpecification& specification,
                  std::span<const std::byte> data) override;
    std::unique_ptr<Texture> CreateRenderTarget(const TextureSpecification& specification) override;
    void SetRenderTarget(const Texture* target) override;
    void Clear(Color color) override;
    void SubmitSprites(std::span<const SpriteCommand> commands) override;
    void SubmitLines(std::span<const LineCommand> commands) override;
    void SubmitScreenQuads(std::span<const ScreenQuadCommand> commands) override;
    std::string_view Name() const override;

  private:
    void UpdateOutputSize(const Texture* target);
    SDL_FPoint WorldPoint(float x, float y) const;
    static int ClipEdge(float edge, int size);
    void DrawBatch(SDL_Texture* texture);

    SDL_Window* window_;
    std::shared_ptr<SDL_Renderer> renderer_;
    Camera2D camera_;
    std::vector<SDL_Vertex> vertices_;
    int pixelWidth_{};
    int pixelHeight_{};
    float worldScaleX_{};
    float worldScaleY_{};
    float cameraCosine_{};
    float cameraSine_{};
};

std::unique_ptr<RenderBackend> CreateSDLRenderBackend(Window& window);

} // namespace detail
} // namespace kirin
