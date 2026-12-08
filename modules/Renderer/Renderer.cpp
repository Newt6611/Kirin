#include "Renderer/Renderer.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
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
    spriteCommands_.clear();
    screenQuadCommands_.clear();
    backend_->BeginFrame(clearColor, camera);
    frameActive_ = true;
}

void Renderer::EndFrame() {
    if (!frameActive_) {
        throw std::logic_error("Renderer frame has not begun");
    }

    if (renderTarget_ != nullptr) {
        throw std::logic_error("End the render target pass before ending the frame");
    }
    Flush();
    backend_->EndFrame();
    frameActive_ = false;
}

void Renderer::Flush() {
    if (!spriteCommands_.empty()) {
        std::stable_sort(spriteCommands_.begin(), spriteCommands_.end(),
                         [](const SpriteCommand& left,
                            const SpriteCommand& right) {
                             return left.layer < right.layer;
                         });
        backend_->SubmitSprites(spriteCommands_);
    }
    if (!lineCommands_.empty()) {
        backend_->SubmitLines(lineCommands_);
    }
    if (!screenQuadCommands_.empty()) {
        backend_->SubmitScreenQuads(screenQuadCommands_);
    }
    spriteCommands_.clear();
    lineCommands_.clear();
    screenQuadCommands_.clear();
}

std::unique_ptr<Texture> Renderer::CreateTexture(const TextureSpecification& specification,
                                                 std::span<const std::byte> data) {
    return backend_->CreateTexture(specification, data);
}

std::unique_ptr<Texture> Renderer::CreateRenderTarget(const TextureSpecification& specification) {
    return backend_->CreateRenderTarget(specification);
}

void Renderer::BeginRenderTarget(const Texture& target, Color clearColor) {
    if (!frameActive_ || renderTarget_ != nullptr) {
        throw std::logic_error("A render target pass requires an active frame and cannot be nested");
    }
    Flush();
    backend_->SetRenderTarget(&target);
    renderTarget_ = &target;
    backend_->Clear(clearColor);
}

void Renderer::EndRenderTarget() {
    if (renderTarget_ == nullptr) {
        throw std::logic_error("There is no active render target pass");
    }
    Flush();
    backend_->SetRenderTarget(nullptr);
    renderTarget_ = nullptr;
}

void Renderer::SubmitSprite(const SpriteCommand& command) {
    if (!frameActive_) {
        throw std::logic_error("Sprite commands must be submitted inside a frame");
    }
    if (renderTarget_ != nullptr && command.texture == renderTarget_) {
        throw std::logic_error("Cannot sample the active render target");
    }
    if (command.texture == nullptr) {
        throw std::invalid_argument("Sprite command requires a texture");
    }
    if (command.source.width <= 0.0F || command.source.height <= 0.0F ||
        command.size.x <= 0.0F || command.size.y <= 0.0F) {
        return;
    }

    spriteCommands_.push_back(command);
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

void Renderer::DrawLine(Vec2 start, Vec2 end, float thickness, Color color) {
    SubmitLine(start, end, thickness, color);
}

void Renderer::DrawRectangle(Rectangle bounds, float thickness, Color color) {
    if (!frameActive_) {
        throw std::logic_error("Rectangles must be drawn inside a frame");
    }
    if (!(bounds.width > 0.0F && bounds.height > 0.0F && thickness > 0.0F)) {
        return;
    }

    const Vec2 topLeft{bounds.x, bounds.y};
    const Vec2 topRight{bounds.x + bounds.width, bounds.y};
    const Vec2 bottomRight{topRight.x, bounds.y + bounds.height};
    const Vec2 bottomLeft{bounds.x, bottomRight.y};
    SubmitLine(topLeft, topRight, thickness, color);
    SubmitLine(topRight, bottomRight, thickness, color);
    SubmitLine(bottomRight, bottomLeft, thickness, color);
    SubmitLine(bottomLeft, topLeft, thickness, color);
}

void Renderer::DrawCircle(Vec2 center, float radius, float thickness, Color color,
                          std::size_t segments) {
    if (!frameActive_) {
        throw std::logic_error("Circles must be drawn inside a frame");
    }
    if (segments < 3U) {
        throw std::invalid_argument("Circle requires at least three segments");
    }
    if (!(radius > 0.0F && thickness > 0.0F)) {
        return;
    }

    const float step = 2.0F * std::numbers::pi_v<float> / static_cast<float>(segments);
    const Vec2 first{center.x + radius, center.y};
    Vec2 previous = first;
    for (std::size_t index = 1; index < segments; ++index) {
        const float angle = step * static_cast<float>(index);
        const Vec2 next{center.x + radius * std::cos(angle),
                        center.y + radius * std::sin(angle)};
        SubmitLine(previous, next, thickness, color);
        previous = next;
    }
    SubmitLine(previous, first, thickness, color);
}

void Renderer::SubmitSolidRectangle(Rectangle bounds, Color color, Rectangle clip,
                                    Rectangle viewport) {
    if (!frameActive_) {
        throw std::logic_error(
            "Solid rectangle commands must be submitted inside a frame");
    }
    if (bounds.width <= 0.0F || bounds.height <= 0.0F || clip.width <= 0.0F ||
        clip.height <= 0.0F || viewport.width <= 0.0F ||
        viewport.height <= 0.0F) {
        return;
    }

    screenQuadCommands_.push_back(ScreenQuadCommand{
        .bounds = bounds,
        .source = {},
        .clip = clip,
        .viewport = viewport,
        .texture = nullptr,
        .color = color,
    });
}

void Renderer::SubmitTexturedRectangle(const Texture& texture, Rectangle source,
                                       Rectangle bounds, Color tint, Rectangle clip,
                                       Rectangle viewport) {
    if (!frameActive_) {
        throw std::logic_error(
            "Textured rectangle commands must be submitted inside a frame");
    }
    if (&texture == renderTarget_) {
        throw std::logic_error("Cannot sample the active render target");
    }
    if (source.width <= 0.0F || source.height <= 0.0F || bounds.width <= 0.0F ||
        bounds.height <= 0.0F || clip.width <= 0.0F || clip.height <= 0.0F ||
        viewport.width <= 0.0F || viewport.height <= 0.0F) {
        return;
    }

    screenQuadCommands_.push_back(ScreenQuadCommand{
        .bounds = bounds,
        .source = source,
        .clip = clip,
        .viewport = viewport,
        .texture = &texture,
        .color = tint,
    });
}

std::string_view Renderer::BackendName() const {
    return backend_->Name();
}

} // namespace kirin
