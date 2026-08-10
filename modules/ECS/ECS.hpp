#pragma once

#include <entt/entity/entity.hpp>
#include <entt/entity/registry.hpp>

namespace kirin {

using EntityHandle = entt::entity;
using Registry = entt::registry;

inline constexpr EntityHandle NullEntity = entt::null;

} // namespace kirin
