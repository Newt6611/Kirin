#include "UI/UIEvent.hpp"

namespace kirin::ui {

UIEvent::UIEvent(UIEventType type) : type_(type) {
}

UIEventType UIEvent::Type() const {
    return type_;
}

UIEventPhase UIEvent::Phase() const {
    return phase_;
}

void UIEvent::SetPhase(UIEventPhase phase) {
    phase_ = phase;
}

Vec2 UIEvent::Position() const {
    return position_;
}

void UIEvent::SetPosition(Vec2 position) {
    position_ = position;
}

Vec2 UIEvent::ScrollDelta() const {
    return scrollDelta_;
}

void UIEvent::SetScrollDelta(Vec2 delta) {
    scrollDelta_ = delta;
}

MouseButton UIEvent::Button() const {
    return button_;
}

void UIEvent::SetButton(MouseButton button) {
    button_ = button;
}

Key UIEvent::KeyboardKey() const {
    return key_;
}

void UIEvent::SetKeyboardKey(Key key) {
    key_ = key;
}

bool UIEvent::IsHandled() const {
    return handled_;
}

void UIEvent::SetHandled() {
    handled_ = true;
}

bool UIEvent::IsPropagationStopped() const {
    return propagationStopped_;
}

void UIEvent::StopPropagation() {
    propagationStopped_ = true;
}

} // namespace kirin::ui
