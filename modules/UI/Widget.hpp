#pragma once

#include "Math/Math.hpp"
#include "UI/Geometry.hpp"

#include <memory>
#include <vector>

namespace kirin::ui {

class UIEvent;
class UIPaintContext;
class UISurface;
struct Theme;
class Widget;

using WidgetPtr = std::unique_ptr<Widget>;

class Widget {
  public:
    Widget() = default;
    virtual ~Widget() = default;
    Widget(const Widget&) = delete;
    Widget& operator=(const Widget&) = delete;
    Widget(Widget&&) = delete;
    Widget& operator=(Widget&&) = delete;

    Widget& AddChild(WidgetPtr child);
    Widget* Parent() const;
    const std::vector<WidgetPtr>& Children() const;

    Size Measure(const Constraints& constraints);
    void Arrange(Rect bounds);
    Size DesiredSize() const;
    Rect Bounds() const;
    Rect SurfaceBounds() const;

    void SetVisible(bool visible);
    bool IsVisible() const;
    bool IsFocused() const;

    void InvalidateLayout();
    void InvalidatePaint();

  protected:
    virtual Size OnMeasure(const Constraints& constraints);
    virtual void OnArrange(Rect contentBounds);
    virtual void OnPaint(UIPaintContext& context, Rect bounds);
    virtual void OnEvent(UIEvent& event);
    virtual bool ClipsChildren() const;

    Widget* FirstChild() const;
    void SetHitTestVisible(bool visible);
    void SetFocusable(bool focusable);
    void RequestFocus();
    void CapturePointer();
    void ReleasePointer();
    bool ContainsSurfacePoint(Vec2 point) const;
    const Theme& GetTheme() const;

  private:
    friend class UISurface;

    void Attach(UISurface* surface, Widget* parent);
    void Paint(UIPaintContext& context);
    bool HitTest(Vec2 point, std::vector<Widget*>& route);
    void DispatchEvent(UIEvent& event);
    void UpdateSurfaceBounds(Vec2 parentPosition);
    bool IsDescendantOf(const Widget& ancestor) const;

    UISurface* surface_{nullptr};
    Widget* parent_{nullptr};
    std::vector<WidgetPtr> children_;
    Constraints lastConstraints_{};
    Size desiredSize_{};
    Rect bounds_{};
    Rect surfaceBounds_{};
    bool layoutDirty_{true};
    bool paintDirty_{true};
    bool hasMeasured_{false};
    bool visible_{true};
    bool hitTestVisible_{false};
    bool focusable_{false};
};

} // namespace kirin::ui
