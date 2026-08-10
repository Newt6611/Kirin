#include "Scene/Scene.hpp"

#include "Scene/Components.hpp"
#include "Scene/AnimationSystem.hpp"
#include "Scene/LineRenderSystem.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <stdexcept>
#include <utility>

namespace {

kirin::Vec2 TransformPoint(kirin::Vec2 point,
                           const kirin::Transform2DComponent& transform) {
    const float scaledX = point.x * transform.scale.x;
    const float scaledY = point.y * transform.scale.y;
    const float cosine = std::cos(transform.rotation);
    const float sine = std::sin(transform.rotation);
    return kirin::Vec2{
        .x = (scaledX * cosine) - (scaledY * sine) + transform.position.x,
        .y = (scaledX * sine) + (scaledY * cosine) + transform.position.y,
    };
}

kirin::Camera2D BuildCamera(kirin::Registry& registry, kirin::EntityHandle entity,
                            const kirin::Transform2DComponent& localTransform,
                            const kirin::Camera2DComponent& component) {
    kirin::Vec2 position = TransformPoint({}, localTransform);
    float rotation = localTransform.rotation;
    kirin::EntityHandle parent =
        registry.get<kirin::RelationshipComponent>(entity).parent;

    while (parent != kirin::NullEntity) {
        const kirin::Transform2DComponent& parentTransform =
            registry.get<kirin::Transform2DComponent>(parent);
        position = TransformPoint(position, parentTransform);
        rotation += parentTransform.rotation;
        parent = registry.get<kirin::RelationshipComponent>(parent).parent;
    }

    return kirin::Camera2D{
        .position = position,
        .rotation = rotation,
        .zoom = component.zoom,
    };
}

} // namespace

