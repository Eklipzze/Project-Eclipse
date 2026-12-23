cmake_minimum_required(VERSION 3.25)
project(ProjectEclipse VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Dependencies -----------------------------------------------------------
include(FetchContent)

# GLFW: window, OpenGL context and input. Downloaded on first configure.
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.5.1
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(glfw)

# GLAD: OpenGL function loader (generated code, committed to the repo).
add_library(glad STATIC external/glad/src/gl.c)
target_include_directories(glad SYSTEM PUBLIC external/glad/include)

# --- Project Eclipse --------------------------------------------------------
add_executable(ProjectEclipse src/main.cpp)
target_link_libraries(ProjectEclipse PRIVATE glad glfw)

if(MSVC)
    target_compile_options(ProjectEclipse PRIVATE /W4 /permissive-)
    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT ProjectEclipse)
else()
    target_compile_options(ProjectEclipse PRIVATE -Wall -Wextra -Wpedantic)
endif()
