add_library(KirinRuntime OBJECT
    Application.cpp
    EntryPoint.cpp
)
kirin_configure_module(KirinRuntime)
target_link_libraries(KirinRuntime
    PUBLIC KirinCore KirinPlatform KirinRenderer KirinScene KirinUI
)
