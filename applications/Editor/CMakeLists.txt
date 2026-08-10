add_executable(KirinEditor EditorApplication.cpp)
target_link_libraries(KirinEditor PRIVATE Kirin::Engine)
kirin_enable_warnings(KirinEditor)
set_target_properties(KirinEditor PROPERTIES OUTPUT_NAME Editor)
