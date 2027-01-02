# Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
# All rights reserved. See the LICENSE file in the main folder of the project.

# Core (Layer 1): the shared services that every other part uses.
add_library(eclipse_core STATIC
    src/log.cpp
    src/log_file.cpp
    src/terminal_output.cpp
    src/assert.cpp
    src/transform.cpp
    src/bounds.cpp
    src/random.cpp
    src/memory.cpp
)

target_include_directories(eclipse_core PUBLIC include)
# GLM is PUBLIC, because math.h includes it
target_link_libraries(eclipse_core PUBLIC eclipse_platform glm::glm-header-only)

# Without this, a new glm::vec3 holds random numbers. PUBLIC, so every file that uses Core
# has the same setting, whatever it includes first
target_compile_definitions(eclipse_core PUBLIC GLM_FORCE_CTOR_INIT)


# Written down only once, in the main CMakeLists.txt
target_compile_definitions(eclipse_core PRIVATE ECLIPSE_VERSION="${PROJECT_VERSION}")
eclipse_set_warnings(eclipse_core)