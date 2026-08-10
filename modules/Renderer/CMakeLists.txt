add_library(KirinRlgl STATIC Rlgl.cpp)
target_compile_features(KirinRlgl PUBLIC cxx_std_20)
target_include_directories(KirinRlgl PRIVATE "${PROJECT_SOURCE_DIR}/external/raylib/src")

add_library(KirinRenderer OBJECT Renderer.cpp RlglRenderBackend.cpp)
kirin_configure_module(KirinRenderer)
target_include_directories(KirinRenderer PRIVATE "${PROJECT_SOURCE_DIR}/external/raylib/src")
target_link_libraries(KirinRenderer PUBLIC KirinMath KirinPlatform PRIVATE KirinRlgl)
