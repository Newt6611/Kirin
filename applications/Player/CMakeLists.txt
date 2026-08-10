add_executable(KirinPlayer PlayerApplication.cpp)
target_link_libraries(KirinPlayer PRIVATE Kirin::Engine)
kirin_enable_warnings(KirinPlayer)
set_target_properties(KirinPlayer PROPERTIES OUTPUT_NAME Player)
