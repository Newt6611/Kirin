#include "Core/UUID.hpp"
#include "ECS/ECS.hpp"
#include "Math/Math.hpp"
#include "Renderer/Renderer.hpp"
#include "Scene/Components.hpp"
#include "Scene/Scene.hpp"
#include "Scene/SceneLoader.hpp"
#include "UI/UI.hpp"

#include <cstddef>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace {

class TestTexture final : public kirin::Texture {
  public:
    TestTexture(std::uint32_t width, std::uint32_t height)
        : width_(width), height_(height) {
    }

    std::uint32_t Width() const override {
        return width_;
    }

    std::uint32_t Height() const override {
        return height_;
    }

  private:
    std::uint32_t width_{};
    std::uint32_t height_{};
};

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
        ++textureCreateCount;
        return std::make_unique<TestTexture>(specification.width,
                                             specification.height);
    }

    std::unique_ptr<kirin::Texture>
    CreateRenderTarget(const kirin::TextureSpecification& specification) override {
        return std::make_unique<TestTexture>(specification.width, specification.height);
    }

    void SetRenderTarget(const kirin::Texture* target) override {
        activeTarget = target;
    }

    void Clear(kirin::Color) override {}

    void SubmitSprites(std::span<const kirin::SpriteCommand> commands) override {
        ++spriteBatchCount;
        submittedSprites.insert(submittedSprites.end(), commands.begin(),
                                commands.end());
    }

    void SubmitLines(std::span<const kirin::LineCommand> commands) override {
        ++lineBatchCount;
        submittedLineCount += commands.size();
        submittedLines.assign(commands.begin(), commands.end());
    }

    void SubmitScreenQuads(
        std::span<const kirin::ScreenQuadCommand> commands) override {
        ++rectangleBatchCount;
        submittedRectangleCount += commands.size();
        for (const kirin::ScreenQuadCommand& command : commands) {
            if (command.texture != nullptr) {
                ++submittedTexturedRectangleCount;
            }
        }
    }

    std::string_view Name() const override {
        return "test";
    }

    const kirin::Texture* activeTarget{};
    std::size_t beginCount{};
    std::size_t endCount{};
    std::size_t lineBatchCount{};
    std::size_t submittedLineCount{};
    std::size_t rectangleBatchCount{};
    std::size_t submittedRectangleCount{};
    std::size_t submittedTexturedRectangleCount{};
    std::size_t textureCreateCount{};
    std::size_t spriteBatchCount{};
    std::vector<kirin::SpriteCommand> submittedSprites;
    std::vector<kirin::LineCommand> submittedLines;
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
    loadedScene->PlayAnimation(
        drawing, "pulse",
        kirin::AnimationPlaybackCallbacks{
            .onMarker = [&markerCalled](kirin::Entity player,
                                       kirin::AnimationMarkerId marker) {
                markerCalled =
                    player.IsValid() &&
                    marker == kirin::AnimationMarkerId::FromString("pulse_peak");
            },
        });
    if (!loadedScene->IsAnimationPlaying(drawing, "pulse")) {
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

    renderer.BeginFrame(camera);
    renderer.DrawLine({0.0F, 0.0F}, {1.0F, 2.0F});
    renderer.DrawRectangle({2.0F, 3.0F, 4.0F, 5.0F}, 2.0F);
    renderer.DrawCircle({10.0F, 20.0F}, 5.0F, 3.0F, {128, 0, 0, 255}, 8U);
    renderer.EndFrame();

    const auto& outline = testBackendPointer->submittedLines;
    if (outline.size() != 13U || outline[0].thickness != 1.0F ||
        outline[3].start != kirin::Vec2{6.0F, 8.0F} ||
        outline[4].end != outline[1].start ||
        outline[5].start != kirin::Vec2{15.0F, 20.0F} ||
        outline.back().end != outline[5].start ||
        outline.back().thickness != 3.0F || outline.back().color.red != 128U) {
        return EXIT_FAILURE;
    }

    const std::shared_ptr<kirin::Texture> spriteTexture =
        std::make_shared<TestTexture>(32U, 16U);
    renderer.BeginFrame(kirin::Camera2D{});
    renderer.SubmitSprite(kirin::SpriteCommand{
        .texture = spriteTexture.get(),
        .source = {0.0F, 0.0F, 32.0F, 16.0F},
        .position = {20.0F, 30.0F},
        .size = {32.0F, 16.0F},
        .layer = 3,
    });
    renderer.SubmitSprite(kirin::SpriteCommand{
        .texture = spriteTexture.get(),
        .source = {0.0F, 0.0F, 16.0F, 16.0F},
        .position = {10.0F, 15.0F},
        .size = {16.0F, 16.0F},
        .layer = -1,
    });
    if (testBackendPointer->spriteBatchCount != 0U) {
        return EXIT_FAILURE;
    }
    renderer.EndFrame();
    if (testBackendPointer->spriteBatchCount != 1U ||
        testBackendPointer->submittedSprites.size() != 2U ||
        testBackendPointer->submittedSprites[0].layer != -1 ||
        testBackendPointer->submittedSprites[1].layer != 3) {
        return EXIT_FAILURE;
    }

    kirin::Scene spriteScene("Sprite test");
    kirin::Entity spriteParent = spriteScene.CreateEntity("Sprite parent");
    kirin::Entity spriteEntity = spriteScene.CreateEntity("Sprite");
    spriteParent.GetComponent<kirin::Transform2DComponent>().position =
        {100.0F, 50.0F};
    spriteParent.GetComponent<kirin::Transform2DComponent>().scale =
        {2.0F, 3.0F};
    spriteEntity.GetComponent<kirin::Transform2DComponent>().position =
        {5.0F, 4.0F};
    spriteEntity.AddComponent<kirin::SpriteRendererComponent>(
        kirin::SpriteRendererComponent{
            .texture = spriteTexture,
            .size = {10.0F, 8.0F},
            .layer = 7,
        });
    spriteScene.SetParent(spriteEntity, spriteParent);
    spriteScene.Start();
    renderer.BeginFrame(kirin::Camera2D{});
    spriteScene.Render(renderer);
    renderer.EndFrame();
    const kirin::SpriteCommand& submittedSprite =
        testBackendPointer->submittedSprites.back();
    if (testBackendPointer->spriteBatchCount != 2U ||
        submittedSprite.position != kirin::Vec2{110.0F, 62.0F} ||
        submittedSprite.size != kirin::Vec2{20.0F, 24.0F} ||
        submittedSprite.source.width != 32.0F ||
        submittedSprite.source.height != 16.0F || submittedSprite.layer != 7) {
        return EXIT_FAILURE;
    }

    bool buttonClicked = false;
    kirin::ui::UISurface uiSurface;
    const std::filesystem::path fontPath =
        std::filesystem::path(KIRIN_TEST_PROJECT_DIR) /
        "assets/fonts/PixelOperatorMono8-Bold.ttf";
    const std::shared_ptr<kirin::ui::Font> font =
        kirin::ui::Font::Load(fontPath, 24U);
    const kirin::ui::TextLayout textLayout = font->Layout("Attack");
    if (textLayout.size.width <= 0.0F || textLayout.size.height <= 0.0F ||
        textLayout.glyphs.size() != 6U) {
        return EXIT_FAILURE;
    }
    uiSurface.SetTheme(kirin::ui::Theme{
        .font = font,
        .textColor = kirin::Color{240, 242, 247, 255},
    });
    uiSurface.Resize(kirin::ui::Size{300.0F, 200.0F});
    uiSurface.SetRoot(kirin::ui::Center(kirin::ui::Button(
        "Attack",
        [&buttonClicked]() {
            buttonClicked = true;
        })));
    uiSurface.UpdateLayout();

    static_cast<void>(uiSurface.HandleEvent(
        kirin::Event{kirin::MouseMovedEvent{150.0F, 100.0F}}));
    static_cast<void>(uiSurface.HandleEvent(
        kirin::Event{kirin::MouseButtonPressedEvent{kirin::MouseButton::Left}}));
    static_cast<void>(uiSurface.HandleEvent(
        kirin::Event{kirin::MouseButtonReleasedEvent{kirin::MouseButton::Left}}));
    if (!buttonClicked || uiSurface.FocusedWidget() == nullptr) {
        return EXIT_FAILURE;
    }

    renderer.BeginFrame(kirin::Camera2D{});
    uiSurface.Paint(renderer);
    if (testBackendPointer->rectangleBatchCount != 0U) {
        return EXIT_FAILURE;
    }
    renderer.EndFrame();
    if (testBackendPointer->rectangleBatchCount != 1U ||
        testBackendPointer->submittedRectangleCount != 7U ||
        testBackendPointer->submittedTexturedRectangleCount != 6U ||
        testBackendPointer->textureCreateCount != 1U) {
        return EXIT_FAILURE;
    }

    constexpr kirin::Vec2 origin{};
    static_assert(origin == kirin::Vec2{});
    return EXIT_SUCCESS;
}
