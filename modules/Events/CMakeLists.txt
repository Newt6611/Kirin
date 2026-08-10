add_library(KirinEvents OBJECT Event.cpp)
kirin_configure_module(KirinEvents)
target_link_libraries(KirinEvents PUBLIC KirinInput)
