#include "Scene/Entity.hpp"

namespace kirin {

Entity::Entity(EntityHandle handle, Registry& registry) : handle_(handle), registry_(&registry) {
}

bool Entity::IsValid() const {
    return registry_ != nullptr && registry_->valid(handle_);
}

EntityHandle Entity::Handle() const {
    return handle_;
}

void Entity::RequireValid() const {
    if (!IsValid()) {
        throw std::logic_error("Entity is not valid");
    }
}

} // namespace kirin
