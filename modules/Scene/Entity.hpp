#pragma once

#include "ECS/ECS.hpp"

#include <stdexcept>
#include <utility>

namespace kirin {

class Scene;

class Entity {
  public:
    Entity() = default;

    bool IsValid() const;
    EntityHandle Handle() const;

    template<typename Component, typename... Arguments>
    Component& AddComponent(Arguments&&... arguments) {
        RequireValid();
        if (registry_->all_of<Component>(handle_)) {
            throw std::logic_error("Entity already has this component");
        }
        return registry_->emplace<Component>(handle_,
                                             std::forward<Arguments>(arguments)...);
    }

    template<typename Component>
    Component& GetComponent() {
        RequireComponent<Component>();
        return registry_->get<Component>(handle_);
    }

    template<typename Component>
    const Component& GetComponent() const {
        RequireComponent<Component>();
        return std::as_const(*registry_).get<Component>(handle_);
    }

    template<typename Component>
    bool HasComponent() const {
        return IsValid() && registry_->all_of<Component>(handle_);
    }

    bool operator==(const Entity&) const = default;

  private:
    friend class Scene;

    Entity(EntityHandle handle, Registry& registry);
    void RequireValid() const;

    template<typename Component>
    void RequireComponent() const {
        RequireValid();
        if (!registry_->all_of<Component>(handle_)) {
            throw std::logic_error("Entity does not have this component");
        }
    }

    EntityHandle handle_{NullEntity};
    Registry* registry_{nullptr};
};

} // namespace kirin
