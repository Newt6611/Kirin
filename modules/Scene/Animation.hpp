#pragma once

#include "Core/UUID.hpp"
#include "ECS/ECS.hpp"
#include "Math/Math.hpp"
#include "Renderer/RenderBackend.hpp"
#include "Scene/Entity.hpp"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace kirin {

class AnimationMarkerId {
  public:
    constexpr AnimationMarkerId() = default;

    static constexpr AnimationMarkerId FromString(std::string_view name) {
        std::uint64_t value = 14695981039346656037ULL;
        for (const char character : name) {
            value ^= static_cast<std::uint8_t>(character);
            value *= 1099511628211ULL;
        }
        return AnimationMarkerId(value);
    }

    constexpr bool operator==(const AnimationMarkerId&) const = default;

  private:
    explicit constexpr AnimationMarkerId(std::uint64_t value) : value_(value) {
    }

    std::uint64_t value_{};
};

struct AnimationPlaybackId {
    std::uint64_t value{};
    constexpr bool operator==(const AnimationPlaybackId&) const = default;
};

enum class AnimationProperty : std::uint8_t {
    TransformPosition,
    TransformRotation,
    TransformScale,
    LineThickness,
    LineColor,
    CameraZoom,
};

enum class AnimationInterpolation : std::uint8_t {
    Step,
    Linear,
    EaseInOut,
};

using AnimationValue = std::variant<float, Vec2, Color>;

struct AnimationKeyframe {
    double time{};
    AnimationValue value;
    AnimationInterpolation interpolation{AnimationInterpolation::Linear};
};

struct AnimationTrack {
    UUID target;
    EntityHandle resolvedTarget{NullEntity};
    AnimationProperty property{AnimationProperty::TransformPosition};
    std::vector<AnimationKeyframe> keyframes;
};

struct AnimationMarker {
    double time{};
    AnimationMarkerId id;
};

struct AnimationClip {
    std::string name;
    double duration{};
    bool loop{false};
    std::vector<AnimationTrack> tracks;
    std::vector<AnimationMarker> markers;
};

struct AnimationPlayerComponent {
    std::vector<AnimationClip> clips;
    std::string autoplay;
    std::string currentClip;
    double time{};
    float speed{1.0F};
    bool playing{false};
    bool initialized{false};
};

struct AnimationPlaybackCallbacks {
    std::function<void(Entity, AnimationMarkerId)> onMarker;
    std::function<void(Entity)> onFinished;
};

enum class AnimationUpdateEventType : std::uint8_t {
    Marker,
    Finished,
};

struct AnimationUpdateEvent {
    EntityHandle player{NullEntity};
    AnimationUpdateEventType type{AnimationUpdateEventType::Marker};
    AnimationMarkerId marker;
};

} // namespace kirin
