add_library(KirinPlatform OBJECT SDLPlatform.cpp)
kirin_configure_module(KirinPlatform)
target_link_libraries(KirinPlatform
    PUBLIC KirinCore KirinEvents KirinInput
    PRIVATE SDL3::SDL3
)

