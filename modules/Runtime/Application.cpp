#include "Runtime/Application.hpp"

#include "Core/Time.hpp"
#include "Platform/Platform.hpp"
#include "Renderer/RlglRenderBackend.hpp"
#include "Scene/Scene.hpp"
#include "Scene/SceneLoader.hpp"

#include <stdexcept>
#include <utility>
#include <variant>

namespace {

std::unique_ptr<kirin::Window>
CreateRequiredWindow(const kirin::WindowSpecification& specification) {
    std::unique_ptr<kirin::Window> window = kirin::Platform::CreateWindow(specification);
    if (!window) {
        throw std::runtime_error("Platform failed to create a window");
    }
    return window;
}

} // namespace

namespace kirin {

Application::Application(const ApplicationSpecification& specification)
    : window_(CreateRequiredWindow(specification.window)),
      renderer_(std::make_unique<RlglRenderBackend>(
          Platform::CreateOpenGLContext(*window_))) {
    uiSurface_.Resize(ui::Size{
        .width = static_cast<float>(window_->Width()),
        .height = static_cast<float>(window_->Height()),
    });
    window_->SetEventCallback([this](const Event& event) {
        OnEvent(event);
    });

    for (const SceneSpecification& sceneSpecification : specification.scenes) {
        if (sceneSpecification.name.empty()) {
            throw std::invalid_argument("Scene name cannot be empty");
        }
        if (sceneSpecification.path.empty()) {
            throw std::invalid_argument("Scene path cannot be empty: " +
                                        sceneSpecification.name);
        }
        if (scenes_.contains(sceneSpecification.name)) {
            throw std::invalid_argument("Duplicate scene name: " +
                                        sceneSpecification.name);
        }

        std::unique_ptr<Scene> scene = SceneLoader::Load(sceneSpecification.path);
        scenes_.emplace(sceneSpecification.name, std::move(scene));
    }

    if (!specification.initialScene.empty()) {
        ActivateScene(specification.initialScene);
    }
}

Application::~Application() = default;

int Application::Run() {
    Time time;
    while (running_) {
        window_->PollEvents();
        const double deltaSeconds = time.Tick();

        if (activeScene_ != nullptr) {
            activeScene_->Update(deltaSeconds);
        }

        Camera2D camera;
        if (activeScene_ != nullptr) {
            camera = activeScene_->GetActiveCamera();
        }
        renderer_.BeginFrame(camera, clearColor_);
        if (activeScene_ != nullptr) {
            activeScene_->Render(renderer_);
        }
        OnUpdate(deltaSeconds);
        for (std::unique_ptr<Layer>& layer : layers_.Layers()) {
            layer->OnUpdate(deltaSeconds);
        }
        uiSurface_.Paint(renderer_);
        renderer_.EndFrame();

        ApplyPendingSceneChange();
    }
    return 0;
}

void Application::Quit() {
    running_ = false;
}

void Application::PushLayer(std::unique_ptr<Layer> layer) {
    layers_.Push(std::move(layer));
}

Window& Application::GetWindow() {
    return *window_;
}

Renderer& Application::GetRenderer() {
    return renderer_;
}

ui::UISurface& Application::GetUI() {
    return uiSurface_;
}

Scene& Application::GetScene() {
    if (activeScene_ == nullptr) {
        throw std::logic_error("Application does not have an active scene");
    }
    return *activeScene_;
}

bool Application::HasScene() const {
    return activeScene_ != nullptr;
}

void Application::ChangeScene(std::string_view name) {
    Scene& scene = FindScene(name);
    if (activeScene_ == &scene) {
        pendingSceneName_.clear();
        return;
    }
    pendingSceneName_ = name;
}

void Application::SetClearColor(Color color) {
    clearColor_ = color;
}

void Application::OnUpdate(double delta) {
}

Scene& Application::FindScene(std::string_view name) {
    const std::unordered_map<std::string, std::unique_ptr<Scene>>::iterator scene =
        scenes_.find(std::string(name));
    if (scene == scenes_.end()) {
        throw std::invalid_argument("Unknown scene: " + std::string(name));
    }
    return *scene->second;
}

void Application::ActivateScene(std::string_view name) {
    Scene& nextScene = FindScene(name);
    if (activeScene_ == &nextScene) {
        return;
    }

    if (activeScene_ != nullptr) {
        activeScene_->Stop();
    }
    activeScene_ = &nextScene;
    activeScene_->Start();
}

void Application::ApplyPendingSceneChange() {
    if (pendingSceneName_.empty()) {
        return;
    }

    const std::string nextScene = std::move(pendingSceneName_);
    pendingSceneName_.clear();
    ActivateScene(nextScene);
}

void Application::OnEvent(const Event& event) {
    if (std::holds_alternative<WindowCloseEvent>(event)) {
        Quit();
    }
    if (uiSurface_.HandleEvent(event)) {
        return;
    }
    for (std::unique_ptr<Layer>& layer : layers_.Layers()) {
        layer->OnEvent(event);
    }
}

} // namespace kirin
