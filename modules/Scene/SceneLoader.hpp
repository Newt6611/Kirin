#pragma once

#include <filesystem>
#include <memory>

namespace kirin {

class Scene;

class SceneLoader {
  public:
    SceneLoader() = delete;
    static std::unique_ptr<Scene> Load(const std::filesystem::path& path);
};

} // namespace kirin
