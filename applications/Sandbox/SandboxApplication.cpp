#include "Runtime/Application.hpp"
#include "Runtime/ApplicationFactory.hpp"
#include "UI/Widgets.hpp"

#include <memory>

namespace kirin {

class SandboxApplication final : public Application {
  public:
    SandboxApplication()
        : Application({
              .window =
                  {
                      .title = "Kirin Sandbox",
                      .width = 1280,
                      .height = 720,
                      .resizable = true,
                  },
              .scenes =
                  {
                      {
                          .name = "editor",
                          .path = "assets/scenes/editor.kscene",
                      },
                  },
              .initialScene = "editor",
          }) {
        GetUI().SetTheme(ui::Theme{
            .font = ui::Font::Load("assets/fonts/PixelOperatorMono8-Bold.ttf", 24U),
            .textColor = Color{240, 242, 247, 255},
        });
        GetUI().SetRoot(ui::Center(
            ui::Column(16.0F, ui::Label("Kirin retained UI", Color{90, 230, 210, 255}),
                       ui::Button("Close Sandbox", [this]() {
                           Quit();
                       }))));
    }
};

std::unique_ptr<Application> CreateApplication() {
    return std::make_unique<SandboxApplication>();
}

} // namespace kirin
