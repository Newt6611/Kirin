#pragma once

#include "ECS/ECS.hpp"
#include "Scene/Animation.hpp"

#include <string_view>
#include <vector>

namespace kirin {

class AnimationSystem {
  public:
    AnimationSystem() = delete;

    static void StartAutoplay(Registry& registry);
    static void Play(Registry& registry, EntityHandle player, std::string_view clip,
                     bool restart);
    static void Pause(Registry& registry, EntityHandle player);
    static void Stop(Registry& registry, EntityHandle player);
    static bool IsPlaying(Registry& registry, EntityHandle player,
                          std::string_view clip);
    static std::vector<AnimationUpdateEvent> Update(Registry& registry,
                                                    double deltaSeconds);

  private:
    static AnimationClip& FindClip(AnimationPlayerComponent& player,
                                   std::string_view name);
    static void Evaluate(Registry& registry, const AnimationClip& clip, double time);
};

} // namespace kirin
