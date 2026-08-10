cmake_minimum_required(VERSION 3.28)

project(Kirin VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(KIRIN_BUILD_APPLICATIONS "Build Kirin applications" ON)
option(KIRIN_BUILD_TESTS "Build Kirin tests" ON)
option(KIRIN_ENABLE_CLANG_TIDY "Run clang-tidy while compiling" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(KirinCompilerOptions)
include(KirinDependencies)

find_program(KIRIN_CLANG_FORMAT clang-format)
if(KIRIN_CLANG_FORMAT)
    file(GLOB_RECURSE KIRIN_FORMAT_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/applications/*.[ch]pp"
        "${CMAKE_CURRENT_SOURCE_DIR}/modules/*.[ch]pp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.[ch]pp"
    )
    add_custom_target(format
        COMMAND ${KIRIN_CLANG_FORMAT} -i ${KIRIN_FORMAT_SOURCES}
        COMMENT "Formatting Kirin sources"
        VERBATIM
    )
endif()

set(KIRIN_MODULES
    Core
    Math
    Events
    Input
    Platform
    Renderer
    Asset
    ECS
    Scene
    Audio
    Utils
    Runtime
)

foreach(module IN LISTS KIRIN_MODULES)
    add_subdirectory("modules/${module}")
endforeach()

add_library(KirinEngine STATIC)
add_library(Kirin::Engine ALIAS KirinEngine)

foreach(module IN LISTS KIRIN_MODULES)
    target_sources(KirinEngine PRIVATE $<TARGET_OBJECTS:Kirin${module}>)
endforeach()

target_include_directories(KirinEngine
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/modules>
)
target_link_libraries(KirinEngine
    PUBLIC EnTT::EnTT
    PRIVATE SDL3::SDL3 KirinRlgl
)
target_compile_features(KirinEngine PUBLIC cxx_std_20)
kirin_enable_warnings(KirinEngine)

if(KIRIN_BUILD_APPLICATIONS)
    add_subdirectory(applications/Editor)
    add_subdirectory(applications/Player)
    add_subdirectory(applications/Launcher)
endif()

if(KIRIN_BUILD_TESTS)
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()
endif()
