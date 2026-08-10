#include "Asset/Asset.hpp"

#include <type_traits>

namespace kirin {
static_assert(std::is_abstract_v<AssetService>);
} // namespace kirin

