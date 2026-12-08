#include "Events/Event.hpp"

namespace kirin {
static_assert(std::variant_size_v<Event> == 9);
} // namespace kirin
