#include "Runtime/Application.hpp"
#include "Runtime/ApplicationFactory.hpp"

#include <memory>

namespace kirin {

class EditorApplication final : public Application {
  public:
    EditorApplication()
        : Application({
              .window = {
                  .title = "Kirin Editor",
                  .width = 1440,
                  .height = 900,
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

    void OnUpdate(double delta) override {

    }

};

std::unique_ptr<Application> CreateApplication() {
    return std::make_unique<EditorApplication>();
}

} // namespace kirin
