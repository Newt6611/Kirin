#pragma once

#include "Events/Event.hpp"
#include "Input/Input.hpp"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

namespace kirin {

struct WindowSpecification {
    std::string title{"Kirin"};
    std::uint32_t width{1280};
    std::uint32_t height{720};
    bool resizable{true};
};

struct NativeWindowHandle {
    void* window{nullptr};
    void* display{nullptr};
    std::uintptr_t identifier{};
};

class Window {
  public:
    using EventCallback = std::function<void(const Event&)>;

    virtual ~Window() = default;
    virtual void PollEvents() = 0;
    virtual void SetEventCallback(EventCallback callback) = 0;
    virtual void SetTitle(std::string_view title) = 0;
    virtual bool SetMinimumSize(std::uint32_t width, std::uint32_t height) = 0;
    virtual bool SetFullscreen(bool enabled) = 0;
    virtual bool IsFullscreen() const = 0;
    // Mouse coordinates use logical size. Width and Height are physical pixels.
    virtual Vec2 LogicalSize() const = 0;
    virtual std::uint32_t Width() const = 0;
    virtual std::uint32_t Height() const = 0;
    virtual const Input& GetInput() const = 0;
    virtual NativeWindowHandle NativeHandle() const = 0;
};

} // namespace kirin
