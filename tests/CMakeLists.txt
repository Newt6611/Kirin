add_executable(KirinEngineTests EngineTests.cpp)
target_link_libraries(KirinEngineTests PRIVATE Kirin::Engine)
target_compile_definitions(KirinEngineTests
    PRIVATE KIRIN_TEST_PROJECT_DIR="${PROJECT_SOURCE_DIR}"
)
kirin_enable_warnings(KirinEngineTests)
add_test(NAME Kirin.EngineSkeleton COMMAND KirinEngineTests)
