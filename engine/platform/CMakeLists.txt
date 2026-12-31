# Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
# All rights reserved. See the LICENSE file in the main folder of the project.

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
    src/fixed_step.cpp
    src/thread_name.cpp
    src/crash_handler.cpp
    src/terminal.cpp
    src/message_box.cpp
)


# Crash files work completely differently on each system.
if(WIN32)
    target_sources(eclipse_platform PRIVATE src/crash_handler_windows.cpp)
    target_link_libraries(eclipse_platform PRIVATE dbghelp)
else()
    target_sources(eclipse_platform PRIVATE src/crash_handler_linux.cpp)
endif()

target_include_directories(eclipse_platform PUBLIC include)
target_link_libraries(eclipse_platform PRIVATE SDL3::SDL3)
eclipse_set_warnings(eclipse_platform)
