add_library(KirinECS OBJECT ECS.cpp)
kirin_configure_module(KirinECS)
target_link_libraries(KirinECS PUBLIC EnTT::EnTT)
