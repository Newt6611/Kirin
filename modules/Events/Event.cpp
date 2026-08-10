#include "Events/Event.hpp"

namespace kirin {
static_assert(std::variant_size_v<Event> == 8);
} // namespace kirin

