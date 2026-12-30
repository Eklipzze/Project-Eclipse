# Core (Layer 1): the shared services that every other part uses.
add_library(eclipse_core STATIC
    src/log.cpp
)

target_include_directories(eclipse_core PUBLIC include)
target_link_libraries(eclipse_core PUBLIC eclipse_platform)
eclipse_set_warnings(eclipse_core)