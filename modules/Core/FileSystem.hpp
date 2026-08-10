#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace kirin {

class FileSystem {
  public:
    static std::optional<std::string> ReadText(const std::filesystem::path& path);
    static bool WriteText(const std::filesystem::path& path,
                                        std::string_view content);
};

} // namespace kirin
