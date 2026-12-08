#include "Renderer/SDLRenderBackend.hpp"

#include "Platform/SDLWindowHandle.hpp"
#include "Renderer/RenderBackend.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace kirin {
namespace {

void CheckSDL(bool success) {
    if (!success) {
        throw std::runtime_error(SDL_GetError());
    }
}

using TextureHandle = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;

class SDLTexture final : public Texture {
  public:
    SDLTexture(TextureHandle texture, TextureSpecification specification,
               const std::shared_ptr<SDL_Renderer>& renderer)
        : texture_(std::move(texture)), specification_(specification),
          renderer_(renderer) {
    }

    ~SDLTexture() override {
        // SDL destroys any remaining textures along with the renderer.
        if (renderer_.expired()) {
            static_cast<void>(texture_.release());
        }
    }

    std::uint32_t Width() const override { return specification_.width; }
    std::uint32_t Height() const override { return specification_.height; }

    SDL_Texture* Handle(SDL_Renderer* renderer) const {
        if (renderer_.lock().get() != renderer) {
            throw std::invalid_argument("Texture belongs to a different render backend");
        }
        return texture_.get();
    }

  private:
    TextureHandle texture_;
    TextureSpecification specification_;
    std::weak_ptr<SDL_Renderer> renderer_;
};

SDL_Texture* GetTextureHandle(const Texture* texture, SDL_Renderer* renderer) {
    const auto* sdlTexture = dynamic_cast<const SDLTexture*>(texture);
    if (sdlTexture == nullptr) {
        throw std::invalid_argument("Texture belongs to a different render backend");
    }
    return sdlTexture->Handle(renderer);
}

bool SameRectangle(Rectangle left, Rectangle right) {
    return left.x == right.x && left.y == right.y && left.width == right.width &&
           left.height == right.height;
}

void AppendQuad(std::vector<SDL_Vertex>& vertices, SDL_FPoint topLeft,
                SDL_FPoint bottomLeft, SDL_FPoint bottomRight, SDL_FPoint topRight,
                Color color, Rectangle uv = {}) {
    constexpr float channelScale = 1.0F / 255.0F;
    const SDL_FColor tint{color.red * channelScale, color.green * channelScale,
                          color.blue * channelScale, color.alpha * channelScale};
    const SDL_Vertex a{topLeft, tint, {uv.x, uv.y}};
    const SDL_Vertex b{bottomLeft, tint, {uv.x, uv.y + uv.height}};
    const SDL_Vertex c{bottomRight, tint, {uv.x + uv.width, uv.y + uv.height}};
    const SDL_Vertex d{topRight, tint, {uv.x + uv.width, uv.y}};
    vertices.insert(vertices.end(), {a, b, c, a, c, d});
}

Rectangle TextureCoordinates(Rectangle source, const Texture& texture) {
    const float width = static_cast<float>(texture.Width());
    const float height = static_cast<float>(texture.Height());
    return {source.x / width, source.y / height, source.width / width,
            source.height / height};
}

} // namespace

