#include "Core/UUID.hpp"
#include "ECS/ECS.hpp"
#include "Math/Math.hpp"
#include "Renderer/Renderer.hpp"
#include "Scene/Components.hpp"
#include "Scene/Scene.hpp"
#include "Scene/SceneLoader.hpp"

#include <cstddef>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace {

class TestRenderBackend final : public kirin::RenderBackend {
  public:
    void BeginFrame(kirin::Color clearColor, const kirin::Camera2D& camera) override {
        ++beginCount;
        lastCamera = camera;
    }

    void EndFrame() override {
        ++endCount;
    }

    std::unique_ptr<kirin::Texture>
    CreateTexture(const kirin::TextureSpecification& specification,
                  std::span<const std::byte> data) override {
        return std::unique_ptr<kirin::Texture>();
    }

    void DrawTexture(const kirin::Texture& texture, kirin::Rectangle source,
                     kirin::Rectangle destination, float rotation,
                     kirin::Color tint) override {
    }

    void SubmitLines(std::span<const kirin::LineCommand> commands) override {
        ++lineBatchCount;
        submittedLineCount += commands.size();
    }

    std::string_view Name() const override {
        return "test";
    }

    std::size_t beginCount{};
    std::size_t endCount{};
    std::size_t lineBatchCount{};
    std::size_t submittedLineCount{};
    kirin::Camera2D lastCamera{};
};

} // namespace

