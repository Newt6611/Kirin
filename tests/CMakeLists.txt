add_executable(KirinEngineTests EngineTests.cpp)
target_link_libraries(KirinEngineTests PRIVATE Kirin::Engine)
target_compile_definitions(KirinEngineTests
    PRIVATE KIRIN_TEST_PROJECT_DIR="${PROJECT_SOURCE_DIR}"
)
kirin_enable_warnings(KirinEngineTests)
add_test(NAME Kirin.EngineSkeleton COMMAND KirinEngineTests)

add_executable(KirinDesktopTests DesktopTests.cpp)
target_link_libraries(KirinDesktopTests PRIVATE Kirin::Engine SDL3::SDL3)
kirin_enable_warnings(KirinDesktopTests)
add_test(NAME Kirin.DesktopFeatures COMMAND KirinDesktopTests)
set_tests_properties(Kirin.DesktopFeatures PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software"
)
