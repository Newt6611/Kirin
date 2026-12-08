#include "Platform/Platform.hpp"
#include "Platform/SDLWindowHandle.hpp"

#include <SDL3/SDL.h>

#include <limits>
#include <stdexcept>
#include <utility>

namespace kirin {
namespace {

constexpr SDL_Scancode ToScancode(Key key) {
    switch (key) {
    case Key::Escape: return SDL_SCANCODE_ESCAPE;
    case Key::Enter: return SDL_SCANCODE_RETURN;
    case Key::Space: return SDL_SCANCODE_SPACE;
    case Key::Left: return SDL_SCANCODE_LEFT;
    case Key::Right: return SDL_SCANCODE_RIGHT;
    case Key::Up: return SDL_SCANCODE_UP;
    case Key::Down: return SDL_SCANCODE_DOWN;
    case Key::Digit1: return SDL_SCANCODE_1;
    case Key::Digit2: return SDL_SCANCODE_2;
    case Key::Digit3: return SDL_SCANCODE_3;
    case Key::R: return SDL_SCANCODE_R;
    case Key::Backspace: return SDL_SCANCODE_BACKSPACE;
    case Key::Unknown: return SDL_SCANCODE_UNKNOWN;
    }
    return SDL_SCANCODE_UNKNOWN;
}

constexpr Key ToKey(SDL_Keycode key) {
    switch (key) {
    case SDLK_ESCAPE: return Key::Escape;
    case SDLK_RETURN: return Key::Enter;
    case SDLK_SPACE: return Key::Space;
    case SDLK_LEFT: return Key::Left;
    case SDLK_RIGHT: return Key::Right;
    case SDLK_UP: return Key::Up;
    case SDLK_DOWN: return Key::Down;
    case SDLK_1: return Key::Digit1;
    case SDLK_2: return Key::Digit2;
    case SDLK_3: return Key::Digit3;
    case SDLK_R: return Key::R;
    case SDLK_BACKSPACE: return Key::Backspace;
    default: return Key::Unknown;
    }
}

constexpr MouseButton ToMouseButton(std::uint8_t button) {
    switch (button) {
    case SDL_BUTTON_MIDDLE: return MouseButton::Middle;
    case SDL_BUTTON_RIGHT: return MouseButton::Right;
    default: return MouseButton::Left;
    }
}

class SDLInput final : public Input {
  public:
    bool IsKeyPressed(Key key) const override {
        const bool* state = SDL_GetKeyboardState(nullptr);
        return state != nullptr && state[ToScancode(key)];
    }

    Vec2 MousePosition() const override {
        float x = 0.0F;
        float y = 0.0F;
        static_cast<void>(SDL_GetMouseState(&x, &y));
        return {x, y};
    }

    bool IsMouseButtonPressed(MouseButton button) const override {
        const SDL_MouseButtonFlags state = SDL_GetMouseState(nullptr, nullptr);
        SDL_MouseButtonFlags mask = 0;
        switch (button) {
        case MouseButton::Left: mask = SDL_BUTTON_LMASK; break;
        case MouseButton::Middle: mask = SDL_BUTTON_MMASK; break;
        case MouseButton::Right: mask = SDL_BUTTON_RMASK; break;
        }
        return (state & mask) != 0U;
    }
};

class SDLOpenGLContext final : public OpenGLContext {
  public:
    explicit SDLOpenGLContext(SDL_Window* window) : window_(window) {
        context_ = SDL_GL_CreateContext(window_);
        if (context_ == nullptr) {
            throw std::runtime_error(SDL_GetError());
        }
        if (!SDL_GL_MakeCurrent(window_, context_)) {
            const std::string message = SDL_GetError();
            SDL_GL_DestroyContext(context_);
            context_ = nullptr;
            throw std::runtime_error(message);
        }
        static_cast<void>(SDL_GL_SetSwapInterval(1));
    }

