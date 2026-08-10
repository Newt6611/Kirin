#pragma once

#include <filesystem>
#include <string_view>

namespace kirin {

struct AssetDescriptor {
    std::filesystem::path source;
    std::string_view type;
};

class AssetService {
  public:
    virtual ~AssetService() = default;
    virtual void QueueImport(const AssetDescriptor& descriptor) = 0;
};

} // namespace kirin

