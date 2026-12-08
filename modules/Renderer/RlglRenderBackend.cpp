#include "Renderer/RlglRenderBackend.hpp"

#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace kirin {
namespace {

class RlglTexture final : public Texture {
  public:
    RlglTexture(unsigned int identifier, std::uint32_t width, std::uint32_t height)
        : identifier_(identifier), width_(width), height_(height) {
    }

    ~RlglTexture() override {
        rlUnloadTexture(identifier_);
    }

    std::uint32_t Width() const override {
        return width_;
    }

    std::uint32_t Height() const override {
        return height_;
    }

    unsigned int Identifier() const {
        return identifier_;
    }

  private:
    unsigned int identifier_{};
    std::uint32_t width_{};
    std::uint32_t height_{};
};

void SubmitVertex(float x, float y, float textureX, float textureY, Color color) {
    rlColor4ub(color.red, color.green, color.blue, color.alpha);
    rlTexCoord2f(textureX, textureY);
    rlVertex2f(x, y);
}

bool SameRectangle(Rectangle left, Rectangle right) {
    return left.x == right.x && left.y == right.y && left.width == right.width &&
           left.height == right.height;
}

} // namespace

RlglRenderBackend::RlglRenderBackend(std::unique_ptr<OpenGLContext> context)
    : context_(std::move(context)) {
    if (!context_) {
        throw std::invalid_argument("RlglRenderBackend requires an OpenGL context");
    }
    context_->MakeCurrent();
    rlLoadExtensions(context_->FunctionLoader());
    rlglInit(static_cast<int>(context_->Width()), static_cast<int>(context_->Height()));
}

RlglRenderBackend::~RlglRenderBackend() {
    context_->MakeCurrent();
    rlDrawRenderBatchActive();
    rlglClose();
}

void RlglRenderBackend::BeginFrame(Color clearColor, const Camera2D& camera) {
    context_->MakeCurrent();

    const int width = static_cast<int>(context_->Width());
    const int height = static_cast<int>(context_->Height());
    rlSetFramebufferWidth(width);
    rlSetFramebufferHeight(height);
    rlViewport(0, 0, width, height);

    rlMatrixMode(RL_PROJECTION);
    rlLoadIdentity();
    const double halfWidth = static_cast<double>(width) * 0.5;
    const double halfHeight = static_cast<double>(height) * 0.5;
    rlOrtho(-halfWidth, halfWidth, halfHeight, -halfHeight, -1.0, 1.0);
    rlMatrixMode(RL_MODELVIEW);
    rlLoadIdentity();
    rlScalef(camera.zoom, camera.zoom, 1.0F);
    constexpr float radiansToDegrees = 57.29577951308232F;
    rlRotatef(-(camera.rotation * radiansToDegrees), 0.0F, 0.0F, 1.0F);
    rlTranslatef(-camera.position.x, -camera.position.y, 0.0F);

    rlClearColor(clearColor.red, clearColor.green, clearColor.blue, clearColor.alpha);
    rlClearScreenBuffers();
}

void RlglRenderBackend::EndFrame() {
    rlDrawRenderBatchActive();
    context_->SwapBuffers();
}

std::unique_ptr<Texture>
RlglRenderBackend::CreateTexture(const TextureSpecification& specification,
                                 std::span<const std::byte> data) {
    if (specification.width == 0U || specification.height == 0U ||
        specification.width > static_cast<std::uint32_t>(std::numeric_limits<int>::max()) ||
        specification.height > static_cast<std::uint32_t>(std::numeric_limits<int>::max())) {
        throw std::invalid_argument("Texture dimensions are invalid");
    }

    const std::size_t expectedSize = static_cast<std::size_t>(specification.width) *
                                     static_cast<std::size_t>(specification.height) * 4U;
    if (data.size() != expectedSize) {
        throw std::invalid_argument("Texture data must contain RGBA8 pixels");
    }

    const unsigned int identifier =
        rlLoadTexture(data.data(), static_cast<int>(specification.width),
                      static_cast<int>(specification.height),
                      RL_PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, 1);
    if (identifier == 0U) {
        throw std::runtime_error("rlgl failed to create texture");
    }
    return std::make_unique<RlglTexture>(identifier, specification.width, specification.height);
}

