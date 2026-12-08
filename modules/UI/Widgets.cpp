#include "UI/Widgets.hpp"

#include "UI/UIDrawList.hpp"
#include "UI/UIEvent.hpp"
#include "UI/Theme.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace kirin::ui {

namespace {

void AddOptionalChild(Widget& parent, WidgetPtr child) {
    if (child) {
        parent.AddChild(std::move(child));
    }
}

float TotalSpacing(std::size_t childCount, float spacing) {
    if (childCount < 2U) {
        return 0.0F;
    }
    return static_cast<float>(childCount - 1U) * spacing;
}

} // namespace

LabelWidget::LabelWidget(std::string text, std::optional<Color> color)
    : text_(std::move(text)), color_(color) {
}

void LabelWidget::SetText(std::string text) {
    if (text_ == text) {
        return;
    }
    text_ = std::move(text);
    InvalidateLayout();
}

Size LabelWidget::OnMeasure(const Constraints& constraints) {
    font_ = GetTheme().font;
    if (!font_) {
        throw std::logic_error("Label requires a font in the UI theme");
    }
    layout_ = font_->Layout(text_);
    return constraints.Constrain(layout_.size);
}

void LabelWidget::OnPaint(UIPaintContext& context, Rect bounds) {
    if (!font_) {
        return;
    }
    const Color tint = color_.value_or(GetTheme().textColor);
    for (const GlyphLayout& glyph : layout_.glyphs) {
        context.DrawTexturedRectangle(
            Rect{
                .x = bounds.x + glyph.bounds.x,
                .y = bounds.y + glyph.bounds.y,
                .width = glyph.bounds.width,
                .height = glyph.bounds.height,
            },
            glyph.source, font_, tint);
    }
}

SizedBoxWidget::SizedBoxWidget(Size size, WidgetPtr child) : size_(size) {
    AddOptionalChild(*this, std::move(child));
}

Size SizedBoxWidget::OnMeasure(const Constraints& constraints) {
    const Size result = constraints.Constrain(size_);
    Widget* child = FirstChild();
    if (child != nullptr) {
        child->Measure(Constraints::Tight(result));
    }
    return result;
}

void SizedBoxWidget::OnArrange(Rect contentBounds) {
    Widget* child = FirstChild();
    if (child != nullptr) {
        child->Arrange(contentBounds);
    }
}

PaddingWidget::PaddingWidget(Insets insets, WidgetPtr child) : insets_(insets) {
    if (!child) {
        throw std::invalid_argument("Padding requires a child");
    }
    AddChild(std::move(child));
}

Size PaddingWidget::OnMeasure(const Constraints& constraints) {
    Widget* child = FirstChild();
    const Size childSize = child->Measure(constraints.Deflate(insets_));
    return constraints.Constrain(Size{
        .width = childSize.width + insets_.Horizontal(),
        .height = childSize.height + insets_.Vertical(),
    });
}

void PaddingWidget::OnArrange(Rect contentBounds) {
    FirstChild()->Arrange(Rect{
        .x = insets_.left,
        .y = insets_.top,
        .width = std::max(contentBounds.width - insets_.Horizontal(), 0.0F),
        .height = std::max(contentBounds.height - insets_.Vertical(), 0.0F),
    });
}

CenterWidget::CenterWidget(WidgetPtr child) {
    if (!child) {
        throw std::invalid_argument("Center requires a child");
    }
    AddChild(std::move(child));
}

Size CenterWidget::OnMeasure(const Constraints& constraints) {
    FirstChild()->Measure(Constraints::Loose(
        Size{constraints.maxWidth, constraints.maxHeight}));
    return constraints.Constrain(FirstChild()->DesiredSize());
}

void CenterWidget::OnArrange(Rect contentBounds) {
    const Size childSize = FirstChild()->DesiredSize();
    FirstChild()->Arrange(Rect{
        .x = (contentBounds.width - childSize.width) * 0.5F,
        .y = (contentBounds.height - childSize.height) * 0.5F,
        .width = childSize.width,
        .height = childSize.height,
    });
}

