# Native qualification snapshot

Date: 2026-12-04

The candidate was exercised with the standalone MSVC Release harness on all
three palettes, 180 update-plus-full-render frames per palette. Exact arena
accounting, animation hash change, row-32 horizon reprojection, `horizon auto`
pixel/state restoration, and the static projection-visit cap all passed.

| Palette | Frames | Desktop mean ms | Desktop max ms | Max projection visits | Final state hash |
|---|---:|---:|---:|---:|---|
| Roseglass Dawn | 180 | 0.184777 | 0.4722 | 11,520 | `c335ee1245ac1319` |
| Blue Salt Moon | 180 | 0.147922 | 0.2388 | 11,520 | `7e80fb0fabab6234` |
| Verdigris Mirage | 180 | 0.118444 | 0.2314 | 11,520 | `ed0970670403563b` |

The desktop times are environment-specific and are not target FPS evidence.
The static projection workload is at most 320 columns × 36 depth visits. The
firmware still must be linked and measured with the display pipeline on the
CYD before claiming 29 FPS. No COM port or hardware was used for this scene.

The ESP32 GCC 8.4 syntax-only check passed with C++17, `-O2`, warnings enabled,
and conversion warnings treated as errors. The standalone ESP32 object reports
5,075 bytes of text; it omits the app, scene registry, palette tables and LCD
driver and must not be read as incremental linked firmware size.
