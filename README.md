# Project-Eclipse

3D game engine built on C++20 and OpenGL 4.6.

## Requirements

- Git
- CMake 3.25+
- Visual Studio 2022 with the **Desktop development with C++** workload (includes CMake)
- A GPU and driver supporting OpenGL 4.6

The first configure needs an internet connection to download GLFW.

## Build and run

From a **Developer PowerShell for VS 2022**:

```powershell
cmake --preset vs2022
cmake --build --preset debug
.\build\vs2022\Debug\ProjectEclipse.exe
```

You should get an empty dark window. Press Escape to close it.

You can also open the folder in Visual Studio, or in VS Code with the CMake Tools
extension, and select the `vs2022` preset.

## Layout

| Path | Contents |
| --- | --- |
| `src/` | Source Code |
| `external/glad/` | Generated OpenGL 4.6 core loader (GLAD 2.0.8); do not edit by hand |
| `CMakeLists.txt` | Build definition; GLFW is fetched here |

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
