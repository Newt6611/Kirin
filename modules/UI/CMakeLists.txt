add_library(KirinUI OBJECT
    Font.cpp
    Geometry.cpp
    UIDrawList.cpp
    UIEvent.cpp
    UISurface.cpp
    Widget.cpp
    Widgets.cpp
)
kirin_configure_module(KirinUI)
target_link_libraries(KirinUI
    PUBLIC KirinEvents KirinMath KirinRenderer
    PRIVATE freetype harfbuzz
)
