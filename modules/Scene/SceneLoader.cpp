#include "Scene/SceneLoader.hpp"

#include "Core/UUID.hpp"
#include "Scene/Components.hpp"
#include "Scene/Scene.hpp"

#include <nlohmann/json.hpp>

#include <array>
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

using Json = nlohmann::json;

struct PendingParent {
    kirin::Entity child;
    std::string parentId;
};

kirin::AnimationProperty ParseAnimationProperty(const std::string& value) {
    if (value == "transform2d.position") {
        return kirin::AnimationProperty::TransformPosition;
    }
    if (value == "transform2d.rotation") {
        return kirin::AnimationProperty::TransformRotation;
    }
    if (value == "transform2d.scale") {
        return kirin::AnimationProperty::TransformScale;
    }
    if (value == "line_renderer.thickness") {
        return kirin::AnimationProperty::LineThickness;
    }
    if (value == "line_renderer.color") {
        return kirin::AnimationProperty::LineColor;
    }
    if (value == "camera2d.zoom") {
        return kirin::AnimationProperty::CameraZoom;
    }
    throw std::runtime_error("Unknown animation property: " + value);
}

kirin::AnimationInterpolation ParseInterpolation(const std::string& value) {
    if (value == "step") {
        return kirin::AnimationInterpolation::Step;
    }
    if (value == "linear") {
        return kirin::AnimationInterpolation::Linear;
    }
    if (value == "ease_in_out") {
        return kirin::AnimationInterpolation::EaseInOut;
    }
    throw std::runtime_error("Unknown animation interpolation: " + value);
}

kirin::Vec2 ParseVec2(const Json& value, const std::string& field) {
    if (!value.is_array() || value.size() != 2U || !value[0].is_number() ||
        !value[1].is_number()) {
        throw std::runtime_error(field + " must be an array of two numbers");
    }
    return kirin::Vec2{
        .x = value[0].get<float>(),
        .y = value[1].get<float>(),
    };
}

kirin::Color ParseColor(const Json& value, const std::string& field) {
    if (!value.is_array() || value.size() != 4U) {
        throw std::runtime_error(field + " must be an array of four integers");
    }

    std::array<std::uint8_t, 4> channels{};
    for (std::size_t index = 0; index < 4U; ++index) {
        if (!value[index].is_number_integer()) {
            throw std::runtime_error(field + " must contain only integers");
        }
        const int channel = value[index].get<int>();
        if (channel < 0 || channel > 255) {
            throw std::runtime_error(field + " channels must be between 0 and 255");
        }
        channels[index] = static_cast<std::uint8_t>(channel);
    }

    return kirin::Color{
        .red = channels[0],
        .green = channels[1],
        .blue = channels[2],
        .alpha = channels[3],
    };
}

kirin::AnimationValue ParseAnimationValue(kirin::AnimationProperty property,
                                          const Json& value,
                                          const std::string& field) {
    if (property == kirin::AnimationProperty::TransformPosition ||
        property == kirin::AnimationProperty::TransformScale) {
        return ParseVec2(value, field);
    }
    if (property == kirin::AnimationProperty::LineColor) {
        return ParseColor(value, field);
    }
    if (!value.is_number()) {
        throw std::runtime_error(field + " must be a number");
    }
    return value.get<float>();
}

void LoadTransform(const Json& value, kirin::Entity entity) {
    if (!value.is_object()) {
        throw std::runtime_error("transform2d must be an object");
    }

    kirin::Transform2DComponent& transform =
        entity.GetComponent<kirin::Transform2DComponent>();
    transform.position = ParseVec2(value.at("position"), "transform2d.position");
    transform.rotation = value.at("rotation").get<float>();
    transform.scale = ParseVec2(value.at("scale"), "transform2d.scale");
}

void LoadCamera(const Json& value, kirin::Entity entity) {
    if (!value.is_object()) {
        throw std::runtime_error("camera2d must be an object");
    }

    kirin::Camera2DComponent camera;
    camera.zoom = value.at("zoom").get<float>();
    if (camera.zoom <= 0.0F) {
        throw std::runtime_error("camera2d.zoom must be greater than zero");
    }
    camera.primary = value.at("primary").get<bool>();
    entity.AddComponent<kirin::Camera2DComponent>(camera);
}

void LoadLineRenderer(const Json& value, kirin::Entity entity) {
    if (!value.is_object()) {
        throw std::runtime_error("line_renderer must be an object");
    }

    const Json& pointValues = value.at("points");
    if (!pointValues.is_array() || pointValues.size() < 2U) {
        throw std::runtime_error("line_renderer.points must contain at least two points");
    }

    kirin::LineRendererComponent line;
    for (const Json& pointValue : pointValues) {
        line.points.push_back(ParseVec2(pointValue, "line_renderer.points"));
    }
    line.thickness = value.at("thickness").get<float>();
    if (line.thickness <= 0.0F) {
        throw std::runtime_error("line_renderer.thickness must be greater than zero");
    }
    line.color = ParseColor(value.at("color"), "line_renderer.color");
    line.closed = value.at("closed").get<bool>();
    entity.AddComponent<kirin::LineRendererComponent>(std::move(line));
}

