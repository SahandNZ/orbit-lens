# OrbitLens

A C++20 desktop GPS orbit simulator in development. Phase 2 adds an interactive Earth,
a smoothed orbit camera and GLSL daylight shading. Drag to rotate, scroll to
zoom and press R to reset. View controls the atmospheric rim and vertical sync.
The solar direction is fixed, stars are decorative and the globe is spherical.
Satellite propagation, Live and Replay are planned in [ROADMAP.md](ROADMAP.md).

![OpenGL framebuffer preview](docs/earth.png)

## Credits

The [NASA WorldWind Blue Marble texture](https://github.com/NASAWorldWind/WebWorldWind/blob/develop/images/BMNG_world.topo.bathy.200405.3.2048x1024.jpg)
shows May 2004 at 2048 × 1024. Credit NASA Earth Observatory, Blue Marble Next Generation.
The JPEG decoder is [stb_image](https://github.com/nothings/stb/blob/f0569113c93ad095470c54bf34a17b36646bbbb5/stb_image.h)
with license terms in the header.

## Build and run on macOS

Use Xcode Command Line Tools, CMake 3.24+, Ninja and Python 3 with Jinja2.
From the project root, create a virtual environment if needed.

```sh
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install Jinja2==3.1.6
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DPython_EXECUTABLE="$(python3 -c 'import sys; print(sys.executable)')"
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/OrbitLens
```

The first configure downloads GLFW 3.4, GLM 1.0.1, GLAD 2.0.8, Dear ImGui
1.91.9b and GoogleTest 1.16.0 from GitHub. CMake checks archive hashes in
[third_party](third_party/CMakeLists.txt). GLAD generates the loader from its
bundled registry using the selected Python interpreter. Use a separate build
directory when changing architecture. On Apple Silicon use a native arm64 shell.

## Checks

The geometry suite checks triangle winding, the texture seam, camera limits
and reset without opening a window. The desktop and startup tests need a
graphical login even though their windows are hidden. They check pixel readback,
the rendered globe, context profile, close flag and three frames with ImGui.
The desktop test writes preview.tga in the build directory. Run the executable
with the source tree present because shaders and assets use build-time paths.

For manual review, resize the window, drag across the seam and near both poles,
zoom, reset and verify that menu interaction leaves the camera still. Press
Escape to quit. The toolbar displays framebuffer dimensions and frame rate.

Phase 2 passed all three CTest suites on macOS 15.8.3, x86_64, Apple Clang 17,
CMake 4.4.4 and Intel Iris Plus Graphics 645. Native arm64 validation and
interactive input review remain open.
