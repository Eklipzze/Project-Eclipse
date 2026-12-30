# Project-Eclipse

3D game engine built on C++20 and OpenGL 4.6.

## Requirements

All platforms:

- Git and [Git LFS](https://git-lfs.com) (run `git lfs install` inside the project folder after cloning)
- CMake 3.28+
- A GPU and driver supporting OpenGL 4.6

You do not need to install vcpkg. The first configure downloads a pinned copy and builds
the libraries listed in `vcpkg.json`, so it needs an internet connection and takes a few
minutes. This includes SDL3, which must be 3.2.12 or newer.

Windows:

- Visual Studio 2022 (tested with 17.11) with the **Desktop development with C++** workload (includes CMake)

Linux:

- GCC 13+ or Clang 17+
- Build tools and the headers SDL3 needs. On Ubuntu or Debian:

  ```bash
  sudo apt install build-essential git git-lfs cmake pkg-config curl zip unzip tar \
      autoconf autoconf-archive automake libtool libltdl-dev \
      bison flex python3 python3-venv \
      libx11-dev libxext-dev libxft-dev libxrandr-dev libxcursor-dev \
      libxfixes-dev libxi-dev libxss-dev libxtst-dev \
      libwayland-dev libxkbcommon-dev libegl1-mesa-dev \
      libibus-1.0-dev libudev-dev
  ```

You do not need to install vcpkg. The first configure downloads a pinned copy and builds
the libraries listed in `vcpkg.json`, so it needs an internet connection and takes a few
minutes.

## Build and run

On Windows, use a **Developer PowerShell for VS 2022**. The build commands are the same everywhere:

```
cmake --preset default
cmake --build --preset default
```

Then run the game:

```
.\build\default\Debug\ProjectEclipse.exe     # Windows
./build/default/ProjectEclipse                # Linux
```

You should get an empty dark window. Close it with the X button.

For an optimized build, use the `release` preset in place of `default`. You can also open the
folder in Visual Studio, or in VS Code with the CMake Tools extension, and pick a preset there.

## Run the tests

Build first, then run:

```
ctest --preset default
```

The tests use [doctest](https://github.com/doctest/doctest). Unit tests live in `tests/unit`, in a
folder for each engine part. Integration tests live in `tests/integration`. They open real windows
and are skipped on computers without OpenGL 4.6. Add new test files to the `CMakeLists.txt` in
the same folder.

The `default` preset builds the tests and the `release` preset does not. To turn them off
in a `default` build, configure with:

```
cmake --preset default -DECLIPSE_BUILD_TESTS=OFF
```

CMake remembers this setting. Use `ON` to turn the tests back on.

## Layout

| Path | Contents |
| --- | --- |
| `engine/` | Engine layers: `platform`, `core`, `resources`, `world` |
| `game/` | `gameplay` systems, `presentation`, and `main.cpp` |
| `tools/` | `editor`, `pipeline` and `navbake` |
| `art-source/` | Editable art and audio files, which never ship with the game |
| `content/Eclipse/` | Base game content pack |
| `tests/` | `unit`, `integration` and `benchmarks` |
| `docs/` | User specification, design document, lore and modding docs |
| `external/glad/` | Generated OpenGL 4.6 core loader (GLAD 2.0.8); do not edit by hand |
| `cmake/triplets/` | Library build settings for Linux |
| `vcpkg.json` | Library list |

The full layout is described in section 13.1 of the Design Document. Empty folders hold a
`.gitkeep` file so Git tracks them; delete it when you add the first real file.

## Contributing

**Do not commit directly to `main`.** All work goes through a branch and a pull request (PR).

1. Start from an up-to-date `main`:

   ```powershell
   git checkout main
   git pull
   ```

2. Create a branch for your work, with a short descriptive name:

   ```powershell
   git checkout -b feature/camera-controls
   ```

   Use `feature/` for new work and `fix/` for bug fixes.

3. Make sure the project builds and runs, then commit and push your branch:

   ```powershell
   git push -u origin feature/camera-controls
   ```

4. Open a PR into `main` on GitHub that describes what you changed and how you tested it.

5. Wait for CI. Every PR is built on Windows (MSVC) and Linux (GCC and Clang), and all three
   builds must pass before merging. If one fails, open its log from the PR's **Checks** tab.

### Copyright notice

Start every new C++ file with this notice, above `#pragma once`:

```cpp
// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.
```

In `CMakeLists.txt`, Lua and other files, use the same text with that language's comment
marks. The year is when the file was made, and does not change later. Do not add the notice
to other people's code, such as `external/`, or to `cmake/triplets/`, because a change there
makes every library rebuild.

## License

Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
All rights reserved. See [LICENSE](LICENSE). This is not open-source software.
