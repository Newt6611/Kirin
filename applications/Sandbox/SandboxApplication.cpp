#include "Runtime/Application.hpp"
#include "Runtime/ApplicationFactory.hpp"

#include <memory>

namespace kirin {

class SandboxApplication final : public Application {
  public:
    SandboxApplication()
        : Application({
              .window = {
                  .title = "Kirin Sandbox",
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
};

std::unique_ptr<Application> CreateApplication() {
    return std::make_unique<SandboxApplication>();
}

} // namespace kirin