namespace kirin {

Scene::Scene(std::string name) : name_(std::move(name)) {
}

Entity Scene::CreateEntity(std::string_view name) {
    return CreateEntity(UUID::Generate(), name);
}

Entity Scene::CreateEntity(UUID id, std::string_view name) {
    const EntityHandle handle = registry_.create();
    registry_.emplace<IDComponent>(handle, id);
    registry_.emplace<NameComponent>(handle, std::string(name));
    registry_.emplace<Transform2DComponent>(handle);
    registry_.emplace<RelationshipComponent>(handle);
    return Entity(handle, registry_);
}

void Scene::DestroyEntity(Entity entity) {
    Validate(entity);
    DestroyHierarchy(entity.handle_);
}

void Scene::SetParent(Entity child, Entity parent) {
    Validate(child);
    Validate(parent);
    if (child == parent) {
        throw std::invalid_argument("Entity cannot be its own parent");
    }
    if (WouldCreateCycle(child.handle_, parent.handle_)) {
        throw std::invalid_argument("Entity hierarchy cannot contain a cycle");
    }

    RelationshipComponent& childRelationship =
        registry_.get<RelationshipComponent>(child.handle_);
    if (childRelationship.parent == parent.handle_) {
        return;
    }

    Detach(child.handle_);

    RelationshipComponent& parentRelationship =
        registry_.get<RelationshipComponent>(parent.handle_);
    childRelationship.parent = parent.handle_;
    childRelationship.previousSibling = parentRelationship.lastChild;

    if (parentRelationship.lastChild == NullEntity) {
        parentRelationship.firstChild = child.handle_;
    } else {
        registry_.get<RelationshipComponent>(parentRelationship.lastChild).nextSibling =
            child.handle_;
    }

    parentRelationship.lastChild = child.handle_;
    ++parentRelationship.childCount;
}

void Scene::RemoveParent(Entity child) {
    Validate(child);
    Detach(child.handle_);
}

void Scene::Start() {
    AnimationSystem::StartAutoplay(registry_);
    running_ = true;
}

void Scene::Stop() {
    running_ = false;
}

void Scene::Update(double deltaSeconds) {
    if (!running_) {
        return;
    }

    const std::vector<AnimationUpdateEvent> events =
        AnimationSystem::Update(registry_, deltaSeconds);
    DispatchAnimationEvents(events);
}

void Scene::Render(Renderer& renderer) {
    if (!running_) {
        return;
    }

    LineRenderSystem::Render(registry_, renderer);
}

Camera2D Scene::GetActiveCamera() {
    Camera2D activeCamera;
    bool foundPrimaryCamera = false;

    registry_.view<Transform2DComponent, Camera2DComponent>().each(
        [this, &activeCamera, &foundPrimaryCamera](
            EntityHandle entity, const Transform2DComponent& transform,
            const Camera2DComponent& camera) {
            if (!camera.primary) {
                return;
            }
            if (foundPrimaryCamera) {
                throw std::logic_error("Scene contains more than one primary camera");
            }
            if (camera.zoom <= 0.0F) {
                throw std::logic_error("Primary camera zoom must be greater than zero");
            }

            activeCamera = BuildCamera(registry_, entity, transform, camera);
            foundPrimaryCamera = true;
        });

    return activeCamera;
}

Entity Scene::FindEntity(UUID id) {
    Entity result;
    registry_.view<IDComponent>().each(
        [this, id, &result](EntityHandle handle, const IDComponent& component) {
            if (!result.IsValid() && component.id == id) {
                result = Entity(handle, registry_);
            }
        });
    return result;
}

Entity Scene::FindEntityByName(std::string_view name) {
    Entity result;
    registry_.view<NameComponent>().each(
        [this, name, &result](EntityHandle handle, const NameComponent& component) {
            if (component.name != name) {
                return;
            }
            if (result.IsValid()) {
                throw std::logic_error("Entity name is not unique: " +
                                       std::string(name));
            }
            result = Entity(handle, registry_);
        });
    return result;
}

AnimationPlaybackId Scene::PlayAnimation(
    Entity player, std::string_view clip, AnimationPlaybackCallbacks callbacks,
    bool restart) {
    Validate(player);
    AnimationSystem::Play(registry_, player.handle_, clip, restart);
    RemoveAnimationPlayback(player.handle_);

    const AnimationPlaybackId id{.value = nextAnimationPlaybackId_};
    ++nextAnimationPlaybackId_;
    animationPlaybacks_.push_back(AnimationPlayback{
        .id = id,
        .player = player.handle_,
        .callbacks = std::move(callbacks),
    });
    return id;
}

void Scene::PauseAnimation(Entity player) {
    Validate(player);
    AnimationSystem::Pause(registry_, player.handle_);
}

void Scene::StopAnimation(Entity player) {
    Validate(player);
    AnimationSystem::Stop(registry_, player.handle_);
    RemoveAnimationPlayback(player.handle_);
}

bool Scene::IsAnimationPlaying(Entity player, std::string_view clip) {
    Validate(player);
    return AnimationSystem::IsPlaying(registry_, player.handle_, clip);
}

bool Scene::IsRunning() const {
    return running_;
}

std::string_view Scene::Name() const {
    return name_;
}

Registry& Scene::GetRegistry() {
    return registry_;
}

const Registry& Scene::GetRegistry() const {
    return registry_;
}

void Scene::Validate(Entity entity) const {
    if (entity.registry_ != &registry_ || !entity.IsValid()) {
        throw std::invalid_argument("Entity does not belong to this scene");
    }
}

void Scene::Detach(EntityHandle entity) {
    RelationshipComponent& relationship = registry_.get<RelationshipComponent>(entity);
    if (relationship.parent == NullEntity) {
        return;
    }

    RelationshipComponent& parent =
        registry_.get<RelationshipComponent>(relationship.parent);

    if (relationship.previousSibling == NullEntity) {
        parent.firstChild = relationship.nextSibling;
    } else {
        registry_.get<RelationshipComponent>(relationship.previousSibling).nextSibling =
            relationship.nextSibling;
    }

    if (relationship.nextSibling == NullEntity) {
        parent.lastChild = relationship.previousSibling;
    } else {
        registry_.get<RelationshipComponent>(relationship.nextSibling).previousSibling =
            relationship.previousSibling;
    }

    --parent.childCount;
    relationship.parent = NullEntity;
    relationship.previousSibling = NullEntity;
    relationship.nextSibling = NullEntity;
}

void Scene::DestroyHierarchy(EntityHandle entity) {
    while (registry_.get<RelationshipComponent>(entity).firstChild != NullEntity) {
        const EntityHandle child =
            registry_.get<RelationshipComponent>(entity).firstChild;
        DestroyHierarchy(child);
    }

    Detach(entity);
    RemoveAnimationPlayback(entity);
    registry_.destroy(entity);
}

void Scene::RemoveAnimationPlayback(EntityHandle player) {
    std::erase_if(animationPlaybacks_,
                  [player](const AnimationPlayback& playback) {
                      return playback.player == player;
                  });
}

void Scene::DispatchAnimationEvents(
    const std::vector<AnimationUpdateEvent>& events) {
    for (const AnimationUpdateEvent& event : events) {
        const std::vector<AnimationPlayback>::iterator playback =
            std::ranges::find_if(animationPlaybacks_,
                                 [&event](const AnimationPlayback& candidate) {
                                     return candidate.player == event.player;
                                 });
        if (playback == animationPlaybacks_.end() ||
            !registry_.valid(event.player)) {
            continue;
        }

        const Entity player(event.player, registry_);
        if (event.type == AnimationUpdateEventType::Marker) {
            const std::function<void(Entity, AnimationMarkerId)> callback =
                playback->callbacks.onMarker;
            if (callback) {
                callback(player, event.marker);
            }
            continue;
        }

        const std::function<void(Entity)> callback = playback->callbacks.onFinished;
        animationPlaybacks_.erase(playback);
        if (callback) {
            callback(player);
        }
    }
}

bool Scene::WouldCreateCycle(EntityHandle child, EntityHandle parent) const {
    EntityHandle current = parent;
    while (current != NullEntity) {
        if (current == child) {
            return true;
        }
        current = registry_.get<RelationshipComponent>(current).parent;
    }
    return false;
}

} // namespace kirin
