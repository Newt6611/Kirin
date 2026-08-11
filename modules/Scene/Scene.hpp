#pragma once

#include "Core/UUID.hpp"
#include "ECS/ECS.hpp"
#include "Renderer/Camera2D.hpp"
#include "Scene/Animation.hpp"
#include "Scene/Entity.hpp"

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace kirin {

class Renderer;

class Scene {
  public:
    explicit Scene(std::string name);
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;
    Scene(Scene&&) = delete;
    Scene& operator=(Scene&&) = delete;

    Entity CreateEntity(std::string_view name = "Entity");
    Entity CreateEntity(UUID id, std::string_view name);
    void DestroyEntity(Entity entity);
    void SetParent(Entity child, Entity parent);
    void RemoveParent(Entity child);
    void Start();
    void Stop();
    void Update(double deltaSeconds);
    void Render(Renderer& renderer);
    Camera2D GetActiveCamera();
    Entity FindEntity(UUID id);
    Entity FindEntityByName(std::string_view name);
    void PlayAnimation(
        Entity player, std::string_view clip,
        AnimationPlaybackCallbacks callbacks = AnimationPlaybackCallbacks(),
        bool restart = true);
    void PauseAnimation(Entity player);
    void StopAnimation(Entity player);
    bool IsAnimationPlaying(Entity player, std::string_view clip);
    bool IsRunning() const;

    std::string_view Name() const;
    Registry& GetRegistry();
    const Registry& GetRegistry() const;

  private:
    using AnimationCallbackMap =
        std::unordered_map<EntityHandle, AnimationPlaybackCallbacks>;

    void Validate(Entity entity) const;
    void Detach(EntityHandle entity);
    void DestroyHierarchy(EntityHandle entity);
    void DispatchAnimationEvents(const std::vector<AnimationUpdateEvent>& events);
    bool WouldCreateCycle(EntityHandle child, EntityHandle parent) const;

    std::string name_;
    Registry registry_;
    AnimationCallbackMap animationCallbacks_;
    bool running_{false};
};

} // namespace kirin
