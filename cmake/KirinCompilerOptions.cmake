function(kirin_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /permissive- /wd4100)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror
            -Wno-unused-parameter
        )
    endif()

    if(KIRIN_ENABLE_CLANG_TIDY)
        find_program(KIRIN_CLANG_TIDY clang-tidy REQUIRED)
        set_target_properties(${target} PROPERTIES
            CXX_CLANG_TIDY "${KIRIN_CLANG_TIDY};--config-file=${PROJECT_SOURCE_DIR}/.clang-tidy"
        )
    endif()
endfunction()

function(kirin_configure_module target)
    target_compile_features(${target} PUBLIC cxx_std_20)
    target_include_directories(${target} PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/modules>
    )
    kirin_enable_warnings(${target})
endfunction()