namespace detail {

SDLRenderBackend::SDLRenderBackend(SDL_Window* window)
    : window_(window), renderer_(SDL_CreateRenderer(window, nullptr),
                                 SDL_DestroyRenderer) {
    CheckSDL(renderer_ != nullptr);
    CheckSDL(SDL_SetRenderDrawBlendMode(renderer_.get(), SDL_BLENDMODE_BLEND));
    static_cast<void>(SDL_SetRenderVSync(renderer_.get(), 1));
}

SDLRenderBackend::~SDLRenderBackend() = default;

void SDLRenderBackend::BeginFrame(Color clearColor, const Camera2D& camera) {
    camera_ = camera;
    cameraCosine_ = std::cos(camera.rotation) * camera.zoom;
    cameraSine_ = std::sin(camera.rotation) * camera.zoom;
    UpdateOutputSize(nullptr);
    CheckSDL(SDL_SetRenderClipRect(renderer_.get(), nullptr));
    Clear(clearColor);
}

void SDLRenderBackend::UpdateOutputSize(const Texture* target) {
    CheckSDL(SDL_GetCurrentRenderOutputSize(renderer_.get(), &pixelWidth_, &pixelHeight_));
    int width = pixelWidth_;
    int height = pixelHeight_;
    if (target == nullptr) {
        CheckSDL(SDL_GetWindowSize(window_, &width, &height));
    }
    worldScaleX_ = static_cast<float>(pixelWidth_) / static_cast<float>(std::max(width, 1));
    worldScaleY_ = static_cast<float>(pixelHeight_) / static_cast<float>(std::max(height, 1));
}

void SDLRenderBackend::Clear(Color color) {
    CheckSDL(SDL_SetRenderDrawColor(renderer_.get(), color.red, color.green,
                                   color.blue, color.alpha));
    CheckSDL(SDL_RenderClear(renderer_.get()));
}

void SDLRenderBackend::EndFrame() {
    CheckSDL(SDL_RenderPresent(renderer_.get()));
}

std::unique_ptr<Texture>
SDLRenderBackend::CreateTexture(const TextureSpecification& specification,
              std::span<const std::byte> data) {
    constexpr auto maxInt = static_cast<std::uint32_t>(std::numeric_limits<int>::max());
    if (specification.width == 0U || specification.height == 0U ||
        specification.width > maxInt / 4U || specification.height > maxInt) {
        throw std::invalid_argument("Texture dimensions are invalid");
    }

    const auto pitch = static_cast<int>(specification.width * 4U);
    if (data.size() / specification.height != static_cast<std::size_t>(pitch) ||
        data.size() % specification.height != 0U) {
        throw std::invalid_argument("Texture data must contain RGBA8 pixels");
    }

    TextureHandle texture(
        SDL_CreateTexture(renderer_.get(), SDL_PIXELFORMAT_RGBA32,
                          SDL_TEXTUREACCESS_STATIC, static_cast<int>(specification.width),
                          static_cast<int>(specification.height)),
        SDL_DestroyTexture);
    CheckSDL(texture != nullptr);
    CheckSDL(SDL_UpdateTexture(texture.get(), nullptr, data.data(), pitch));
    CheckSDL(SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_BLEND));
    CheckSDL(SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_NEAREST));
    return std::make_unique<SDLTexture>(std::move(texture), specification, renderer_);
}

std::unique_ptr<Texture> SDLRenderBackend::CreateRenderTarget(
    const TextureSpecification& specification) {
    constexpr auto maxInt = static_cast<std::uint32_t>(std::numeric_limits<int>::max());
    if (specification.width == 0U || specification.height == 0U ||
        specification.width > maxInt || specification.height > maxInt) {
        throw std::invalid_argument("Render target dimensions are invalid");
    }
    TextureHandle texture(
        SDL_CreateTexture(renderer_.get(), SDL_PIXELFORMAT_RGBA32,
                          SDL_TEXTUREACCESS_TARGET, static_cast<int>(specification.width),
                          static_cast<int>(specification.height)),
        SDL_DestroyTexture);
    CheckSDL(texture != nullptr);
    CheckSDL(SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_BLEND));
    CheckSDL(SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_NEAREST));
    return std::make_unique<SDLTexture>(std::move(texture), specification, renderer_);
}

void SDLRenderBackend::SetRenderTarget(const Texture* target) {
    SDL_Texture* handle = target != nullptr ? GetTextureHandle(target, renderer_.get()) : nullptr;
    CheckSDL(SDL_SetRenderTarget(renderer_.get(), handle));
    UpdateOutputSize(target);
    CheckSDL(SDL_SetRenderClipRect(renderer_.get(), nullptr));
}

void SDLRenderBackend::SubmitSprites(std::span<const SpriteCommand> commands) {
    std::size_t first = 0;
    while (first < commands.size()) {
        const Texture* texture = commands[first].texture;
        SDL_Texture* handle = GetTextureHandle(texture, renderer_.get());
        std::size_t last = first;
        for (; last < commands.size() && commands[last].texture == texture; ++last) {
            const SpriteCommand& command = commands[last];
            const float cosine = std::cos(command.rotation);
            const float sine = std::sin(command.rotation);
            const Vec2 right{command.size.x * cosine, command.size.x * sine};
            const Vec2 down{-command.size.y * sine, command.size.y * cosine};
            const Vec2 start{
                command.position.x - right.x * command.origin.x - down.x * command.origin.y,
                command.position.y - right.y * command.origin.x - down.y * command.origin.y,
            };
            AppendQuad(vertices_, WorldPoint(start.x, start.y),
                       WorldPoint(start.x + down.x, start.y + down.y),
                       WorldPoint(start.x + right.x + down.x, start.y + right.y + down.y),
                       WorldPoint(start.x + right.x, start.y + right.y),
                       command.tint, TextureCoordinates(command.source, *texture));
        }
        DrawBatch(handle);
        first = last;
    }
}