    ~SDLOpenGLContext() override {
        SDL_GL_DestroyContext(context_);
    }

    void MakeCurrent() override {
        if (!SDL_GL_MakeCurrent(window_, context_)) {
            throw std::runtime_error(SDL_GetError());
        }
    }

    void SwapBuffers() override {
        SDL_GL_SwapWindow(window_);
    }

    void* FunctionLoader() const override {
        return reinterpret_cast<void*>(SDL_GL_GetProcAddress);
    }

    std::uint32_t Width() const override {
        int width = 0;
        static_cast<void>(SDL_GetWindowSize(window_, &width, nullptr));
        return width > 0 ? static_cast<std::uint32_t>(width) : 0U;
    }

    std::uint32_t Height() const override {
        int height = 0;
        static_cast<void>(SDL_GetWindowSize(window_, nullptr, &height));
        return height > 0 ? static_cast<std::uint32_t>(height) : 0U;
    }

  private:
    SDL_Window* window_{nullptr};
    SDL_GLContext context_{nullptr};
};

class SDLWindow final : public Window {
  public:
    SDLWindow(const WindowSpecification& specification, SDL_WindowFlags flags) {
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
            throw std::runtime_error(SDL_GetError());
        }

        const bool attributesConfigured =
            (flags & SDL_WINDOW_OPENGL) == 0 ||
            (SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) &&
             SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) &&
             SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE) &&
             SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1) &&
             SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24) &&
             SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8));
        if (!attributesConfigured) {
            const std::string message = SDL_GetError();
            SDL_Quit();
            throw std::runtime_error(message);
        }

        if (specification.resizable) {
            flags |= SDL_WINDOW_RESIZABLE;
        }
        window_ = SDL_CreateWindow(specification.title.c_str(),
                                   static_cast<int>(specification.width),
                                   static_cast<int>(specification.height), flags);
        if (window_ == nullptr) {
            const std::string message = SDL_GetError();
            SDL_Quit();
            throw std::runtime_error(message);
        }
    }

    ~SDLWindow() override {
        SDL_DestroyWindow(window_);
        SDL_Quit();
    }

    void PollEvents() override {
        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            Dispatch(event);
        }
    }

    void SetEventCallback(EventCallback callback) override {
        callback_ = std::move(callback);
    }

    void SetTitle(std::string_view title) override {
        const std::string ownedTitle(title);
        static_cast<void>(SDL_SetWindowTitle(window_, ownedTitle.c_str()));
    }

    bool SetMinimumSize(std::uint32_t width, std::uint32_t height) override {
        constexpr auto maxInt = static_cast<std::uint32_t>(std::numeric_limits<int>::max());
        return width > 0U && height > 0U && width <= maxInt && height <= maxInt &&
               SDL_SetWindowMinimumSize(window_, static_cast<int>(width), static_cast<int>(height));
    }

    bool SetFullscreen(bool enabled) override {
        return SDL_SetWindowFullscreen(window_, enabled);
    }

    bool IsFullscreen() const override {
        return (SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN) != 0U;
    }

    Vec2 LogicalSize() const override {
        int width = 0;
        int height = 0;
        if (!SDL_GetWindowSize(window_, &width, &height)) {
            throw std::runtime_error(SDL_GetError());
        }
        return {static_cast<float>(width), static_cast<float>(height)};
    }

    std::uint32_t Width() const override {
        int width = 0;
        static_cast<void>(SDL_GetWindowSizeInPixels(window_, &width, nullptr));
        return width > 0 ? static_cast<std::uint32_t>(width) : 0U;
    }

    std::uint32_t Height() const override {
        int height = 0;
        static_cast<void>(SDL_GetWindowSizeInPixels(window_, nullptr, &height));
        return height > 0 ? static_cast<std::uint32_t>(height) : 0U;
    }

    const Input& GetInput() const override {
        return input_;
    }

    NativeWindowHandle NativeHandle() const override {
        const SDL_PropertiesID properties = SDL_GetWindowProperties(window_);
#if defined(_WIN32)
        return {.window = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WIN32_HWND_POINTER,
                                                  nullptr)};
