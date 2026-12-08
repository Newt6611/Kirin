#include "UI/Widget.hpp"

#include "UI/UIDrawList.hpp"
#include "UI/UIEvent.hpp"
#include "UI/UISurface.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace kirin::ui {

Widget& Widget::AddChild(WidgetPtr child) {
    if (!child) {
        throw std::invalid_argument("UI child cannot be null");
    }
    if (child->parent_ != nullptr) {
        throw std::invalid_argument("UI child already has a parent");
    }

    child->Attach(surface_, this);
    Widget& result = *child;
    children_.push_back(std::move(child));
    InvalidateLayout();
    return result;
}

Widget* Widget::Parent() const {
    return parent_;
}

const std::vector<WidgetPtr>& Widget::Children() const {
    return children_;
}

Size Widget::Measure(const Constraints& constraints) {
    if (!visible_) {
        desiredSize_ = {};
        layoutDirty_ = false;
        hasMeasured_ = true;
        lastConstraints_ = constraints;
        return desiredSize_;
    }
    if (!layoutDirty_ && hasMeasured_ && lastConstraints_ == constraints) {
        return desiredSize_;
    }

    lastConstraints_ = constraints;
    desiredSize_ = constraints.Constrain(OnMeasure(constraints));
    layoutDirty_ = false;
    hasMeasured_ = true;
    return desiredSize_;
}

void Widget::Arrange(Rect bounds) {
    bounds_ = bounds;
    if (!visible_) {
        return;
    }
    OnArrange(Rect{
        .x = 0.0F,
        .y = 0.0F,
        .width = bounds.width,
        .height = bounds.height,
    });
}

Size Widget::DesiredSize() const {
    return desiredSize_;
}

Rect Widget::Bounds() const {
    return bounds_;
}

Rect Widget::SurfaceBounds() const {
    return surfaceBounds_;
}

void Widget::SetVisible(bool visible) {
    if (visible_ == visible) {
        return;
    }
    visible_ = visible;
    InvalidateLayout();
}

bool Widget::IsVisible() const {
    return visible_;
}

bool Widget::IsFocused() const {
    return surface_ != nullptr && surface_->FocusedWidget() == this;
}

void Widget::InvalidateLayout() {
    const bool wasDirty = layoutDirty_;
    layoutDirty_ = true;
    paintDirty_ = true;
    if (surface_ != nullptr) {
        surface_->RequestLayout();
    }
    if (!wasDirty && parent_ != nullptr) {
        parent_->InvalidateLayout();
    }
}

void Widget::InvalidatePaint() {
    paintDirty_ = true;
    if (surface_ != nullptr) {
        surface_->RequestPaint();
    }
}

Size Widget::OnMeasure(const Constraints& constraints) {
    Size result{};
    for (const WidgetPtr& child : children_) {
        const Size childSize = child->Measure(constraints);
        result.width = std::max(result.width, childSize.width);
        result.height = std::max(result.height, childSize.height);
    }
    return constraints.Constrain(result);
}

void Widget::OnArrange(Rect contentBounds) {
    for (const WidgetPtr& child : children_) {
        child->Arrange(contentBounds);
    }
}

void Widget::OnPaint(UIPaintContext& context, Rect bounds) {
}

void Widget::OnEvent(UIEvent& event) {
}

bool Widget::ClipsChildren() const {
    return false;
}

Widget* Widget::FirstChild() const {
    if (children_.empty()) {
        return nullptr;
    }
    return children_.front().get();
}

void Widget::SetHitTestVisible(bool visible) {
    hitTestVisible_ = visible;
}

void Widget::SetFocusable(bool focusable) {
    focusable_ = focusable;
}

void Widget::RequestFocus() {
    if (surface_ != nullptr && focusable_) {
        surface_->SetFocus(this);
    }
}

void Widget::CapturePointer() {
    if (surface_ != nullptr) {
        surface_->CapturePointer(this);
    }
}

void Widget::ReleasePointer() {
    if (surface_ != nullptr) {
        surface_->ReleasePointer(this);
    }
}

bool Widget::ContainsSurfacePoint(Vec2 point) const {
    return surfaceBounds_.Contains(point);
}

const Theme& Widget::GetTheme() const {
    if (surface_ == nullptr) {
        throw std::logic_error("Widget is not attached to a UI surface");
    }
    return surface_->GetTheme();
}

void Widget::Attach(UISurface* surface, Widget* parent) {
    if (surface_ != nullptr && surface_ != surface) {
        surface_->OnWidgetDetached(*this);
    }
    surface_ = surface;
    parent_ = parent;
    for (const WidgetPtr& child : children_) {
        child->Attach(surface, this);
    }
}

void Widget::Paint(UIPaintContext& context) {
    if (!visible_) {
        return;
    }

    OnPaint(context, surfaceBounds_);
    if (ClipsChildren()) {
        context.PushClip(surfaceBounds_);
    }
    for (const WidgetPtr& child : children_) {
        child->Paint(context);
    }
    if (ClipsChildren()) {
        context.PopClip();
    }
    paintDirty_ = false;
}

bool Widget::HitTest(Vec2 point, std::vector<Widget*>& route) {
    if (!visible_ || !surfaceBounds_.Contains(point)) {
        return false;
    }

    const std::size_t routeSize = route.size();
    route.push_back(this);
    for (std::vector<WidgetPtr>::reverse_iterator child = children_.rbegin();
         child != children_.rend(); ++child) {
        if ((*child)->HitTest(point, route)) {
            return true;
        }
    }
    if (hitTestVisible_) {
        return true;
    }

    route.resize(routeSize);
    return false;
}

void Widget::DispatchEvent(UIEvent& event) {
    OnEvent(event);
}

void Widget::UpdateSurfaceBounds(Vec2 parentPosition) {
    surfaceBounds_ = Rect{
        .x = parentPosition.x + bounds_.x,
        .y = parentPosition.y + bounds_.y,
        .width = bounds_.width,
        .height = bounds_.height,
    };
    const Vec2 childOrigin{surfaceBounds_.x, surfaceBounds_.y};
    for (const WidgetPtr& child : children_) {
        child->UpdateSurfaceBounds(childOrigin);
    }
}

bool Widget::IsDescendantOf(const Widget& ancestor) const {
    const Widget* current = this;
    while (current != nullptr) {
        if (current == &ancestor) {
            return true;
        }
        current = current->parent_;
    }
    return false;
}

} // namespace kirin::ui
