add_library(KirinInput OBJECT Input.cpp)
kirin_configure_module(KirinInput)
target_link_libraries(KirinInput PUBLIC KirinMath)