#elif defined(__APPLE__)
        return {.window = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER,
                                                  nullptr)};
#elif defined(__linux__)
        if (void* surface = SDL_GetPointerProperty(
                properties, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr)) {
            return {.window = surface,
                    .display = SDL_GetPointerProperty(
                        properties, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr)};
        }
        return {.display = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_X11_DISPLAY_POINTER,
                                                  nullptr),
                .identifier = static_cast<std::uintptr_t>(SDL_GetNumberProperty(
                    properties, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0))};
#else
        return {};
#endif
    }

    SDL_Window* Handle() const {
        return window_;
    }

  private:
    void Emit(Event event) const {
        if (callback_) {
            callback_(event);
        }
    }

    void Dispatch(const SDL_Event& event) const {
        switch (event.type) {
        case SDL_EVENT_WINDOW_RESIZED:
            Emit(WindowResizeEvent{static_cast<std::uint32_t>(event.window.data1),
                                   static_cast<std::uint32_t>(event.window.data2)});
            break;
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED: Emit(WindowCloseEvent{}); break;
        case SDL_EVENT_WINDOW_FOCUS_LOST: Emit(WindowFocusLostEvent{}); break;
        case SDL_EVENT_KEY_DOWN: Emit(KeyPressedEvent{ToKey(event.key.key), event.key.repeat}); break;
        case SDL_EVENT_KEY_UP: Emit(KeyReleasedEvent{ToKey(event.key.key)}); break;
        case SDL_EVENT_MOUSE_MOTION: Emit(MouseMovedEvent{event.motion.x, event.motion.y}); break;
        case SDL_EVENT_MOUSE_WHEEL: Emit(MouseScrolledEvent{event.wheel.x, event.wheel.y}); break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            Emit(MouseButtonPressedEvent{ToMouseButton(event.button.button),
                                         Vec2{event.button.x, event.button.y}});
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            Emit(MouseButtonReleasedEvent{ToMouseButton(event.button.button),
                                         Vec2{event.button.x, event.button.y}});
            break;
        case SDL_EVENT_GAMEPAD_ADDED: Emit(GamepadConnectedEvent{event.gdevice.which}); break;
        default: break;
        }
    }

    SDL_Window* window_{nullptr};
    SDLInput input_;
    EventCallback callback_;
};

} // namespace

std::unique_ptr<Window> Platform::CreateWindow(const WindowSpecification& specification) {
    return std::make_unique<SDLWindow>(specification, SDL_WINDOW_OPENGL);
}

std::unique_ptr<Window> detail::CreateSDLRenderWindow(
    const WindowSpecification& specification) {
    return std::make_unique<SDLWindow>(specification, SDL_WINDOW_HIGH_PIXEL_DENSITY);
}

SDL_Window* detail::GetSDLWindowHandle(Window& window) {
    SDLWindow* sdlWindow = dynamic_cast<SDLWindow*>(&window);
    if (sdlWindow == nullptr) {
        throw std::invalid_argument("Window is not backed by SDL");
    }
    return sdlWindow->Handle();
}

std::unique_ptr<OpenGLContext> Platform::CreateOpenGLContext(Window& window) {
    return std::make_unique<SDLOpenGLContext>(detail::GetSDLWindowHandle(window));
}

std::string Platform::ClipboardText() {
    struct SDLMemoryDeleter {
        void operator()(char* value) const {
            SDL_free(value);
        }
    };
    std::unique_ptr<char, SDLMemoryDeleter> text(SDL_GetClipboardText());
    return text ? std::string(text.get()) : std::string{};
}

bool Platform::SetClipboardText(std::string_view text) {
    const std::string ownedText(text);
    return SDL_SetClipboardText(ownedText.c_str());
}

} // namespace kirin