void SDLRenderBackend::SubmitLines(std::span<const LineCommand> commands) {
    for (const LineCommand& command : commands) {
        const float dx = command.end.x - command.start.x;
        const float dy = command.end.y - command.start.y;
        const float length = std::hypot(dx, dy);
        if (length <= 0.0F || command.thickness <= 0.0F) {
            continue;
        }

        const float scale = command.thickness / (2.0F * length);
        const float rx = -scale * dy;
        const float ry = scale * dx;
        AppendQuad(vertices_, WorldPoint(command.start.x - rx, command.start.y - ry),
                   WorldPoint(command.start.x + rx, command.start.y + ry),
                   WorldPoint(command.end.x + rx, command.end.y + ry),
                   WorldPoint(command.end.x - rx, command.end.y - ry), command.color);
    }
    DrawBatch(nullptr);
}

void SDLRenderBackend::SubmitScreenQuads(std::span<const ScreenQuadCommand> commands) {
    std::size_t first = 0;
    while (first < commands.size()) {
        const auto& batch = commands[first];
        std::size_t last = first + 1;
        while (last < commands.size() && commands[last].texture == batch.texture &&
               SameRectangle(commands[last].clip, batch.clip) &&
               SameRectangle(commands[last].viewport, batch.viewport)) {
            ++last;
        }

        const Rectangle viewport = batch.viewport;
        const float scaleX = static_cast<float>(pixelWidth_) / viewport.width;
        const float scaleY = static_cast<float>(pixelHeight_) / viewport.height;
        const auto point = [viewport, scaleX, scaleY](float x, float y) {
            return SDL_FPoint{(x - viewport.x) * scaleX, (y - viewport.y) * scaleY};
        };
        const SDL_FPoint clipStart = point(batch.clip.x, batch.clip.y);
        const SDL_FPoint clipEnd =
            point(batch.clip.x + batch.clip.width, batch.clip.y + batch.clip.height);
        const int left = ClipEdge(std::floor(clipStart.x), pixelWidth_);
        const int top = ClipEdge(std::floor(clipStart.y), pixelHeight_);
        const int right = ClipEdge(std::ceil(clipEnd.x), pixelWidth_);
        const int bottom = ClipEdge(std::ceil(clipEnd.y), pixelHeight_);
        if (right > left && bottom > top) {
            const SDL_Rect clip{left, top, right - left, bottom - top};
            CheckSDL(SDL_SetRenderClipRect(renderer_.get(), &clip));
            SDL_Texture* handle = batch.texture
                ? GetTextureHandle(batch.texture, renderer_.get()) : nullptr;

            for (const auto& command : commands.subspan(first, last - first)) {
                const auto [x, y, width, height] = command.bounds;
                const Rectangle uv = batch.texture
                    ? TextureCoordinates(command.source, *batch.texture) : Rectangle{};
                AppendQuad(vertices_, point(x, y), point(x, y + height),
                           point(x + width, y + height), point(x + width, y),
                           command.color, uv);
            }
            DrawBatch(handle);
        }
        first = last;
    }
    CheckSDL(SDL_SetRenderClipRect(renderer_.get(), nullptr));
}

std::string_view SDLRenderBackend::Name() const { return "SDL3 Renderer"; }

SDL_FPoint SDLRenderBackend::WorldPoint(float x, float y) const {
    x -= camera_.position.x;
    y -= camera_.position.y;
    return {static_cast<float>(pixelWidth_) * 0.5F +
                (x * cameraCosine_ + y * cameraSine_) * worldScaleX_,
            static_cast<float>(pixelHeight_) * 0.5F +
                (y * cameraCosine_ - x * cameraSine_) * worldScaleY_};
}

int SDLRenderBackend::ClipEdge(float edge, int size) {
    return static_cast<int>(std::clamp(static_cast<double>(edge), 0.0,
                                       static_cast<double>(size)));
}

void SDLRenderBackend::DrawBatch(SDL_Texture* texture) {
    if (vertices_.empty()) {
        return;
    }

    constexpr std::size_t maxVertices =
        static_cast<std::size_t>(std::numeric_limits<int>::max() / 6) * 6;
    const std::span<const SDL_Vertex> vertices(vertices_);
    for (std::size_t first = 0; first < vertices.size(); first += maxVertices) {
        const auto batch = vertices.subspan(first, std::min(maxVertices, vertices.size() - first));
        CheckSDL(SDL_RenderGeometry(renderer_.get(), texture, batch.data(),
                                    static_cast<int>(batch.size()), nullptr, 0));
    }
    vertices_.clear();
}

std::unique_ptr<RenderBackend> CreateSDLRenderBackend(Window& window) {
    return std::make_unique<SDLRenderBackend>(GetSDLWindowHandle(window));
}

} // namespace detail
} // namespace kirin