BackgroundWidget::BackgroundWidget(Color color, WidgetPtr child) : color_(color) {
    AddOptionalChild(*this, std::move(child));
}

void BackgroundWidget::SetColor(Color color) {
    color_ = color;
    InvalidatePaint();
}

Size BackgroundWidget::OnMeasure(const Constraints& constraints) {
    Widget* child = FirstChild();
    if (child == nullptr) {
        return constraints.Constrain({});
    }
    return constraints.Constrain(child->Measure(constraints));
}

void BackgroundWidget::OnArrange(Rect contentBounds) {
    Widget* child = FirstChild();
    if (child != nullptr) {
        child->Arrange(contentBounds);
    }
}

void BackgroundWidget::OnPaint(UIPaintContext& context, Rect bounds) {
    context.DrawSolidRectangle(bounds, color_);
}

ClipWidget::ClipWidget(WidgetPtr child) {
    if (!child) {
        throw std::invalid_argument("Clip requires a child");
    }
    AddChild(std::move(child));
}

Size ClipWidget::OnMeasure(const Constraints& constraints) {
    return constraints.Constrain(FirstChild()->Measure(constraints));
}

void ClipWidget::OnArrange(Rect contentBounds) {
    FirstChild()->Arrange(contentBounds);
}

bool ClipWidget::ClipsChildren() const {
    return true;
}

ColumnWidget::ColumnWidget(float spacing) : spacing_(spacing) {
    if (spacing < 0.0F) {
        throw std::invalid_argument("Column spacing cannot be negative");
    }
}

Size ColumnWidget::OnMeasure(const Constraints& constraints) {
    Size result{};
    const Constraints childConstraints{
        .minWidth = 0.0F,
        .maxWidth = constraints.maxWidth,
        .minHeight = 0.0F,
        .maxHeight = std::numeric_limits<float>::infinity(),
    };
    for (const WidgetPtr& child : Children()) {
        const Size childSize = child->Measure(childConstraints);
        result.width = std::max(result.width, childSize.width);
        result.height += childSize.height;
    }
    result.height += TotalSpacing(Children().size(), spacing_);
    return constraints.Constrain(result);
}

void ColumnWidget::OnArrange(Rect contentBounds) {
    float position = 0.0F;
    for (const WidgetPtr& child : Children()) {
        const Size childSize = child->DesiredSize();
        child->Arrange(Rect{
            .x = 0.0F,
            .y = position,
            .width = contentBounds.width,
            .height = childSize.height,
        });
        position += childSize.height + spacing_;
    }
}

RowWidget::RowWidget(float spacing) : spacing_(spacing) {
    if (spacing < 0.0F) {
        throw std::invalid_argument("Row spacing cannot be negative");
    }
}

Size RowWidget::OnMeasure(const Constraints& constraints) {
    Size result{};
    const Constraints childConstraints{
        .minWidth = 0.0F,
        .maxWidth = std::numeric_limits<float>::infinity(),
        .minHeight = 0.0F,
        .maxHeight = constraints.maxHeight,
    };
    for (const WidgetPtr& child : Children()) {
        const Size childSize = child->Measure(childConstraints);
        result.width += childSize.width;
        result.height = std::max(result.height, childSize.height);
    }
    result.width += TotalSpacing(Children().size(), spacing_);
    return constraints.Constrain(result);
}

void RowWidget::OnArrange(Rect contentBounds) {
    float position = 0.0F;
    for (const WidgetPtr& child : Children()) {
        const Size childSize = child->DesiredSize();
        child->Arrange(Rect{
            .x = position,
            .y = 0.0F,
            .width = childSize.width,
            .height = contentBounds.height,
        });
        position += childSize.width + spacing_;
    }
}

