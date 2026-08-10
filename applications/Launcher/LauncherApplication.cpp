#include "Runtime/Application.hpp"
#include "Runtime/ApplicationFactory.hpp"

#include <memory>

namespace kirin {

class LauncherApplication final : public Application {
  public:
    LauncherApplication()
        : Application({
              .window = {
                  .title = "Kirin Launcher",
                  .width = 960,
                  .height = 600,
                  .resizable = true,
              },
          }) {
    }
};

std::unique_ptr<Application> CreateApplication() {
    return std::make_unique<LauncherApplication>();
}

} // namespace kirin
