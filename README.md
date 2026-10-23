# OrbitLens

A C++20 desktop GPS orbit simulator in development. Phase 1 provides an OpenGL
4.1 Core window and a Dear ImGui diagnostic overlay. See [ROADMAP.md](ROADMAP.md)
for the architecture, validation plan and upcoming features.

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

Both tests need a logged-in graphical session even though the windows are
hidden. The desktop test checks the context profile, pixel readback and close
flag. The startup test runs the application for three frames and checks GL errors.

For a manual check, resize the window and confirm that the logo remains centered
and the toolbar reports framebuffer pixels. Toggle View > Vertical sync, minimize
and restore the window, then press Escape to quit. FPS is diagnostic only.

Phase 1 passed both automated tests on macOS 15.8.3, x86_64, Apple Clang 17,
CMake 4.4.4 and Intel Iris Plus Graphics 645. A restricted session without macOS
window services timed out. Visual review and native arm64 validation remain open.
