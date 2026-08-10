#pragma once

#include <memory>
#include <utility>

namespace kirin {

template <typename Type, typename... Arguments>
std::unique_ptr<Type> MakeScope(Arguments&&... arguments) {
    return std::make_unique<Type>(std::forward<Arguments>(arguments)...);
}

} // namespace kirin
