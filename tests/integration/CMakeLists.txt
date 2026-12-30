# Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
# All rights reserved. See the LICENSE file in the main folder of the project.

find_package(doctest CONFIG REQUIRED)

add_executable(eclipse_integration_tests
    main.cpp
    platform/sdl_window_test.cpp
    platform/window_mode_test.cpp
    platform/window_vsync_test.cpp
    platform/window_resolution_test.cpp
    platform/input_test.cpp
)

target_link_libraries(eclipse_integration_tests PRIVATE
    eclipse_platform glad SDL3::SDL3 doctest::doctest)
eclipse_set_warnings(eclipse_integration_tests)

add_test(NAME integration_tests COMMAND eclipse_integration_tests)

# The program exits with 77 on computers without OpenGL 4.6.
set_tests_properties(integration_tests PROPERTIES SKIP_RETURN_CODE 77)