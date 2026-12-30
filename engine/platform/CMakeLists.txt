# Platform (Layer 0): hides the differences between Windows and Linux.
add_library(eclipse_platform STATIC
    src/os_info.cpp
    src/placeholder_window.cpp
    src/sdl_window.cpp
    src/placeholder_input.cpp
    src/input_bindings.cpp
    src/action_state.cpp
    src/sdl_input.cpp
    src/input_bindings_text.cpp
    src/file_system.cpp
    src/file_name.cpp
    src/placeholder_file_system.cpp
    src/sdl_file_system.cpp
    src/settings_file.cpp
)

target_include_directories(eclipse_platform PUBLIC include)
target_link_libraries(eclipse_platform PRIVATE SDL3::SDL3)
eclipse_set_warnings(eclipse_platform)
