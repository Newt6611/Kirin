#include "UI/UISurface.hpp"

#include "Renderer/Renderer.hpp"
#include "UI/UIEvent.hpp"

#include <algorithm>
#include <utility>

namespace kirin::ui {

UISurface::~UISurface() {
    if (root_) {
        root_->Attach(nullptr, nullptr);
    }
}

void UISurface::SetRoot(WidgetPtr root) {
    if (root_) {
        root_->Attach(nullptr, nullptr);
    }
    root_ = std::move(root);
    if (root_) {
        root_->Attach(this, nullptr);
    }
    layoutDirty_ = true;
    paintDirty_ = true;
}

void UISurface::SetTheme(Theme theme) {
    theme_ = std::move(theme);
    RequestLayout();
}

const Theme& UISurface::GetTheme() const {
    return theme_;
}

Widget* UISurface::Root() const {
    return root_.get();
}

void UISurface::Resize(Size viewportSize) {
    if (viewportSize_ == viewportSize) {
        return;
    }
    viewportSize_ = viewportSize;
    RequestLayout();
}

void UISurface::UpdateLayout() {
    if (!root_ || !layoutDirty_) {
        return;
    }

    root_->Measure(Constraints::Tight(viewportSize_));
    root_->Arrange(Rect{
        .x = 0.0F,
        .y = 0.0F,
        .width = viewportSize_.width,
        .height = viewportSize_.height,
    });
    root_->UpdateSurfaceBounds({});
    layoutDirty_ = false;
    paintDirty_ = true;
}

void UISurface::Paint(Renderer& renderer) {
    UpdateLayout();
    if (!root_) {
        return;
    }

    if (paintDirty_) {
        drawList_.Clear();
        UIPaintContext context(
            drawList_,
            Rect{
                .x = 0.0F,
                .y = 0.0F,
                .width = viewportSize_.width,
                .height = viewportSize_.height,
            });
        root_->Paint(context);
        paintDirty_ = false;
    }
    drawList_.Submit(renderer);
}

bool UISurface::HandleEvent(const Event& event) {
    if (const WindowResizeEvent* resize = std::get_if<WindowResizeEvent>(&event)) {
        Resize(Size{
            .width = static_cast<float>(resize->width),
            .height = static_cast<float>(resize->height),
        });
        return false;
    }

    UpdateLayout();
    UIEvent uiEvent(UIEventType::PointerMove);
    std::vector<Widget*> route;

    if (const MouseMovedEvent* moved = std::get_if<MouseMovedEvent>(&event)) {
        pointerPosition_ = {moved->x, moved->y};
        UpdateHover(pointerPosition_);
        uiEvent = UIEvent(UIEventType::PointerMove);
        uiEvent.SetPosition(pointerPosition_);
        route = capturedWidget_ != nullptr ? RouteTo(capturedWidget_)
                                           : HitTest(pointerPosition_);
        return Dispatch(uiEvent, route);
    }

    if (const MouseButtonPressedEvent* pressed =
            std::get_if<MouseButtonPressedEvent>(&event)) {
        if (pressed->position) {
            pointerPosition_ = {pressed->position->x, pressed->position->y};
            UpdateHover(pointerPosition_);
        }
        uiEvent = UIEvent(UIEventType::PointerDown);
        uiEvent.SetPosition(pointerPosition_);
        uiEvent.SetButton(pressed->button);
        route = capturedWidget_ != nullptr ? RouteTo(capturedWidget_)
                                           : HitTest(pointerPosition_);
        return Dispatch(uiEvent, route);
    }

    if (const MouseButtonReleasedEvent* released =
            std::get_if<MouseButtonReleasedEvent>(&event)) {
        if (released->position) {
            pointerPosition_ = {released->position->x, released->position->y};
            UpdateHover(pointerPosition_);
        }
        uiEvent = UIEvent(UIEventType::PointerUp);
        uiEvent.SetPosition(pointerPosition_);
        uiEvent.SetButton(released->button);
        route = capturedWidget_ != nullptr ? RouteTo(capturedWidget_)
                                           : HitTest(pointerPosition_);
        return Dispatch(uiEvent, route);
    }

    if (const MouseScrolledEvent* scrolled =
            std::get_if<MouseScrolledEvent>(&event)) {
        uiEvent = UIEvent(UIEventType::PointerScroll);
        uiEvent.SetPosition(pointerPosition_);
        uiEvent.SetScrollDelta({scrolled->xOffset, scrolled->yOffset});
        return Dispatch(uiEvent, HitTest(pointerPosition_));
    }

    if (const KeyPressedEvent* pressed = std::get_if<KeyPressedEvent>(&event)) {
        uiEvent = UIEvent(UIEventType::KeyDown);
        uiEvent.SetKeyboardKey(pressed->key);
        return Dispatch(uiEvent, RouteTo(focusedWidget_));
    }

    if (const KeyReleasedEvent* released = std::get_if<KeyReleasedEvent>(&event)) {
        uiEvent = UIEvent(UIEventType::KeyUp);
        uiEvent.SetKeyboardKey(released->key);
        return Dispatch(uiEvent, RouteTo(focusedWidget_));
    }

    return false;
}

Widget* UISurface::FocusedWidget() const {
    return focusedWidget_;
}

void UISurface::RequestLayout() {
    layoutDirty_ = true;
    paintDirty_ = true;
}

void UISurface::RequestPaint() {
    paintDirty_ = true;
}

void UISurface::SetFocus(Widget* widget) {
    if (focusedWidget_ == widget) {
        return;
    }

    Widget* previous = focusedWidget_;
    focusedWidget_ = widget;
    if (previous != nullptr) {
        UIEvent lost(UIEventType::FocusLost);
        previous->DispatchEvent(lost);
    }
    if (focusedWidget_ != nullptr) {
        UIEvent gained(UIEventType::FocusGained);
        focusedWidget_->DispatchEvent(gained);
    }
}

void UISurface::CapturePointer(Widget* widget) {
    capturedWidget_ = widget;
}

void UISurface::ReleasePointer(Widget* widget) {
    if (capturedWidget_ == widget) {
        capturedWidget_ = nullptr;
    }
}

void UISurface::OnWidgetDetached(Widget& widget) {
    if (focusedWidget_ != nullptr && focusedWidget_->IsDescendantOf(widget)) {
        focusedWidget_ = nullptr;
    }
    if (capturedWidget_ != nullptr && capturedWidget_->IsDescendantOf(widget)) {
        capturedWidget_ = nullptr;
    }
    if (hoveredWidget_ != nullptr && hoveredWidget_->IsDescendantOf(widget)) {
        hoveredWidget_ = nullptr;
    }
}

std::vector<Widget*> UISurface::HitTest(Vec2 position) {
    std::vector<Widget*> route;
    if (root_) {
        static_cast<void>(root_->HitTest(position, route));
    }
    return route;
}

std::vector<Widget*> UISurface::RouteTo(Widget* widget) const {
    std::vector<Widget*> route;
    Widget* current = widget;
    while (current != nullptr) {
        route.push_back(current);
        current = current->parent_;
    }
    std::ranges::reverse(route);
    return route;
}

bool UISurface::Dispatch(UIEvent& event, const std::vector<Widget*>& route) {
    if (route.empty()) {
        return false;
    }

    event.SetPhase(UIEventPhase::Capture);
    for (std::size_t index = 0U; index + 1U < route.size(); ++index) {
        route[index]->DispatchEvent(event);
        if (event.IsPropagationStopped()) {
            return event.IsHandled();
        }
    }

    event.SetPhase(UIEventPhase::Target);
    route.back()->DispatchEvent(event);
    if (event.IsPropagationStopped()) {
        return event.IsHandled();
    }

    event.SetPhase(UIEventPhase::Bubble);
    for (std::size_t index = route.size() - 1U; index > 0U; --index) {
        route[index - 1U]->DispatchEvent(event);
        if (event.IsPropagationStopped()) {
            break;
        }
    }
    return event.IsHandled();
}

void UISurface::UpdateHover(Vec2 position) {
    const std::vector<Widget*> route = HitTest(position);
    Widget* nextHovered = route.empty() ? nullptr : route.back();
    if (nextHovered == hoveredWidget_) {
        return;
    }

    if (hoveredWidget_ != nullptr) {
        UIEvent leave(UIEventType::PointerLeave);
        leave.SetPosition(position);
        hoveredWidget_->DispatchEvent(leave);
    }
    hoveredWidget_ = nextHovered;
    if (hoveredWidget_ != nullptr) {
        UIEvent enter(UIEventType::PointerEnter);
        enter.SetPosition(position);
        hoveredWidget_->DispatchEvent(enter);
    }
}

} // namespace kirin::ui
