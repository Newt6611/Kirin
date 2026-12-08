add_library(KirinRenderer OBJECT Renderer.cpp SDLRenderBackend.cpp)
kirin_configure_module(KirinRenderer)
target_link_libraries(KirinRenderer PUBLIC KirinMath PRIVATE KirinPlatform SDL3::SDL3)
