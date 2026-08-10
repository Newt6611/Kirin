add_library(KirinCore OBJECT
    FileSystem.cpp
    LayerStack.cpp
    Log.cpp
    Time.cpp
    UUID.cpp
)
kirin_configure_module(KirinCore)
target_link_libraries(KirinCore PUBLIC KirinEvents KirinInput)
