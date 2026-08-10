#include "Core/FileSystem.hpp"

#include <fstream>
#include <iterator>

namespace kirin {

std::optional<std::string> FileSystem::ReadText(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return std::nullopt;
    }
    return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

bool FileSystem::WriteText(const std::filesystem::path& path, std::string_view content) {
    std::ofstream output(path, std::ios::binary);
    output.write(content.data(), static_cast<std::streamsize>(content.size()));
    return output.good();
}

} // namespace kirin
