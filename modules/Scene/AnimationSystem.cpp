#include "Scene/AnimationSystem.hpp"

#include "Scene/Components.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace {

float InterpolationAmount(const kirin::AnimationKeyframe& keyframe, float amount) {
    if (keyframe.interpolation == kirin::AnimationInterpolation::Step) {
        return 0.0F;
    }
    if (keyframe.interpolation == kirin::AnimationInterpolation::EaseInOut) {
        return amount * amount * (3.0F - (2.0F * amount));
    }
    return amount;
}

std::uint8_t InterpolateChannel(std::uint8_t start, std::uint8_t end, float amount) {
    const float startValue = static_cast<float>(start);
    const float endValue = static_cast<float>(end);
    const float value = startValue + ((endValue - startValue) * amount);
    return static_cast<std::uint8_t>(std::clamp(std::lround(value), 0L, 255L));
}

kirin::AnimationValue Interpolate(const kirin::AnimationTrack& track, double time) {
    if (time <= track.keyframes.front().time) {
        return track.keyframes.front().value;
    }
    if (time >= track.keyframes.back().time) {
        return track.keyframes.back().value;
    }

    for (std::size_t index = 1; index < track.keyframes.size(); ++index) {
        const kirin::AnimationKeyframe& right = track.keyframes[index];
        if (time > right.time) {
            continue;
        }

        const kirin::AnimationKeyframe& left = track.keyframes[index - 1];
        const double duration = right.time - left.time;
        const float rawAmount = static_cast<float>((time - left.time) / duration);
        const float amount = InterpolationAmount(left, rawAmount);

        if (std::holds_alternative<float>(left.value)) {
            const float start = std::get<float>(left.value);
            const float end = std::get<float>(right.value);
            return start + ((end - start) * amount);
        }
        if (std::holds_alternative<kirin::Vec2>(left.value)) {
            const kirin::Vec2 start = std::get<kirin::Vec2>(left.value);
            const kirin::Vec2 end = std::get<kirin::Vec2>(right.value);
            return kirin::Vec2{
                .x = start.x + ((end.x - start.x) * amount),
                .y = start.y + ((end.y - start.y) * amount),
            };
        }

        const kirin::Color start = std::get<kirin::Color>(left.value);
        const kirin::Color end = std::get<kirin::Color>(right.value);
        return kirin::Color{
            .red = InterpolateChannel(start.red, end.red, amount),
            .green = InterpolateChannel(start.green, end.green, amount),
            .blue = InterpolateChannel(start.blue, end.blue, amount),
            .alpha = InterpolateChannel(start.alpha, end.alpha, amount),
        };
    }

    return track.keyframes.back().value;
}

void ApplyTrack(kirin::Registry& registry, const kirin::AnimationTrack& track,
                double time) {
    if (track.resolvedTarget == kirin::NullEntity ||
        !registry.valid(track.resolvedTarget)) {
        return;
    }

    const kirin::AnimationValue value = Interpolate(track, time);
    switch (track.property) {
    case kirin::AnimationProperty::TransformPosition:
        registry.get<kirin::Transform2DComponent>(track.resolvedTarget).position =
            std::get<kirin::Vec2>(value);
        break;
    case kirin::AnimationProperty::TransformRotation:
        registry.get<kirin::Transform2DComponent>(track.resolvedTarget).rotation =
            std::get<float>(value);
        break;
    case kirin::AnimationProperty::TransformScale:
        registry.get<kirin::Transform2DComponent>(track.resolvedTarget).scale =
            std::get<kirin::Vec2>(value);
        break;
    case kirin::AnimationProperty::LineThickness:
        registry.get<kirin::LineRendererComponent>(track.resolvedTarget).thickness =
            std::get<float>(value);
        break;
    case kirin::AnimationProperty::LineColor:
        registry.get<kirin::LineRendererComponent>(track.resolvedTarget).color =
            std::get<kirin::Color>(value);
        break;
    case kirin::AnimationProperty::CameraZoom:
        registry.get<kirin::Camera2DComponent>(track.resolvedTarget).zoom =
            std::get<float>(value);
        break;
    }
}

void QueueMarkers(const kirin::AnimationClip& clip, kirin::EntityHandle player,
                  double startTime, double endTime,
                  std::vector<kirin::AnimationUpdateEvent>& events) {
    for (const kirin::AnimationMarker& marker : clip.markers) {
        if (marker.time > startTime && marker.time <= endTime) {
            events.push_back(kirin::AnimationUpdateEvent{
                .player = player,
                .type = kirin::AnimationUpdateEventType::Marker,
                .marker = marker.id,
            });
        }
    }
}

} // namespace

