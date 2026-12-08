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

set(KIRIN_FREETYPE_SOURCE_DIR "${PROJECT_SOURCE_DIR}/external/freetype")

if(NOT EXISTS "${KIRIN_FREETYPE_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "FreeType submodule is missing. Run: git submodule update --init --recursive"
    )
endif()

set(FT_DISABLE_ZLIB ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)

add_subdirectory(
    "${KIRIN_FREETYPE_SOURCE_DIR}"
    "${PROJECT_BINARY_DIR}/_deps/freetype-build"
    EXCLUDE_FROM_ALL
)

set(KIRIN_HARFBUZZ_SOURCE_DIR "${PROJECT_SOURCE_DIR}/external/harfbuzz")

if(NOT EXISTS "${KIRIN_HARFBUZZ_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "HarfBuzz submodule is missing. Run: git submodule update --init --recursive"
    )
endif()

set(HB_HAVE_FREETYPE ON CACHE BOOL "" FORCE)
set(HB_BUILD_UTILS OFF CACHE BOOL "" FORCE)
set(HB_BUILD_SUBSET OFF CACHE BOOL "" FORCE)
set(HB_BUILD_RASTER OFF CACHE BOOL "" FORCE)
set(HB_BUILD_VECTOR OFF CACHE BOOL "" FORCE)
set(HB_BUILD_GPU OFF CACHE BOOL "" FORCE)

add_subdirectory(
    "${KIRIN_HARFBUZZ_SOURCE_DIR}"
    "${PROJECT_BINARY_DIR}/_deps/harfbuzz-build"
    EXCLUDE_FROM_ALL
)
