#include "Core/Window.hpp"
#include "Platform/SDLWindowHandle.hpp"
#include "Renderer/Renderer.hpp"
#include "Renderer/SDLRenderBackend.hpp"

#include <SDL3/SDL.h>

#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {

void Require(bool condition, std::string_view message) {
    if (!condition) throw std::runtime_error(std::string(message));
}

void CheckColor(SDL_Surface* pixels, int x, int y, Uint8 r, Uint8 g, Uint8 b) {
    Uint8 actualR{}, actualG{}, actualB{};
    Require(SDL_ReadSurfacePixel(pixels, x, y, &actualR, &actualG, &actualB, nullptr),
            SDL_GetError());
    Require(actualR == r && actualG == g && actualB == b, "Unexpected render target pixel");
}

void CheckTarget(kirin::Window& window) {
    kirin::Renderer renderer(kirin::detail::CreateSDLRenderBackend(window));
    auto target = renderer.CreateRenderTarget({2U, 2U});
    auto flushTarget = renderer.CreateRenderTarget({1U, 1U});
    Require(target->Width() == 2U && target->Height() == 2U, "Wrong render target size");
    const kirin::Rectangle source{0, 0, 2, 2};
    const kirin::Rectangle screen{0, 0, 32, 32};
    renderer.BeginFrame({}, {0, 0, 255, 255});
    renderer.SubmitSolidRectangle({0, 0, 3, 3}, {255, 255, 255, 255}, screen, screen);
    renderer.BeginRenderTarget(*target, {0, 255, 0, 255});
    renderer.SubmitSolidRectangle({0, 0, 1, 1}, {255, 0, 0, 255}, source, source);
    bool feedbackRejected = false;
    try {
        renderer.SubmitTexturedRectangle(*target, source, source, {}, source, source);
    } catch (const std::logic_error&) {
        feedbackRejected = true;
    }
    Require(feedbackRejected, "Sampling the active render target should fail");
    renderer.EndRenderTarget();
    renderer.SubmitTexturedRectangle(*target, source, {8, 8, 8, 8}, {}, screen, screen);
    // Flush the queued backbuffer commands without presenting or clearing it.
    renderer.BeginRenderTarget(*flushTarget);
    renderer.EndRenderTarget();

    auto* native = SDL_GetRenderer(kirin::detail::GetSDLWindowHandle(window));
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
        SDL_RenderReadPixels(native, nullptr), SDL_DestroySurface);
    Require(pixels != nullptr, SDL_GetError());
    CheckColor(pixels.get(), 1, 1, 255, 255, 255);
    CheckColor(pixels.get(), 5, 5, 0, 0, 255);
    CheckColor(pixels.get(), 8, 8, 255, 0, 0);
    CheckColor(pixels.get(), 11, 11, 255, 0, 0);
    CheckColor(pixels.get(), 12, 11, 0, 255, 0);
    renderer.EndFrame();
}

void CheckEvents(kirin::Window& window) {
    window.PollEvents();
    std::vector<kirin::Key> keys;
    std::optional<kirin::Vec2> pressed, released;
    bool lost = false, closed = false;
    window.SetEventCallback([&](const kirin::Event& event) {
        if (const auto* key = std::get_if<kirin::KeyPressedEvent>(&event)) keys.push_back(key->key);
        if (const auto* mouse = std::get_if<kirin::MouseButtonPressedEvent>(&event)) pressed = mouse->position;
        if (const auto* mouse = std::get_if<kirin::MouseButtonReleasedEvent>(&event)) released = mouse->position;
        lost |= std::holds_alternative<kirin::WindowFocusLostEvent>(event);
        closed |= std::holds_alternative<kirin::WindowCloseEvent>(event);
    });

    for (SDL_Keycode key : {SDLK_1, SDLK_2, SDLK_3, SDLK_R, SDLK_BACKSPACE}) {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.key = key;
        Require(SDL_PushEvent(&event), SDL_GetError());
    }
    for (const auto type : {SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_EVENT_MOUSE_BUTTON_UP}) {
        SDL_Event event{};
        event.type = type;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.x = 5.5F;
        event.button.y = type == SDL_EVENT_MOUSE_BUTTON_DOWN ? 9.25F : 7.25F;
        Require(SDL_PushEvent(&event), SDL_GetError());
    }
    SDL_Event event{};
    event.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    Require(SDL_PushEvent(&event), SDL_GetError());
    event.type = SDL_EVENT_QUIT;
    Require(SDL_PushEvent(&event), SDL_GetError());
    window.PollEvents();
    Require(keys == std::vector{kirin::Key::Digit1, kirin::Key::Digit2, kirin::Key::Digit3,
                               kirin::Key::R, kirin::Key::Backspace}, "Wrong key mapping");
    Require(pressed && pressed->x == 5.5F && pressed->y == 9.25F, "Mouse press lost its position");
    Require(released && released->x == 5.5F && released->y == 7.25F, "Mouse release lost its position");
    Require(lost && closed, "Missing window event");
}
} // namespace

int main() {
    try {
        auto window = kirin::detail::CreateSDLRenderWindow({.title = "Desktop test", .width = 32, .height = 32});
        Require(window->LogicalSize().x == 32.0F && window->LogicalSize().y == 32.0F,
                "Wrong logical window size");
        Require(window->Width() > 0U && window->Height() > 0U, "Missing drawable size");
        Require(window->SetMinimumSize(16, 17), "Minimum window size could not be set");
        int width{}, height{};
        Require(SDL_GetWindowMinimumSize(kirin::detail::GetSDLWindowHandle(*window), &width, &height)
                   && width == 16 && height == 17, "Wrong minimum window size");
        CheckTarget(*window);
        Require(!window->IsFullscreen(), "Window should start in windowed mode");
        Require(window->SetFullscreen(true), "Could not request desktop fullscreen");
        window->PollEvents();
        Require(window->IsFullscreen(), "Desktop fullscreen not reflected in window flags");
        Require(window->SetFullscreen(false), "Could not return to windowed mode");
        window->PollEvents();
        Require(!window->IsFullscreen(), "Windowed mode not restored");
        CheckEvents(*window);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