namespace kirin {

AnimationClip& AnimationSystem::FindClip(AnimationPlayerComponent& player,
                                         std::string_view name) {
    for (AnimationClip& clip : player.clips) {
        if (clip.name == name) {
            return clip;
        }
    }
    throw std::invalid_argument("Unknown animation clip: " + std::string(name));
}

void AnimationSystem::StartAutoplay(Registry& registry) {
    registry.view<AnimationPlayerComponent>().each(
        [&registry](EntityHandle entity, AnimationPlayerComponent& player) {
            if (player.initialized) {
                return;
            }
            player.initialized = true;
            if (!player.autoplay.empty()) {
                Play(registry, entity, player.autoplay, true);
            }
        });
}

void AnimationSystem::Play(Registry& registry, EntityHandle playerEntity,
                           std::string_view clipName, bool restart) {
    if (!registry.valid(playerEntity) ||
        !registry.all_of<AnimationPlayerComponent>(playerEntity)) {
        throw std::invalid_argument("Entity does not have an animation player");
    }

    AnimationPlayerComponent& player =
        registry.get<AnimationPlayerComponent>(playerEntity);
    AnimationClip& clip = FindClip(player, clipName);
    if (player.speed <= 0.0F) {
        throw std::logic_error("Animation playback speed must be greater than zero");
    }

    if (restart || player.currentClip != clipName) {
        player.currentClip = clip.name;
        player.time = 0.0;
        Evaluate(registry, clip, player.time);
    }
    player.playing = true;
}

void AnimationSystem::Pause(Registry& registry, EntityHandle playerEntity) {
    if (!registry.valid(playerEntity) ||
        !registry.all_of<AnimationPlayerComponent>(playerEntity)) {
        throw std::invalid_argument("Entity does not have an animation player");
    }
    registry.get<AnimationPlayerComponent>(playerEntity).playing = false;
}

void AnimationSystem::Stop(Registry& registry, EntityHandle playerEntity) {
    if (!registry.valid(playerEntity) ||
        !registry.all_of<AnimationPlayerComponent>(playerEntity)) {
        throw std::invalid_argument("Entity does not have an animation player");
    }

    AnimationPlayerComponent& player =
        registry.get<AnimationPlayerComponent>(playerEntity);
    if (!player.currentClip.empty()) {
        AnimationClip& clip = FindClip(player, player.currentClip);
        player.time = 0.0;
        Evaluate(registry, clip, player.time);
    }
    player.playing = false;
    player.currentClip.clear();
}

bool AnimationSystem::IsPlaying(Registry& registry, EntityHandle playerEntity,
                                std::string_view clip) {
    if (!registry.valid(playerEntity) ||
        !registry.all_of<AnimationPlayerComponent>(playerEntity)) {
        return false;
    }
    const AnimationPlayerComponent& player =
        registry.get<AnimationPlayerComponent>(playerEntity);
    return player.playing && player.currentClip == clip;
}

std::vector<AnimationUpdateEvent> AnimationSystem::Update(Registry& registry,
                                                          double deltaSeconds) {
    std::vector<AnimationUpdateEvent> events;
    if (deltaSeconds <= 0.0) {
        return events;
    }

    registry.view<AnimationPlayerComponent>().each(
        [&registry, deltaSeconds, &events](EntityHandle entity,
                                           AnimationPlayerComponent& player) {
            if (!player.playing || player.currentClip.empty()) {
                return;
            }

            AnimationClip& clip = FindClip(player, player.currentClip);
            double remaining = deltaSeconds * static_cast<double>(player.speed);
            while (remaining > 0.0 && player.playing) {
                const double available = clip.duration - player.time;
                const double advance = std::min(remaining, available);
                const double nextTime = player.time + advance;
                QueueMarkers(clip, entity, player.time, nextTime, events);
                player.time = nextTime;
                remaining -= advance;

                if (player.time < clip.duration) {
                    continue;
                }

                if (clip.loop) {
                    player.time = 0.0;
                } else {
                    player.playing = false;
                    events.push_back(AnimationUpdateEvent{
                        .player = entity,
                        .type = AnimationUpdateEventType::Finished,
                        .marker = {},
                    });
                }
            }

            Evaluate(registry, clip, player.time);
        });

    return events;
}

void AnimationSystem::Evaluate(Registry& registry, const AnimationClip& clip,
                               double time) {
    for (const AnimationTrack& track : clip.tracks) {
        ApplyTrack(registry, track, time);
    }
}

} // namespace kirin
