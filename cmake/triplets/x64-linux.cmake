# vcpkg's normal x64-linux settings, plus the SDL features below.
set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_CMAKE_SYSTEM_NAME Linux)

# vcpkg's SDL3 package turns these features off. The game needs the X11 ones to list and
# change resolutions (XRandR) and for mouse input and cursors, and libudev to find controllers.
if(PORT STREQUAL "sdl3")
    list(APPEND VCPKG_CMAKE_CONFIGURE_OPTIONS
        -DSDL_X11_XRANDR=ON
        -DSDL_X11_XINPUT=ON
        -DSDL_X11_XFIXES=ON
        -DSDL_X11_XCURSOR=ON
        -DSDL_X11_XSCRNSAVER=ON
        -DSDL_LIBUDEV=ON
    )
endif()