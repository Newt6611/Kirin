#pragma once

#include "Renderer/RenderBackend.hpp"
#include "UI/Font.hpp"
#include "UI/Widget.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace kirin::ui {

struct ButtonStyle {
    Color normal{52, 58, 70, 255};
    Color hovered{66, 74, 90, 255};
    Color pressed{38, 43, 53, 255};
    Color focused{72, 84, 112, 255};
};

class LabelWidget final : public Widget {
  public:
    LabelWidget(std::string text, std::optional<Color> color);
    void SetText(std::string text);

  protected:
    Size OnMeasure(const Constraints& constraints) override;
    void OnPaint(UIPaintContext& context, Rect bounds) override;

  private:
    std::string text_;
    std::optional<Color> color_;
    std::shared_ptr<Font> font_;
    TextLayout layout_;
};

class SizedBoxWidget final : public Widget {
  public:
    SizedBoxWidget(Size size, WidgetPtr child);

  protected:
    Size OnMeasure(const Constraints& constraints) override;
    void OnArrange(Rect contentBounds) override;

  private:
    Size size_;
};

class PaddingWidget final : public Widget {
  public:
    PaddingWidget(Insets insets, WidgetPtr child);

  protected:
    Size OnMeasure(const Constraints& constraints) override;
    void OnArrange(Rect contentBounds) override;

  private:
    Insets insets_;
};

class CenterWidget final : public Widget {
  public:
    explicit CenterWidget(WidgetPtr child);

  protected:
    Size OnMeasure(const Constraints& constraints) override;
    void OnArrange(Rect contentBounds) override;
};

class BackgroundWidget final : public Widget {
  public:
    BackgroundWidget(Color color, WidgetPtr child);
    void SetColor(Color color);

  protected:
    Size OnMeasure(const Constraints& constraints) override;
    void OnArrange(Rect contentBounds) override;
    void OnPaint(UIPaintContext& context, Rect bounds) override;

  private:
    Color color_;
};

class ClipWidget final : public Widget {
  public:
    explicit ClipWidget(WidgetPtr child);

  protected:
    Size OnMeasure(const Constraints& constraints) override;
    void OnArrange(Rect contentBounds) override;
    bool ClipsChildren() const override;
};

class ColumnWidget final : public Widget {
  public:
    explicit ColumnWidget(float spacing);

  protected:
    Size OnMeasure(const Constraints& constraints) override;
    void OnArrange(Rect contentBounds) override;

  private:
    float spacing_{};
};

class RowWidget final : public Widget {
  public:
    explicit RowWidget(float spacing);

  protected:
    Size OnMeasure(const Constraints& constraints) override;
    void OnArrange(Rect contentBounds) override;

  private:
    float spacing_{};
};

class ButtonWidget final : public Widget {
  public:
    ButtonWidget(WidgetPtr child, std::function<void()> onClicked,
                 ButtonStyle style);

  protected:
    Size OnMeasure(const Constraints& constraints) override;
    void OnArrange(Rect contentBounds) override;
    void OnPaint(UIPaintContext& context, Rect bounds) override;
    void OnEvent(UIEvent& event) override;

  private:
    std::function<void()> onClicked_;
    ButtonStyle style_;
    bool hovered_{false};
    bool pressed_{false};
};

WidgetPtr SizedBox(Size size, WidgetPtr child = WidgetPtr());
WidgetPtr Padding(Insets insets, WidgetPtr child);
WidgetPtr Padding(float all, WidgetPtr child);
WidgetPtr Center(WidgetPtr child);
WidgetPtr Background(Color color, WidgetPtr child);
WidgetPtr Clip(WidgetPtr child);
WidgetPtr Label(std::string text);
WidgetPtr Label(std::string text, Color color);
WidgetPtr Button(WidgetPtr child, std::function<void()> onClicked,
                 ButtonStyle style = ButtonStyle());
WidgetPtr Button(std::string text, std::function<void()> onClicked,
                 ButtonStyle style = ButtonStyle());

template<typename... ChildWidgets>
WidgetPtr Column(float spacing, ChildWidgets&&... children) {
    std::unique_ptr<ColumnWidget> widget =
        std::make_unique<ColumnWidget>(spacing);
    (widget->AddChild(std::forward<ChildWidgets>(children)), ...);
    return WidgetPtr(std::move(widget));
}

template<typename... ChildWidgets>
WidgetPtr Column(ChildWidgets&&... children) {
    return Column(0.0F, std::forward<ChildWidgets>(children)...);
}

template<typename... ChildWidgets>
WidgetPtr Row(float spacing, ChildWidgets&&... children) {
    std::unique_ptr<RowWidget> widget = std::make_unique<RowWidget>(spacing);
    (widget->AddChild(std::forward<ChildWidgets>(children)), ...);
    return WidgetPtr(std::move(widget));
}

template<typename... ChildWidgets>
WidgetPtr Row(ChildWidgets&&... children) {
    return Row(0.0F, std::forward<ChildWidgets>(children)...);
}

} // namespace kirin::ui
