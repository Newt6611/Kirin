#include "Renderer/Renderer.hpp"

#include <stdexcept>
#include <utility>

namespace kirin {

Renderer::Renderer(std::unique_ptr<RenderBackend> backend) : backend_(std::move(backend)) {
    if (!backend_) {
        throw std::invalid_argument("Renderer requires a backend");
    }
}

void Renderer::BeginFrame(const Camera2D& camera, Color clearColor) {
    if (frameActive_) {
        throw std::logic_error("Renderer frame has already begun");
    }
    if (camera.zoom <= 0.0F) {
        throw std::invalid_argument("Camera zoom must be greater than zero");
    }

    lineCommands_.clear();
    backend_->BeginFrame(clearColor, camera);
    frameActive_ = true;
}

void Renderer::EndFrame() {
    if (!frameActive_) {
        throw std::logic_error("Renderer frame has not begun");
    }

    if (!lineCommands_.empty()) {
        backend_->SubmitLines(lineCommands_);
    }
    backend_->EndFrame();
    lineCommands_.clear();
    frameActive_ = false;
}

std::unique_ptr<Texture> Renderer::CreateTexture(const TextureSpecification& specification,
                                                 std::span<const std::byte> data) {
    return backend_->CreateTexture(specification, data);
}

void Renderer::DrawSprite(const Texture& texture, Vec2 position, Vec2 size, Color tint) {
    const Rectangle source{0.0F, 0.0F, static_cast<float>(texture.Width()),
                           static_cast<float>(texture.Height())};
    const Rectangle destination{position.x, position.y, size.x, size.y};
    backend_->DrawTexture(texture, source, destination, 0.0F, tint);
}

void Renderer::SubmitLine(Vec2 start, Vec2 end, float thickness, Color color) {
    if (!frameActive_) {
        throw std::logic_error("Line commands must be submitted inside a frame");
    }
    if (thickness <= 0.0F) {
        return;
    }
    lineCommands_.push_back(LineCommand{
        .start = start,
        .end = end,
        .thickness = thickness,
        .color = color,
    });
}

std::string_view Renderer::BackendName() const {
    return backend_->Name();
}

} // namespace kirin
