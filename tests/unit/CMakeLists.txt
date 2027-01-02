# Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
# All rights reserved. See the LICENSE file in the main folder of the project.

# Unit tests: fast checks of single parts, with no window needed.
find_package(doctest CONFIG REQUIRED)

add_executable(eclipse_unit_tests
    main.cpp
    platform/os_info_test.cpp
    platform/result_test.cpp
    platform/window_test.cpp
    platform/sdl_window_test.cpp
    platform/resolutions_test.cpp
    platform/input_test.cpp
    platform/input_bindings_test.cpp
    platform/action_state_test.cpp
    platform/sdl_input_test.cpp
    platform/stick_test.cpp
    platform/input_bindings_text_test.cpp
    platform/file_system_test.cpp
    platform/file_name_test.cpp
    platform/sdl_file_system_test.cpp
    platform/settings_file_test.cpp
    platform/fixed_step_test.cpp
    platform/thread_name_test.cpp
    platform/crash_file_test.cpp
    platform/terminal_test.cpp
    core/log_test.cpp
    core/log_file_test.cpp
    core/terminal_output_test.cpp
    core/assert_test.cpp
    core/math_test.cpp
    core/transform_test.cpp
    core/bounds_test.cpp
    core/random_test.cpp
    core/memory_test.cpp
)

target_link_libraries(eclipse_unit_tests PRIVATE eclipse_core SDL3::SDL3 doctest::doctest)
# For tests of private headers.
target_include_directories(eclipse_unit_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/engine/platform/src
    ${PROJECT_SOURCE_DIR}/engine/core/src)
eclipse_set_warnings(eclipse_unit_tests)

add_test(NAME unit_tests COMMAND eclipse_unit_tests)

# A program of its own, because a failed assertion stops the whole program.
add_executable(eclipse_assert_stop_test core/assert_stop_test.cpp)
target_link_libraries(eclipse_assert_stop_test PRIVATE eclipse_core)
eclipse_set_warnings(eclipse_assert_stop_test)

add_test(NAME unit_assert_stop COMMAND eclipse_assert_stop_test)

# Crashes on purpose, so it is also a program of its own.
add_executable(eclipse_crash_test platform/crash_test.cpp)
target_link_libraries(eclipse_crash_test PRIVATE eclipse_core)
target_include_directories(eclipse_crash_test PRIVATE ${PROJECT_SOURCE_DIR}/engine/platform/src)
eclipse_set_warnings(eclipse_crash_test)

foreach(kind null_pointer assertion exception invalid_parameter null_function
        stack_overflow thread_stack_overflow two_threads busy_threads)
    add_test(NAME unit_crash_${kind} COMMAND ${CMAKE_COMMAND}
        -D PROGRAM=$<TARGET_FILE:eclipse_crash_test>
        -D KIND=${kind}
        -D FOLDER=${CMAKE_CURRENT_BINARY_DIR}/crash_${kind}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/platform/crash_test.cmake)
endforeach()
