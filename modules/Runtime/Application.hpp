#pragma once

#include "Core/LayerStack.hpp"
#include "Core/Window.hpp"
#include "Renderer/Renderer.hpp"
#include "UI/UISurface.hpp"

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace kirin {

class Scene;

struct SceneSpecification {
    std::string name;
    std::filesystem::path path;
};

struct ApplicationSpecification {
    WindowSpecification window;
    std::vector<SceneSpecification> scenes;
    std::string initialScene;
};

class Application {
  public:
    explicit Application(const ApplicationSpecification& specification);
    virtual ~Application();
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
    Application(Application&&) = delete;
    Application& operator=(Application&&) = delete;

    int Run();
    void Quit();
    void PushLayer(std::unique_ptr<Layer> layer);

  protected:
    Window& GetWindow();
    Renderer& GetRenderer();
    ui::UISurface& GetUI();
    Scene& GetScene();
    bool HasScene() const;
    void ChangeScene(std::string_view name);
    void SetClearColor(Color color);
    virtual void OnUpdate(double deltaSeconds);

  private:
    Scene& FindScene(std::string_view name);
    void ActivateScene(std::string_view name);
    void ApplyPendingSceneChange();
    void OnEvent(const Event& event);

    std::unique_ptr<Window> window_;
    Renderer renderer_;
    ui::UISurface uiSurface_;
    std::unordered_map<std::string, std::unique_ptr<Scene>> scenes_;
    Scene* activeScene_{nullptr};
    std::string pendingSceneName_;
    LayerStack layers_;
    Color clearColor_{24, 26, 32, 255};
    bool running_{true};
};

} // namespace kirin
