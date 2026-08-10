#include "Audio/Audio.hpp"

#include <type_traits>

namespace kirin {
static_assert(std::is_abstract_v<AudioDevice>);
} // namespace kirin

