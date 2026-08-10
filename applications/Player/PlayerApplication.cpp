#include "Input/Input.hpp"
#include "Runtime/Application.hpp"
#include "Runtime/ApplicationFactory.hpp"

#include <memory>

namespace kirin {

class PlayerApplication final : public Application {
  public:
    PlayerApplication()
        : Application({
              .window = {
                  .title = "Kirin Player",
                  .width = 1280,
                  .height = 720,
                  .resizable = true,
              },
              .scenes = {
                  {
                      .name = "editor",
                      .path = "assets/scenes/editor.kscene",
                  },
              },
              .initialScene = "editor",
          }) {
    }

    void OnUpdate(double) override {
        Window& window = GetWindow();
        if (window.GetInput().IsKeyPressed(Key::Enter)) {
            Close();
        }
    }
};

std::unique_ptr<Application> CreateApplication() {
    return std::make_unique<PlayerApplication>();
}

} // namespace kirin