ButtonWidget::ButtonWidget(WidgetPtr child, std::function<void()> onClicked,
                           ButtonStyle style)
    : onClicked_(std::move(onClicked)), style_(style) {
    AddOptionalChild(*this, std::move(child));
    SetHitTestVisible(true);
    SetFocusable(true);
}

Size ButtonWidget::OnMeasure(const Constraints& constraints) {
    Widget* child = FirstChild();
    if (child == nullptr) {
        return constraints.Constrain({});
    }
    return constraints.Constrain(child->Measure(constraints));
}

void ButtonWidget::OnArrange(Rect contentBounds) {
    Widget* child = FirstChild();
    if (child != nullptr) {
        child->Arrange(contentBounds);
    }
}

void ButtonWidget::OnPaint(UIPaintContext& context, Rect bounds) {
    Color color = style_.normal;
    if (pressed_) {
        color = style_.pressed;
    } else if (hovered_) {
        color = style_.hovered;
    } else if (IsFocused()) {
        color = style_.focused;
    }
    context.DrawSolidRectangle(bounds, color);
}

void ButtonWidget::OnEvent(UIEvent& event) {
    if (event.Type() == UIEventType::PointerEnter) {
        hovered_ = true;
        InvalidatePaint();
        return;
    }
    if (event.Type() == UIEventType::PointerLeave) {
        hovered_ = false;
        InvalidatePaint();
        return;
    }
    if (event.Phase() != UIEventPhase::Target) {
        return;
    }
    if (event.Type() == UIEventType::PointerDown &&
        event.Button() == MouseButton::Left) {
        pressed_ = true;
        RequestFocus();
        CapturePointer();
        InvalidatePaint();
        event.SetHandled();
        return;
    }
    if (event.Type() == UIEventType::PointerUp &&
        event.Button() == MouseButton::Left && pressed_) {
        pressed_ = false;
        ReleasePointer();
        InvalidatePaint();
        event.SetHandled();
        if (ContainsSurfacePoint(event.Position()) && onClicked_) {
            onClicked_();
        }
        return;
    }
    if (event.Type() == UIEventType::KeyDown && IsFocused() &&
        (event.KeyboardKey() == Key::Enter ||
         event.KeyboardKey() == Key::Space)) {
        event.SetHandled();
        if (onClicked_) {
            onClicked_();
        }
    }
}

WidgetPtr SizedBox(Size size, WidgetPtr child) {
    return std::make_unique<SizedBoxWidget>(size, std::move(child));
}

WidgetPtr Padding(Insets insets, WidgetPtr child) {
    return std::make_unique<PaddingWidget>(insets, std::move(child));
}

WidgetPtr Padding(float all, WidgetPtr child) {
    return Padding(Insets::All(all), std::move(child));
}

WidgetPtr Center(WidgetPtr child) {
    return std::make_unique<CenterWidget>(std::move(child));
}

WidgetPtr Background(Color color, WidgetPtr child) {
    return std::make_unique<BackgroundWidget>(color, std::move(child));
}

WidgetPtr Clip(WidgetPtr child) {
    return std::make_unique<ClipWidget>(std::move(child));
}

WidgetPtr Label(std::string text) {
    return std::make_unique<LabelWidget>(std::move(text), std::nullopt);
}

WidgetPtr Label(std::string text, Color color) {
    return std::make_unique<LabelWidget>(std::move(text), color);
}

WidgetPtr Button(WidgetPtr child, std::function<void()> onClicked,
                 ButtonStyle style) {
    return std::make_unique<ButtonWidget>(std::move(child), std::move(onClicked),
                                          style);
}

WidgetPtr Button(std::string text, std::function<void()> onClicked,
                 ButtonStyle style) {
    return Button(
        Padding(Insets{
                    .left = 18.0F,
                    .top = 10.0F,
                    .right = 18.0F,
                    .bottom = 10.0F,
                },
                Label(std::move(text))),
        std::move(onClicked), style);
}

} // namespace kirin::ui
