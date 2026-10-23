# OrbitLens

A C++20 desktop simulator for exploring the GPS constellation around a textured
Earth. The default dataset contains 32 satellites. OpenGL 4.1 renders the globe
and time-dependent sunlight. Dear ImGui draws the controls and projected
satellite icons and paths. The orbital engine has no window or graphics dependency.

![OrbitLens replay with satellite inspector and skyplot](docs/orbitlens.png)

## Explore

- Drag to rotate, scroll to zoom and press R to reset the camera. View toggles
  panels, paths, labels, atmosphere and vertical sync. Escape exits.
- Select an icon or a PRN on the left. The orange orbit identifies the selection.
  Track satellite keeps it centred. Marker size is exaggerated for readability.
- Live uses system time and the loaded YUMA file to predict positions. The
  offline snapshot never refreshes automatically. The timeline warns beyond
  seven days from the first record's time of applicability (ToA).
- Replay starts at ToA at 60×. Space pauses or resumes. Change speed to reverse
  time, drag within ±7 days or reset to ToA. The display uses GPS time.
  Reproduce a scene with the same file, model version and timestamp.
- Drag observer fields or Ctrl-click to type decimal values. The default
  example is Tehran, 1200 m ellipsoidal height and a 5 degree elevation mask.
  Skyplot north is up, east is right and zenith is central. Hover for angles
  or click to select. Enable Sight lines and rotate the site into view.
- Load another standard GPS YUMA file with a positional argument. For example,
  `./build/OrbitLens data/reference.yuma` starts historical replay. Use Live
  to follow today's clock with a fresh [CelesTrak file](https://celestrak.org/GPS/almanac/Yuma/).
  Truncated weeks resolve nearest week 2450. Use full weeks for older eras.

See [model and accuracy limits](docs/validation.md) before interpreting the
coordinates. This educational tool is unsuitable for navigation.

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
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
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

## Verification

The engine and geometry suites run headlessly. Desktop and startup tests need
a graphical login. The desktop suite checks GL pixel readback, the globe,
selection and occlusion. The startup test draws three complete frames. Keep
the source tree present because assets and shaders use build-time paths.

Run `./build/OrbitLens --capture` for a reproducible paused scene in orbitlens.tga
or `./build/OrbitLens --benchmark` for a hidden window with VSync disabled.
The latter skips 30 warmup frames and measures 120 frames including GPU completion
from the timeline update through buffer swap, excluding event polling and UI setup.

On Intel Iris Plus 645, macOS 15.8.3, Apple Clang 17, Release, 1200 × 760,
32 satellites and orbit paths, one run measured 3.45 ms median and 11.04 ms
p95. Native Apple Silicon and sustained visible-window performance remain untested.
