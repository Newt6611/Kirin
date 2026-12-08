#include "UI/UIDrawList.hpp"

#include "Renderer/Renderer.hpp"

#include <stdexcept>

namespace kirin::ui {

void UIDrawList::Clear() {
    commands_.clear();
}

void UIDrawList::AddSolidRectangle(Rect bounds, Rect clip, Rect viewport,
                                  Color color) {
    if (bounds.width <= 0.0F || bounds.height <= 0.0F || clip.width <= 0.0F ||
        clip.height <= 0.0F) {
        return;
    }
    commands_.push_back(UIDrawCommand{
        .bounds = bounds,
        .source = {},
        .clip = clip,
        .viewport = viewport,
        .texture = nullptr,
        .color = color,
    });
}

void UIDrawList::AddTexturedRectangle(
    Rect bounds, Rect source, Rect clip, Rect viewport,
    std::shared_ptr<UITextureSource> texture, Color tint) {
    if (!texture || bounds.width <= 0.0F || bounds.height <= 0.0F ||
        source.width <= 0.0F || source.height <= 0.0F || clip.width <= 0.0F ||
        clip.height <= 0.0F) {
        return;
    }
    commands_.push_back(UIDrawCommand{
        .bounds = bounds,
        .source = source,
        .clip = clip,
        .viewport = viewport,
        .texture = std::move(texture),
        .color = tint,
    });
}

void UIDrawList::Submit(Renderer& renderer) const {
    for (const UIDrawCommand& command : commands_) {
        const Rectangle bounds{
            .x = command.bounds.x,
            .y = command.bounds.y,
            .width = command.bounds.width,
            .height = command.bounds.height,
        };
        const Rectangle clip{
            .x = command.clip.x,
            .y = command.clip.y,
            .width = command.clip.width,
            .height = command.clip.height,
        };
        const Rectangle viewport{
            .x = command.viewport.x,
            .y = command.viewport.y,
            .width = command.viewport.width,
            .height = command.viewport.height,
        };
        if (command.texture) {
            const Texture& texture = command.texture->Resolve(renderer);
            renderer.SubmitTexturedRectangle(
                texture,
                Rectangle{
                    .x = command.source.x,
                    .y = command.source.y,
                    .width = command.source.width,
                    .height = command.source.height,
                },
                bounds, command.color, clip, viewport);
        } else {
            renderer.SubmitSolidRectangle(bounds, command.color, clip, viewport);
        }
    }
}

std::size_t UIDrawList::Size() const {
    return commands_.size();
}

UIPaintContext::UIPaintContext(UIDrawList& drawList, Rect viewport)
    : drawList_(drawList), viewport_(viewport), clips_{viewport} {
}

void UIPaintContext::DrawSolidRectangle(Rect bounds, Color color) {
    drawList_.AddSolidRectangle(bounds, clips_.back(), viewport_, color);
}

void UIPaintContext::DrawTexturedRectangle(
    Rect bounds, Rect source, std::shared_ptr<UITextureSource> texture,
    Color tint) {
    drawList_.AddTexturedRectangle(bounds, source, clips_.back(), viewport_,
                                   std::move(texture), tint);
}

void UIPaintContext::PushClip(Rect clip) {
    clips_.push_back(Intersect(clips_.back(), clip));
}

void UIPaintContext::PopClip() {
    if (clips_.size() <= 1U) {
        throw std::logic_error("Cannot pop the UI viewport clip");
    }
    clips_.pop_back();
}

} // namespace kirin::ui
