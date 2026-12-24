cmake_minimum_required(VERSION 3.28)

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

project(ProjectEclipse VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Dependencies -----------------------------------------------------------
# Libraries are listed in vcpkg.json; vcpkg builds them on first configure.

# SDL3: window, OpenGL context, input and audio devices.
find_package(SDL3 CONFIG REQUIRED)

# GLAD: OpenGL function loader (generated code, committed to the repo).
add_library(glad STATIC external/glad/src/gl.c)
target_include_directories(glad SYSTEM PUBLIC external/glad/include)

# --- Project Eclipse --------------------------------------------------------
add_executable(ProjectEclipse game/main.cpp)
target_link_libraries(ProjectEclipse PRIVATE glad SDL3::SDL3)

if(MSVC)
    target_compile_options(ProjectEclipse PRIVATE /W4 /permissive-)
    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT ProjectEclipse)
else()
    target_compile_options(ProjectEclipse PRIVATE -Wall -Wextra -Wpedantic)
endif()
