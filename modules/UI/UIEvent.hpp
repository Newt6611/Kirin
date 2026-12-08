#pragma once

#include "Input/Input.hpp"
#include "Math/Math.hpp"

namespace kirin::ui {

enum class UIEventType {
    PointerMove,
    PointerDown,
    PointerUp,
    PointerScroll,
    PointerEnter,
    PointerLeave,
    KeyDown,
    KeyUp,
    FocusGained,
    FocusLost,
};

enum class UIEventPhase {
    Capture,
    Target,
    Bubble,
};

class UIEvent {
  public:
    explicit UIEvent(UIEventType type);

    UIEventType Type() const;
    UIEventPhase Phase() const;
    void SetPhase(UIEventPhase phase);
    Vec2 Position() const;
    void SetPosition(Vec2 position);
    Vec2 ScrollDelta() const;
    void SetScrollDelta(Vec2 delta);
    MouseButton Button() const;
    void SetButton(MouseButton button);
    Key KeyboardKey() const;
    void SetKeyboardKey(Key key);
    bool IsHandled() const;
    void SetHandled();
    bool IsPropagationStopped() const;
    void StopPropagation();

  private:
    UIEventType type_;
    UIEventPhase phase_{UIEventPhase::Target};
    Vec2 position_{};
    Vec2 scrollDelta_{};
    MouseButton button_{MouseButton::Left};
    Key key_{Key::Unknown};
    bool handled_{false};
    bool propagationStopped_{false};
};

} // namespace kirin::ui