kirin::AnimationTrack LoadAnimationTrack(const Json& value, double duration) {
    if (!value.is_object()) {
        throw std::runtime_error("animation track must be an object");
    }

    kirin::AnimationTrack track;
    track.target =
        kirin::UUID::FromString(value.at("target").get<std::string>());
    track.property =
        ParseAnimationProperty(value.at("property").get<std::string>());

    const Json& keyframes = value.at("keys");
    if (!keyframes.is_array() || keyframes.empty()) {
        throw std::runtime_error("animation track keys must not be empty");
    }

    double previousTime = -1.0;
    for (const Json& keyframeValue : keyframes) {
        const double time = keyframeValue.at("time").get<double>();
        if (time < 0.0 || time > duration || time <= previousTime) {
            throw std::runtime_error(
                "animation key times must increase within the clip duration");
        }

        track.keyframes.push_back(kirin::AnimationKeyframe{
            .time = time,
            .value = ParseAnimationValue(track.property,
                                         keyframeValue.at("value"),
                                         "animation key value"),
            .interpolation = ParseInterpolation(
                keyframeValue.value("interpolation", "linear")),
        });
        previousTime = time;
    }
    return track;
}

kirin::AnimationClip LoadAnimationClip(const Json& value) {
    if (!value.is_object()) {
        throw std::runtime_error("animation clip must be an object");
    }

    kirin::AnimationClip clip;
    clip.name = value.at("name").get<std::string>();
    clip.duration = value.at("duration").get<double>();
    clip.loop = value.value("loop", false);
    if (clip.name.empty() || clip.duration <= 0.0) {
        throw std::runtime_error(
            "animation clip requires a name and positive duration");
    }

    const Json& tracks = value.at("tracks");
    if (!tracks.is_array() || tracks.empty()) {
        throw std::runtime_error("animation clip tracks must not be empty");
    }
    for (const Json& track : tracks) {
        clip.tracks.push_back(LoadAnimationTrack(track, clip.duration));
    }

    if (value.contains("markers")) {
        const Json& markers = value.at("markers");
        if (!markers.is_array()) {
            throw std::runtime_error("animation markers must be an array");
        }
        double previousTime = -1.0;
        for (const Json& markerValue : markers) {
            const double time = markerValue.at("time").get<double>();
            const std::string name = markerValue.at("name").get<std::string>();
            if (name.empty() || time < 0.0 || time > clip.duration ||
                time < previousTime) {
                throw std::runtime_error(
                    "animation markers require a name and ordered valid time");
            }
            clip.markers.push_back(kirin::AnimationMarker{
                .time = time,
                .id = kirin::AnimationMarkerId::FromString(name),
            });
            previousTime = time;
        }
    }
    return clip;
}

void LoadAnimationPlayer(const Json& value, kirin::Entity entity) {
    if (!value.is_object()) {
        throw std::runtime_error("animation_player must be an object");
    }

    kirin::AnimationPlayerComponent player;
    player.autoplay = value.value("autoplay", "");
    player.speed = value.value("speed", 1.0F);
    if (player.speed <= 0.0F) {
        throw std::runtime_error("animation_player.speed must be greater than zero");
    }

    const Json& clips = value.at("clips");
    if (!clips.is_array() || clips.empty()) {
        throw std::runtime_error("animation_player.clips must not be empty");
    }
    for (const Json& clipValue : clips) {
        kirin::AnimationClip clip = LoadAnimationClip(clipValue);
        for (const kirin::AnimationClip& existing : player.clips) {
            if (existing.name == clip.name) {
                throw std::runtime_error("Duplicate animation clip: " + clip.name);
            }
        }
        player.clips.push_back(std::move(clip));
    }

    if (!player.autoplay.empty()) {
        const bool found = std::ranges::any_of(
            player.clips,
            [&player](const kirin::AnimationClip& clip) {
                return clip.name == player.autoplay;
            });
        if (!found) {
            throw std::runtime_error("Unknown autoplay clip: " + player.autoplay);
        }
    }
    entity.AddComponent<kirin::AnimationPlayerComponent>(std::move(player));
}

