#pragma once

#include "Events/Event.hpp"
#include "UI/Geometry.hpp"
#include "UI/Theme.hpp"
#include "UI/UIDrawList.hpp"
#include "UI/Widget.hpp"

#include <vector>

namespace kirin {

class Renderer;

namespace ui {

class UISurface {
  public:
    UISurface() = default;
    ~UISurface();
    UISurface(const UISurface&) = delete;
    UISurface& operator=(const UISurface&) = delete;
    UISurface(UISurface&&) = delete;
    UISurface& operator=(UISurface&&) = delete;

    void SetRoot(WidgetPtr root);
    void SetTheme(Theme theme);
    const Theme& GetTheme() const;
    Widget* Root() const;
    void Resize(Size viewportSize);
    void UpdateLayout();
    void Paint(Renderer& renderer);
    bool HandleEvent(const Event& event);
    Widget* FocusedWidget() const;

  private:
    friend class Widget;

    void RequestLayout();
    void RequestPaint();
    void SetFocus(Widget* widget);
    void CapturePointer(Widget* widget);
    void ReleasePointer(Widget* widget);
    void OnWidgetDetached(Widget& widget);
    std::vector<Widget*> HitTest(Vec2 position);
    std::vector<Widget*> RouteTo(Widget* widget) const;
    bool Dispatch(UIEvent& event, const std::vector<Widget*>& route);
    void UpdateHover(Vec2 position);

    WidgetPtr root_;
    Theme theme_;
    Size viewportSize_{};
    UIDrawList drawList_;
    Widget* focusedWidget_{nullptr};
    Widget* capturedWidget_{nullptr};
    Widget* hoveredWidget_{nullptr};
    Vec2 pointerPosition_{};
    bool layoutDirty_{true};
    bool paintDirty_{true};
};

} // namespace ui
} // namespace kirin
