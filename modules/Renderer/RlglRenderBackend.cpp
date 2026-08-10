#include "Renderer/RlglRenderBackend.hpp"

#include <rlgl.h>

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

void RlglRenderBackend::DrawTexture(const Texture& texture, Rectangle source,
                                    Rectangle destination, float rotation, Color tint) {
    const RlglTexture* rlglTexture = dynamic_cast<const RlglTexture*>(&texture);
    if (rlglTexture == nullptr) {
        throw std::invalid_argument("Texture belongs to a different render backend");
    }

    const float radians = rotation * 0.017453292519943295F;
    const float cosine = std::cos(radians);
    const float sine = std::sin(radians);
    const float rightX = destination.width * cosine;
    const float rightY = destination.width * sine;
    const float downX = -destination.height * sine;
    const float downY = destination.height * cosine;

    const float leftTexture = source.x / static_cast<float>(texture.Width());
    const float topTexture = source.y / static_cast<float>(texture.Height());
    const float rightTexture =
        (source.x + source.width) / static_cast<float>(texture.Width());
    const float bottomTexture =
        (source.y + source.height) / static_cast<float>(texture.Height());

    rlSetTexture(rlglTexture->Identifier());
    rlBegin(RL_QUADS);
    SubmitVertex(destination.x, destination.y, leftTexture, topTexture, tint);
    SubmitVertex(destination.x + downX, destination.y + downY, leftTexture, bottomTexture, tint);
    SubmitVertex(destination.x + rightX + downX, destination.y + rightY + downY, rightTexture,
                 bottomTexture, tint);
    SubmitVertex(destination.x + rightX, destination.y + rightY, rightTexture, topTexture, tint);
    rlEnd();
    rlSetTexture(0U);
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

std::string_view RlglRenderBackend::Name() const {
    return "rlgl OpenGL 3.3";
}

} // namespace kirin
