# OrbitLens

A C++20 desktop simulator for exploring the GPS constellation around a textured
Earth. The default dataset contains 32 satellites. OpenGL 4.1 renders the globe
and time-dependent sunlight. Dear ImGui draws the controls and projected
satellite icons and paths. The orbital engine has no window or graphics dependency.

[![OrbitLens at 600× replay speed, from GPS orbits to G19 and its simulated field of view](docs/orbitlens-demo.gif)](https://raw.githubusercontent.com/SahandNZ/orbit-lens/main/docs/orbitlens-demo.mp4)

[Watch the 10-second demo (MP4, 30 fps)](https://raw.githubusercontent.com/SahandNZ/orbit-lens/main/docs/orbitlens-demo.mp4) · [Full-resolution screenshot](docs/orbitlens.png)

## Explore

- Drag to rotate and scroll to zoom. Reset rotation and Reset zoom work
  independently. Reset view (R) exits inspection and tracking. Escape quits.
- Compact view draws orbital radii at 38% to emphasize Earth. True scale restores
  physical distance ratios. Markers remain enlarged for picking. Neither setting
  changes the engine, reported altitude, visibility or sensor geometry.
- Click a visible orbit segment, marker or list row. A dashed amber line traces
  the selected path behind Earth. Double-click or use Inspect to enter
  spacecraft view. Drag and zoom independently in this view.
  Back to Earth returns to the constellation. Track follows the selected PRN.
- Simulated FOV shows a hypothetical camera footprint in orange. Focus centres
  it. Adjust the full cone angle from 2 to 24 degrees. This is an educational
  overlay, not GPS imaging data. In close-up, a translucent cone joins the aperture
  to the circular footprint boundary. Simulated FOV switches both effects on and off. Layers toggles overlays and vertical sync.
- Visible filters the fleet by the observer mask. Select the Observer tab for
  ground controls, sight lines and the interactive skyplot.

![Illustrative spacecraft view](docs/model.png)

- Live synchronizes to the system clock at 1× and keeps the timeline centred at
  Now (0 s). Pausing or seeking freezes the reference at the last live instant.
  The YUMA age warning still uses the original almanac epoch. The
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

## Weather and sky

Weather opens a Clear / Clouds selector and a separate precipitation switch.
Clear starts offline with the high-resolution Blue Marble texture. Either
weather layer requests public global images from [NASA GIBS](https://www.earthdata.nasa.gov/data/tools/gibs)
over HTTPS, without sending the observer location. Updating runs in a background
task and refreshes every 30 minutes while enabled. The renderer keeps the
last textures in memory and uses the base map where images are unavailable.

- Clouds uses daily NOAA-20 VIIRS corrected reflectance in true colour. It
  fills gaps with the previous day's image, then the base map. Near-black
  no-data pixels are masked. Satellite swaths may have visible seams.
- Precipitation uses the latest published 30-minute [IMERG estimate](https://gpm.nasa.gov/data/imerg).
  Publication can lag observations by hours. Times are UTC. Weather is independent
  of the orbital replay clock and is not a historical weather reconstruction.
- Layers toggles the catalogue sky. The renderer uses 8,920 HYG stars through
  visual magnitude 6.5, J2000 coordinates, precession and Greenwich mean sidereal
  rotation. Brightness and colour are stylized. UTC approximates UT1 and the
  model omits nutation, proper motion, parallax and aberration.

## Credits

- [HYG v4.1 by David Nash / Astronexus](https://github.com/astronexus/HYG-Database/tree/main/hyg/CURRENT).
  The derived [star table](data/stars.txt) is under [CC BY-SA 4.0](data/HYG-LICENSE.md).
  It excludes the Sun, filters on magnitude and retains right ascension in hours,
  declination in degrees, visual magnitude and B−V (default 0.6 for missing values).
- [Lato](https://github.com/google/fonts/tree/main/ofl/lato) under the
  [SIL Open Font License](assets/fonts/OFL.txt) and a subset of
  [Tabler Icons 3.31.0](https://github.com/tabler/tabler-icons) under the
  [MIT license](assets/fonts/Tabler-LICENSE.txt).


The [NASA Blue Marble texture](https://assets.science.nasa.gov/content/dam/science/esd/eo/images/bmng/bmng-topography-bathymetry/may/world.topo.bathy.200405.3x5400x2700.jpg)
shows May 2004 at 5400 × 2700. Credit NASA Earth Observatory, Blue Marble Next Generation.
The JPEG decoder is [stb_image](https://github.com/nothings/stb/blob/f0569113c93ad095470c54bf34a17b36646bbbb5/stb_image.h)
with license terms in the header.

## Build and run on macOS

Use Xcode Command Line Tools, CMake 3.24+, Ninja, libcurl (macOS SDK) and Python 3 with Jinja2.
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
with variants `--capture-live`, `--capture-closeup`, `--capture-scale` `--capture-model`, `--capture-small` and the network-dependent `--capture-weather`. Run `./build/OrbitLens --benchmark` for a hidden window with VSync disabled.
The latter skips 30 warmup frames and measures 120 frames including GPU completion
from the timeline update through buffer swap, excluding event polling and UI setup.

On Intel Iris Plus 645, macOS 15.8.3, Apple Clang 17, Release, 1200 × 760,
32 satellites and orbit paths, one run measured 5.07 ms median and 5.26 ms
p95. Native Apple Silicon and sustained visible-window performance remain untested.