int main() {
    const kirin::UUID identifier = kirin::UUID::Generate();
    if (identifier.ToString().size() != 36U) {
        return EXIT_FAILURE;
    }
    if (kirin::UUID::FromString(identifier.ToString()) != identifier) {
        return EXIT_FAILURE;
    }

    bool invalidUuidRejected = false;
    try {
        static_cast<void>(kirin::UUID::FromString("not-a-uuid"));
    } catch (const std::invalid_argument&) {
        invalidUuidRejected = true;
    }
    if (!invalidUuidRejected) {
        return EXIT_FAILURE;
    }

    kirin::Registry registry;
    const kirin::EntityHandle rawEntity = registry.create();
    if (rawEntity == kirin::NullEntity) {
        return EXIT_FAILURE;
    }

    kirin::Scene scene("Hierarchy test");
    kirin::Entity root = scene.CreateEntity("Root");
    kirin::Entity firstChild = scene.CreateEntity("First child");
    kirin::Entity secondChild = scene.CreateEntity("Second child");
    kirin::Entity grandchild = scene.CreateEntity("Grandchild");

    scene.SetParent(firstChild, root);
    scene.SetParent(secondChild, root);
    scene.SetParent(grandchild, firstChild);

    const kirin::RelationshipComponent& rootRelationship =
        root.GetComponent<kirin::RelationshipComponent>();
    const kirin::RelationshipComponent& firstRelationship =
        firstChild.GetComponent<kirin::RelationshipComponent>();
    const kirin::RelationshipComponent& secondRelationship =
        secondChild.GetComponent<kirin::RelationshipComponent>();

    if (rootRelationship.childCount != 2U ||
        rootRelationship.firstChild != firstChild.Handle() ||
        rootRelationship.lastChild != secondChild.Handle() ||
        firstRelationship.nextSibling != secondChild.Handle() ||
        secondRelationship.previousSibling != firstChild.Handle()) {
        return EXIT_FAILURE;
    }

    bool cycleRejected = false;
    try {
        scene.SetParent(root, grandchild);
    } catch (const std::invalid_argument&) {
        cycleRejected = true;
    }
    if (!cycleRejected) {
        return EXIT_FAILURE;
    }

    scene.SetParent(secondChild, firstChild);
    if (root.GetComponent<kirin::RelationshipComponent>().childCount != 1U ||
        firstChild.GetComponent<kirin::RelationshipComponent>().childCount != 2U ||
        secondChild.GetComponent<kirin::RelationshipComponent>().parent != firstChild.Handle()) {
        return EXIT_FAILURE;
    }

    scene.RemoveParent(secondChild);
    if (secondChild.GetComponent<kirin::RelationshipComponent>().parent != kirin::NullEntity ||
        firstChild.GetComponent<kirin::RelationshipComponent>().childCount != 1U) {
        return EXIT_FAILURE;
    }

    kirin::Scene otherScene("Other scene");
    kirin::Entity foreignEntity = otherScene.CreateEntity("Foreign");
    bool foreignEntityRejected = false;
    try {
        scene.SetParent(foreignEntity, root);
    } catch (const std::invalid_argument&) {
        foreignEntityRejected = true;
    }
    if (!foreignEntityRejected) {
        return EXIT_FAILURE;
    }

    scene.DestroyEntity(root);
    if (root.IsValid() || firstChild.IsValid() || grandchild.IsValid() || !secondChild.IsValid()) {
        return EXIT_FAILURE;
    }

    const std::filesystem::path scenePath =
        std::filesystem::path(KIRIN_TEST_PROJECT_DIR) / "assets/scenes/editor.kscene";
    std::unique_ptr<kirin::Scene> loadedScene = kirin::SceneLoader::Load(scenePath);
    if (loadedScene->Name() != "Editor Scene" ||
        loadedScene->GetRegistry().storage<kirin::IDComponent>().size() != 3U ||
        loadedScene->GetRegistry().storage<kirin::LineRendererComponent>().size() != 1U ||
        loadedScene->GetRegistry().storage<kirin::Camera2DComponent>().size() != 1U ||
        loadedScene->GetRegistry().storage<kirin::AnimationPlayerComponent>().size() !=
            1U) {
        return EXIT_FAILURE;
    }

    const kirin::Camera2D loadedCamera = loadedScene->GetActiveCamera();
    if (loadedCamera.position != kirin::Vec2{} || loadedCamera.rotation != 0.0F ||
        loadedCamera.zoom != 1.0F) {
        return EXIT_FAILURE;
    }

    kirin::Registry& loadedRegistry = loadedScene->GetRegistry();
    kirin::EntityHandle loadedHandle = kirin::NullEntity;
    loadedRegistry.view<kirin::LineRendererComponent>().each(
        [&loadedHandle](kirin::EntityHandle entity,
                        const kirin::LineRendererComponent& line) {
            if (line.points.size() == 3U && line.closed && line.thickness == 6.0F) {
                loadedHandle = entity;
            }
        });
    if (loadedHandle == kirin::NullEntity ||
        loadedRegistry.get<kirin::RelationshipComponent>(loadedHandle).parent ==
            kirin::NullEntity ||
        loadedRegistry.get<kirin::IDComponent>(loadedHandle).id.ToString() !=
            "8c43bf43-5c09-4b72-a98d-213ebc7b6253") {
        return EXIT_FAILURE;
    }

    kirin::Entity drawing = loadedScene->FindEntityByName("Drawing");
    kirin::Entity triangle = loadedScene->FindEntity(
        kirin::UUID::FromString("8c43bf43-5c09-4b72-a98d-213ebc7b6253"));
    if (!drawing.IsValid() || !triangle.IsValid()) {
        return EXIT_FAILURE;
    }

    bool markerCalled = false;
    bool finishedCalled = false;
    loadedScene->Start();
    const kirin::AnimationPlaybackId pulsePlayback = loadedScene->PlayAnimation(
        drawing, "pulse",
        kirin::AnimationPlaybackCallbacks{
            .onMarker = [&markerCalled](kirin::Entity player,
                                       kirin::AnimationMarkerId marker) {
                markerCalled =
                    player.IsValid() &&
                    marker == kirin::AnimationMarkerId::FromString("pulse_peak");
            },
        });
    if (pulsePlayback.value == 0U ||
        !loadedScene->IsAnimationPlaying(drawing, "pulse")) {
        return EXIT_FAILURE;
    }

    loadedScene->Update(0.75);
    const kirin::Vec2 animatedScale =
        triangle.GetComponent<kirin::Transform2DComponent>().scale;
    if (!markerCalled || std::abs(animatedScale.x - 1.1F) > 0.0001F ||
        std::abs(animatedScale.y - 1.1F) > 0.0001F) {
        return EXIT_FAILURE;
    }

    loadedScene->PlayAnimation(
        drawing, "settle",
        kirin::AnimationPlaybackCallbacks{
            .onFinished = [&finishedCalled](kirin::Entity player) {
                finishedCalled = player.IsValid();
            },
        });
    loadedScene->Update(0.25);
    if (!finishedCalled || loadedScene->IsAnimationPlaying(drawing, "settle") ||
        triangle.GetComponent<kirin::Transform2DComponent>().scale !=
            kirin::Vec2{1.0F, 1.0F}) {
        return EXIT_FAILURE;
    }

    loadedScene->PlayAnimation(drawing, "pulse");
    loadedScene->PauseAnimation(drawing);
    if (loadedScene->IsAnimationPlaying(drawing, "pulse")) {
        return EXIT_FAILURE;
    }
    loadedScene->StopAnimation(drawing);

    std::unique_ptr<TestRenderBackend> testBackend =
        std::make_unique<TestRenderBackend>();
    TestRenderBackend* testBackendPointer = testBackend.get();
    kirin::Renderer renderer(std::move(testBackend));

    bool submissionOutsideFrameRejected = false;
    try {
        renderer.SubmitLine({0.0F, 0.0F}, {10.0F, 10.0F}, 1.0F);
    } catch (const std::logic_error&) {
        submissionOutsideFrameRejected = true;
    }
    if (!submissionOutsideFrameRejected) {
        return EXIT_FAILURE;
    }

    const kirin::Camera2D camera{
        .position = {12.0F, 34.0F},
        .rotation = 0.5F,
        .zoom = 2.0F,
    };
    renderer.BeginFrame(camera);
    renderer.SubmitLine({0.0F, 0.0F}, {10.0F, 10.0F}, 1.0F);
    renderer.SubmitLine({10.0F, 10.0F}, {20.0F, 0.0F}, 2.0F);
    if (testBackendPointer->lineBatchCount != 0U) {
        return EXIT_FAILURE;
    }
    renderer.EndFrame();

    if (testBackendPointer->beginCount != 1U || testBackendPointer->endCount != 1U ||
        testBackendPointer->lineBatchCount != 1U ||
        testBackendPointer->submittedLineCount != 2U ||
        testBackendPointer->lastCamera.position != camera.position ||
        testBackendPointer->lastCamera.rotation != camera.rotation ||
        testBackendPointer->lastCamera.zoom != camera.zoom) {
        return EXIT_FAILURE;
    }

    constexpr kirin::Vec2 origin{};
    static_assert(origin == kirin::Vec2{});
    return EXIT_SUCCESS;
}
