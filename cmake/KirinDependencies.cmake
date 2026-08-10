set(KIRIN_SDL_SOURCE_DIR "${PROJECT_SOURCE_DIR}/external/SDL")

if(NOT EXISTS "${KIRIN_SDL_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "SDL submodule is missing. Run: git submodule update --init --recursive"
    )
endif()

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)

add_subdirectory(
    "${KIRIN_SDL_SOURCE_DIR}"
    "${PROJECT_BINARY_DIR}/_deps/sdl3-build"
    EXCLUDE_FROM_ALL
)

set(KIRIN_ENTT_SOURCE_DIR "${PROJECT_SOURCE_DIR}/external/entt")

if(NOT EXISTS "${KIRIN_ENTT_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "EnTT submodule is missing. Run: git submodule update --init --recursive"
    )
endif()

set(ENTT_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(ENTT_BUILD_TESTBED OFF CACHE BOOL "" FORCE)
set(ENTT_BUILD_DOCS OFF CACHE BOOL "" FORCE)

add_subdirectory(
    "${KIRIN_ENTT_SOURCE_DIR}"
    "${PROJECT_BINARY_DIR}/_deps/entt-build"
    EXCLUDE_FROM_ALL
)

set(KIRIN_JSON_SOURCE_DIR "${PROJECT_SOURCE_DIR}/external/json")

if(NOT EXISTS "${KIRIN_JSON_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "JSON submodule is missing. Run: git submodule update --init --recursive"
    )
endif()

set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
set(JSON_Install OFF CACHE BOOL "" FORCE)

add_subdirectory(
    "${KIRIN_JSON_SOURCE_DIR}"
    "${PROJECT_BINARY_DIR}/_deps/json-build"
    EXCLUDE_FROM_ALL
)
