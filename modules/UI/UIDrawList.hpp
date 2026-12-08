#pragma once

#include "Renderer/RenderBackend.hpp"
#include "UI/Geometry.hpp"

#include <memory>
#include <vector>

namespace kirin {

class Renderer;
class Texture;

namespace ui {

class UITextureSource {
  public:
    virtual ~UITextureSource() = default;
    virtual const Texture& Resolve(Renderer& renderer) = 0;
};

struct UIDrawCommand {
    Rect bounds;
    Rect source;
    Rect clip;
    Rect viewport;
    std::shared_ptr<UITextureSource> texture;
    Color color{};
};

class UIDrawList {
  public:
    void Clear();
    void AddSolidRectangle(Rect bounds, Rect clip, Rect viewport, Color color);
    void AddTexturedRectangle(Rect bounds, Rect source, Rect clip, Rect viewport,
                              std::shared_ptr<UITextureSource> texture, Color tint);
    void Submit(Renderer& renderer) const;
    std::size_t Size() const;

  private:
    std::vector<UIDrawCommand> commands_;
};

class UIPaintContext {
  public:
    UIPaintContext(UIDrawList& drawList, Rect viewport);

    void DrawSolidRectangle(Rect bounds, Color color);
    void DrawTexturedRectangle(Rect bounds, Rect source,
                               std::shared_ptr<UITextureSource> texture,
                               Color tint);
    void PushClip(Rect clip);
    void PopClip();

  private:
    UIDrawList& drawList_;
    Rect viewport_;
    std::vector<Rect> clips_;
};

} // namespace ui
} // namespace kirin