void RlglRenderBackend::SubmitSprites(std::span<const SpriteCommand> commands) {
    std::size_t first = 0U;
    while (first < commands.size()) {
        const Texture* texture = commands[first].texture;
        const RlglTexture* rlglTexture = dynamic_cast<const RlglTexture*>(texture);
        if (rlglTexture == nullptr) {
            throw std::invalid_argument(
                "Sprite texture belongs to a different render backend");
        }

        std::size_t last = first + 1U;
        while (last < commands.size() && commands[last].texture == texture) {
            ++last;
        }

        rlSetTexture(rlglTexture->Identifier());
        rlBegin(RL_QUADS);
        for (std::size_t index = first; index < last; ++index) {
            const SpriteCommand& command = commands[index];
            const float cosine = std::cos(command.rotation);
            const float sine = std::sin(command.rotation);
            const Vec2 right{
                .x = command.size.x * cosine,
                .y = command.size.x * sine,
            };
            const Vec2 down{
                .x = -command.size.y * sine,
                .y = command.size.y * cosine,
            };
            const Vec2 topLeft{
                .x = command.position.x - (right.x * command.origin.x) -
                     (down.x * command.origin.y),
                .y = command.position.y - (right.y * command.origin.x) -
                     (down.y * command.origin.y),
            };

            const float textureLeft =
                command.source.x / static_cast<float>(texture->Width());
            const float textureTop =
                command.source.y / static_cast<float>(texture->Height());
            const float textureRight =
                (command.source.x + command.source.width) /
                static_cast<float>(texture->Width());
            const float textureBottom =
                (command.source.y + command.source.height) /
                static_cast<float>(texture->Height());

            SubmitVertex(topLeft.x, topLeft.y, textureLeft, textureTop,
                         command.tint);
            SubmitVertex(topLeft.x + down.x, topLeft.y + down.y, textureLeft,
                         textureBottom, command.tint);
            SubmitVertex(topLeft.x + right.x + down.x,
                         topLeft.y + right.y + down.y, textureRight,
                         textureBottom, command.tint);
            SubmitVertex(topLeft.x + right.x, topLeft.y + right.y, textureRight,
                         textureTop, command.tint);
        }
        rlEnd();
        rlSetTexture(0U);
        first = last;
    }
}

void RlglRenderBackend::SubmitLines(std::span<const LineCommand> commands) {
    rlSetTexture(rlGetTextureIdDefault());
    rlBegin(RL_QUADS);
    for (const LineCommand& command : commands) {
        const float differenceX = command.end.x - command.start.x;
        const float differenceY = command.end.y - command.start.y;
        const float length =
            std::sqrt((differenceX * differenceX) + (differenceY * differenceY));
        if (length <= 0.0F || command.thickness <= 0.0F) {
            continue;
        }

        const float scale = command.thickness / (2.0F * length);
        const float radiusX = -scale * differenceY;
        const float radiusY = scale * differenceX;

        SubmitVertex(command.start.x - radiusX, command.start.y - radiusY, 0.0F,
                     0.0F, command.color);
        SubmitVertex(command.start.x + radiusX, command.start.y + radiusY, 0.0F,
                     1.0F, command.color);
        SubmitVertex(command.end.x + radiusX, command.end.y + radiusY, 1.0F, 1.0F,
                     command.color);
        SubmitVertex(command.end.x - radiusX, command.end.y - radiusY, 1.0F, 0.0F,
                     command.color);
    }
    rlEnd();
    rlSetTexture(0U);
}