void LoadComponents(const Json& components, kirin::Entity entity) {
    if (!components.is_object()) {
        throw std::runtime_error("components must be an object");
    }

    for (Json::const_iterator iterator = components.begin();
         iterator != components.end(); ++iterator) {
        if (iterator.key() != "transform2d" && iterator.key() != "camera2d" &&
            iterator.key() != "line_renderer" &&
            iterator.key() != "animation_player") {
            throw std::runtime_error("Unknown scene component: " + iterator.key());
        }
    }

    if (components.contains("transform2d")) {
        LoadTransform(components.at("transform2d"), entity);
    }
    if (components.contains("camera2d")) {
        LoadCamera(components.at("camera2d"), entity);
    }
    if (components.contains("line_renderer")) {
        LoadLineRenderer(components.at("line_renderer"), entity);
    }
    if (components.contains("animation_player")) {
        LoadAnimationPlayer(components.at("animation_player"), entity);
    }
}

void RequireAnimationTargetComponent(kirin::Registry& registry,
                                     const kirin::AnimationTrack& track) {
    const bool transformProperty =
        track.property == kirin::AnimationProperty::TransformPosition ||
        track.property == kirin::AnimationProperty::TransformRotation ||
        track.property == kirin::AnimationProperty::TransformScale;
    if (transformProperty &&
        !registry.all_of<kirin::Transform2DComponent>(track.resolvedTarget)) {
        throw std::runtime_error("Animation target has no transform2d component");
    }

    const bool lineProperty =
        track.property == kirin::AnimationProperty::LineThickness ||
        track.property == kirin::AnimationProperty::LineColor;
    if (lineProperty &&
        !registry.all_of<kirin::LineRendererComponent>(track.resolvedTarget)) {
        throw std::runtime_error("Animation target has no line_renderer component");
    }

    if (track.property == kirin::AnimationProperty::CameraZoom &&
        !registry.all_of<kirin::Camera2DComponent>(track.resolvedTarget)) {
        throw std::runtime_error("Animation target has no camera2d component");
    }
}

void ResolveAnimationTargets(
    kirin::Scene& scene,
    const std::unordered_map<std::string, kirin::Entity>& entitiesById) {
    kirin::Registry& registry = scene.GetRegistry();
    registry.view<kirin::AnimationPlayerComponent>().each(
        [&registry, &entitiesById](kirin::AnimationPlayerComponent& player) {
            for (kirin::AnimationClip& clip : player.clips) {
                for (kirin::AnimationTrack& track : clip.tracks) {
                    const std::string id = track.target.ToString();
                    const std::unordered_map<std::string, kirin::Entity>::const_iterator
                        target = entitiesById.find(id);
                    if (target == entitiesById.end()) {
                        throw std::runtime_error("Unknown animation target UUID: " + id);
                    }
                    track.resolvedTarget = target->second.Handle();
                    RequireAnimationTargetComponent(registry, track);
                }
            }
        });
}

} // namespace

namespace kirin {

std::unique_ptr<Scene> SceneLoader::Load(const std::filesystem::path& path) {
    try {
        std::ifstream input(path);
        if (!input.is_open()) {
            throw std::runtime_error("Could not open file");
        }

        Json document;
        input >> document;
        if (!document.is_object()) {
            throw std::runtime_error("Scene root must be an object");
        }
        if (document.at("version").get<int>() != 1) {
            throw std::runtime_error("Unsupported scene version");
        }

        std::unique_ptr<Scene> scene =
            std::make_unique<Scene>(document.at("name").get<std::string>());
        const Json& entities = document.at("entities");
        if (!entities.is_array()) {
            throw std::runtime_error("entities must be an array");
        }

        std::unordered_map<std::string, Entity> entitiesById;
        std::vector<PendingParent> pendingParents;
        for (const Json& entityValue : entities) {
            if (!entityValue.is_object()) {
                throw std::runtime_error("Each entity must be an object");
            }

            const UUID id = UUID::FromString(entityValue.at("id").get<std::string>());
            const std::string canonicalId = id.ToString();
            if (entitiesById.contains(canonicalId)) {
                throw std::runtime_error("Duplicate entity UUID: " + canonicalId);
            }

            Entity entity = scene->CreateEntity(
                id, entityValue.at("name").get<std::string>());
            entitiesById.emplace(canonicalId, entity);
            LoadComponents(entityValue.at("components"), entity);

            const Json& parent = entityValue.at("parent");
            if (!parent.is_null()) {
                const UUID parentId = UUID::FromString(parent.get<std::string>());
                pendingParents.push_back(PendingParent{
                    .child = entity,
                    .parentId = parentId.ToString(),
                });
            }
        }

        for (const PendingParent& pending : pendingParents) {
            const std::unordered_map<std::string, Entity>::const_iterator parent =
                entitiesById.find(pending.parentId);
            if (parent == entitiesById.end()) {
                throw std::runtime_error("Unknown parent UUID: " + pending.parentId);
            }
            scene->SetParent(pending.child, parent->second);
        }

        ResolveAnimationTargets(*scene, entitiesById);

        return scene;
    } catch (const std::exception& exception) {
        throw std::runtime_error("Failed to load scene '" + path.string() + "': " +
                                 exception.what());
    }
}

} // namespace kirin
