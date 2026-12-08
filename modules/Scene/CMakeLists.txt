add_library(KirinScene OBJECT
    AnimationSystem.cpp
    Entity.cpp
    LineRenderSystem.cpp
    Scene.cpp
    SceneLoader.cpp
    SpriteRenderSystem.cpp
)
kirin_configure_module(KirinScene)
target_link_libraries(KirinScene
    PUBLIC KirinECS KirinMath KirinRenderer
    PRIVATE nlohmann_json::nlohmann_json
)