void RlglRenderBackend::SubmitScreenQuads(
    std::span<const ScreenQuadCommand> commands) {
    if (commands.empty()) {
        return;
    }

    rlDrawRenderBatchActive();
    const int framebufferWidth = static_cast<int>(context_->Width());
    const int framebufferHeight = static_cast<int>(context_->Height());

    std::size_t first = 0U;
    while (first < commands.size()) {
        const Rectangle clip = commands[first].clip;
        const Rectangle viewport = commands[first].viewport;
        const Texture* texture = commands[first].texture;
        std::size_t last = first + 1U;
        while (last < commands.size() && SameRectangle(commands[last].clip, clip) &&
               SameRectangle(commands[last].viewport, viewport) &&
               commands[last].texture == texture) {
            ++last;
        }

        const float scaleX = static_cast<float>(framebufferWidth) / viewport.width;
        const float scaleY = static_cast<float>(framebufferHeight) / viewport.height;
        rlMatrixMode(RL_PROJECTION);
        rlLoadIdentity();
        rlOrtho(static_cast<double>(viewport.x),
                static_cast<double>(viewport.x + viewport.width),
                static_cast<double>(viewport.y + viewport.height),
                static_cast<double>(viewport.y), -1.0, 1.0);
        rlMatrixMode(RL_MODELVIEW);
        rlLoadIdentity();

        const int clipLeft = std::clamp(
            static_cast<int>(std::floor((clip.x - viewport.x) * scaleX)), 0,
            framebufferWidth);
        const int clipTop = std::clamp(
            static_cast<int>(std::floor((clip.y - viewport.y) * scaleY)), 0,
            framebufferHeight);
        const int clipRight =
            std::clamp(static_cast<int>(std::ceil(
                           ((clip.x + clip.width) - viewport.x) * scaleX)),
                       0, framebufferWidth);
        const int clipBottom =
            std::clamp(static_cast<int>(std::ceil(
                           ((clip.y + clip.height) - viewport.y) * scaleY)),
                       0, framebufferHeight);
        const int clipWidth = std::max(clipRight - clipLeft, 0);
        const int clipHeight = std::max(clipBottom - clipTop, 0);

        if (clipWidth > 0 && clipHeight > 0) {
            unsigned int textureIdentifier = rlGetTextureIdDefault();
            const RlglTexture* rlglTexture = nullptr;
            if (texture != nullptr) {
                rlglTexture = dynamic_cast<const RlglTexture*>(texture);
                if (rlglTexture == nullptr) {
                    throw std::invalid_argument(
                        "Texture belongs to a different render backend");
                }
                textureIdentifier = rlglTexture->Identifier();
            }

            rlEnableScissorTest();
            rlScissor(clipLeft, framebufferHeight - clipBottom, clipWidth,
                      clipHeight);
            rlSetTexture(textureIdentifier);
            rlBegin(RL_QUADS);
            for (std::size_t index = first; index < last; ++index) {
                const ScreenQuadCommand& command = commands[index];
                const float left = command.bounds.x;
                const float top = command.bounds.y;
                const float right = command.bounds.x + command.bounds.width;
                const float bottom = command.bounds.y + command.bounds.height;

                float textureLeft = 0.0F;
                float textureTop = 0.0F;
                float textureRight = 1.0F;
                float textureBottom = 1.0F;
                if (texture != nullptr) {
                    textureLeft = command.source.x /
                                  static_cast<float>(texture->Width());
                    textureTop = command.source.y /
                                 static_cast<float>(texture->Height());
                    textureRight = (command.source.x + command.source.width) /
                                   static_cast<float>(texture->Width());
                    textureBottom = (command.source.y + command.source.height) /
                                    static_cast<float>(texture->Height());
                }

                SubmitVertex(left, top, textureLeft, textureTop, command.color);
                SubmitVertex(left, bottom, textureLeft, textureBottom,
                             command.color);
                SubmitVertex(right, bottom, textureRight, textureBottom,
                             command.color);
                SubmitVertex(right, top, textureRight, textureTop,
                             command.color);
            }
            rlEnd();
            rlSetTexture(0U);
            rlDisableScissorTest();
        }

        first = last;
    }
}

std::string_view RlglRenderBackend::Name() const {
    return "rlgl OpenGL 3.3";
}

} // namespace kirin
