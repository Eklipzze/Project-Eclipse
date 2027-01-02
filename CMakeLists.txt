# Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
# All rights reserved. See the LICENSE file in the main folder of the project.

cmake_minimum_required(VERSION 3.28)

# --- Options ----------------------------------------------------------------
option(ECLIPSE_BUILD_TESTS "Build the automated tests (downloads doctest)" ON)

# --- vcpkg ------------------------------------------------------------------
# Use a pinned copy in build/vcpkg rather than whichever one is installed, so
# every machine builds the same libraries. Must run before project().
# When updating, change GIT_TAG and "builtin-baseline" in vcpkg.json together.
include(FetchContent)
FetchContent_Declare(vcpkg
    GIT_REPOSITORY https://github.com/microsoft/vcpkg.git
    GIT_TAG        2026.10.16
    GIT_SHALLOW    TRUE
    SOURCE_DIR     "${CMAKE_SOURCE_DIR}/build/vcpkg"
)
FetchContent_MakeAvailable(vcpkg)
unset(ENV{VCPKG_ROOT}) # Visual Studio's shell points this at its own older copy
set(CMAKE_TOOLCHAIN_FILE "${vcpkg_SOURCE_DIR}/scripts/buildsystems/vcpkg.cmake"
    CACHE FILEPATH "vcpkg toolchain")

# Our own library settings for Linux. Windows uses vcpkg's normal ones.
set(VCPKG_OVERLAY_TRIPLETS "${CMAKE_SOURCE_DIR}/cmake/triplets")

if(ECLIPSE_BUILD_TESTS)
    list(APPEND VCPKG_MANIFEST_FEATURES "tests") # adds doctest, see vcpkg.json
endif()

project(ProjectEclipse VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Release builds ---------------------------------------------------------
# Debug symbols, so a crash file from a player shows the line that crashed. /DEBUG turns
# off two optimizations, so turn them back on.
if(MSVC)
    add_compile_options("$<$<CONFIG:Release>:/Zi>")
    add_link_options("$<$<CONFIG:Release>:/DEBUG;/OPT:REF;/OPT:ICF>")
else()
    add_compile_options("$<$<CONFIG:Release>:-g>")
endif()

# --- Dependencies -----------------------------------------------------------
# Libraries are listed in vcpkg.json; vcpkg builds them on first configure.

# 3.2.12 added the whole wheel steps that sdl_input.cpp uses.
find_package(SDL3 3.2.12 CONFIG REQUIRED)

# GLM: vectors, matrices and rotations
find_package(glm CONFIG REQUIRED)

# GLAD: OpenGL function loader (generated code, committed to the repo).
add_library(glad STATIC external/glad/src/gl.c)
target_include_directories(glad SYSTEM PUBLIC external/glad/include)

# --- Compiler warnings ------------------------------------------------------
# Every Project Eclipse target calls this, so they all use the same warnings.
function(eclipse_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# --- Engine -----------------------------------------------------------------
add_subdirectory(engine/platform)
add_subdirectory(engine/core)

# --- Game -------------------------------------------------------------------
add_executable(ProjectEclipse game/main.cpp)
target_link_libraries(ProjectEclipse PRIVATE eclipse_core glad)
eclipse_set_warnings(ProjectEclipse)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT ProjectEclipse)

# --- Tests ------------------------------------------------------------------
if(ECLIPSE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests/unit)
    add_subdirectory(tests/integration)
endif()


# --- Spike for #100, never merged -------------------------------------------
find_package(recastnavigation CONFIG REQUIRED)
add_executable(spike_recast spikes/recast/main.cpp)
target_link_libraries(spike_recast PRIVATE eclipse_core RecastNavigation::Recast
                                           RecastNavigation::Detour)
eclipse_set_warnings(spike_recast)

# "cmake --build --preset release --target run_spike_recast" builds and runs it
add_custom_target(run_spike_recast COMMAND spike_recast)