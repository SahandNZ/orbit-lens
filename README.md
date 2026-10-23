# OrbitLens

A C++20 desktop simulator for exploring the GPS constellation around a textured
Earth. The default dataset contains 32 satellites. OpenGL 4.1 renders the globe
and time-dependent sunlight. Dear ImGui draws the controls and projected
satellite icons and paths. The orbital engine has no window or graphics dependency.

![OrbitLens replay with satellite inspector and simulated footprint](docs/orbitlens.png)

## Explore

- Drag to rotate and scroll to zoom. Reset rotation and Reset zoom work
  independently. Reset view (R) exits inspection and tracking. Escape quits.
- Compact view draws orbital radii at 38% to emphasize Earth. True scale restores
  physical distance ratios. Markers remain enlarged for picking. Neither setting
  changes the engine, reported altitude, visibility or sensor geometry.
- Click a marker or list row to select. Double-click or use Zoom to sat to inspect
  an illustrative 3D spacecraft. Drag and zoom independently in this view.
  Back to Earth returns to the constellation. Track follows the selected PRN.
- Simulated FOV shows a hypothetical camera footprint in orange. Focus centres
  it. Adjust the full cone angle from 2 to 24 degrees. This is an educational
  overlay, not GPS imaging data. In close-up, a stylized beam links the bus
  to the footprint centre. Simulated FOV switches both effects on and off. Layers toggles overlays and vertical sync.
- Visible filters the fleet by the observer mask. Select the Observer tab for
  ground controls, sight lines and the interactive skyplot.

![Illustrative spacecraft view](docs/model.png)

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

The [NASA Blue Marble texture](https://assets.science.nasa.gov/content/dam/science/esd/eo/images/bmng/bmng-topography-bathymetry/may/world.topo.bathy.200405.3x5400x2700.jpg)
shows May 2004 at 5400 × 2700. Credit NASA Earth Observatory, Blue Marble Next Generation.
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
with variants `--capture-closeup`, `--capture-scale` and `--capture-model`. Run `./build/OrbitLens --benchmark` for a hidden window with VSync disabled.
The latter skips 30 warmup frames and measures 120 frames including GPU completion
from the timeline update through buffer swap, excluding event polling and UI setup.

On Intel Iris Plus 645, macOS 15.8.3, Apple Clang 17, Release, 1200 × 760,
32 satellites and orbit paths, one run measured 4.16 ms median and 10.58 ms
p95. Native Apple Silicon and sustained visible-window performance remain untested.
