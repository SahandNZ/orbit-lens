# OrbitLens engineering roadmap

The eight phases are implemented in v0.8.0. See [validation](docs/validation.md) for measured accuracy and [the README](README.md) for performance and remaining platform checks.

Original budget of 6–8 weeks for one developer. Build and run the test suite at each
milestone. Review the visible change and the new engineering decision before
starting the next phase. Add tests alongside each feature.

| Phase | Week | Deliverable and acceptance check |
| --- | --- | --- |
| 1 · Desktop foundation | 1 | C++20, pinned dependencies, resizable OpenGL Core window, ImGui toolbar. Context, pixel and startup tests passed on Intel macOS. Repeat on arm64 and review the visible window. |
| 2 · Earth and camera | 1–2 | Implemented sphere, NASA texture, fixed sunlight, atmosphere, stars, drag and zoom. Framebuffer, geometry and camera tests passed. Verify interactive resizing and menu capture. |
| 3 · Orbit engine | 2–3 | Parse real YUMA records, solve Kepler's equation with bounded Newton iterations and propagate to ECEF. Test malformed records, convergence, week boundaries and independent positions. |
| 4 · Constellation | 4 | Draw moving satellites and sampled paths. Label the path frame and verify each marker agrees with its path at the same epoch. |
| 5 · Simulation time | 4–5 | Add Live and Replay modes, bottom timeline, date, play, pause, speed, seek and reset. Replay a fixed epoch at different frame rates and compare results. |
| 6 · Inspector | 5–6 | Left PRN list, viewport picking, orbit highlight, tracking and right panel with altitude, velocity, period, inclination, eccentricity and ECEF position. Test occlusion and selection after resizing. |
| 7 · Observer | 6–7 | Geodetic inputs, local east/north/up conversion, elevation mask, azimuth, sight lines and skyplot. Test cardinal directions, zenith and horizon cases. |
| 8 · Release | 7–8 | Profile Release on Apple Silicon, resolve measured bottlenecks, refine layout, document limitations, asset credits and reproducible demo. Record resolution, constellation size and median/p95 frame times against a 16.67 ms budget. |

## Architecture

Create modules as their first real use arrives. Keep one main thread for GLFW
and OpenGL. Start with a single window and one ImGui context.

- `src/main.cpp` owns the application lifetime and coordinates frames.
- `src/rendering` owns the window, context and future GPU objects. `src/camera`
  will map input to view and projection matrices. `src/ui` owns Dear ImGui.
- The `orbit_engine` target exposes `orbital`, `gnss` and
  `simulation`. It must compile and run tests without a display, GLFW, GLAD or
  ImGui. Keep shared value types in `core` only when multiple modules need them.
- UI actions update the simulation through the application. Rendering and inspection query the same immutable almanac
  at a shared GPS epoch so timeline seeks cannot leave stale inspector values.
- Keep shaders in `shaders/`, credited visual assets in `assets/`, almanacs and
  reference fixtures in `data/`, and validation reports in `docs/`.

## Numerical contract for Phase 3

Use double precision, metres, seconds and radians internally. Store GPS week
and seconds of week explicitly. Resolve truncated weeks against a documented
epoch. Label GPS time and convert to UTC only with a tested leap-second table.
Use right-handed ECEF with X through the equator at Greenwich, Y through
90 degrees east and Z through the North Pole. Convert to render scale and
float only at the graphics boundary. Label velocity by reference frame.

Test the residual of E - e sin(E) = M, circular orbits and invalid eccentricity.
Compare multiple PRNs at fixed GPS epochs with independently produced ECEF
vectors using the same almanac. Record provenance and tolerances before testing.
Separately compare with precise SP3 positions to quantify almanac error versus
age. Keep model accuracy distinct from solver precision.

## Live and Replay

The engine evaluates positions at a given GPS epoch. Live
follows the current clock using a dated almanac. Show data age, source and
validity warnings. Label results as predicted positions, never telemetry.
Use simulation time for the Sun direction. Replay keeps the original almanac,
its resolved GPS week, start epoch and model version. Advance with monotonic
elapsed time scaled by playback speed. Seeking evaluates the requested epoch
directly. Pausing Live enters Replay at the displayed epoch. Return to Live
resynchronizes with the current clock. Test that the same epoch and data produce
identical ECEF coordinates after seeking, restarting and changing playback speed.
