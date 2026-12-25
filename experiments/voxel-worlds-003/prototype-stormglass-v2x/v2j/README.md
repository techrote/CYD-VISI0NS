# Stormglass v2j — Icefall Chasm

**Status:** isolated prototype. It is not registered in a firmware scene list, has not been packaged or flashed, and has no physical FPS qualification.

This scene is a low forward flight through a blue glacier cleft. Cached overhead shelf silhouettes and hanging ice tips frame an irregular pair of voxel walls; the cleft opens into a brighter, fractured meltwater lagoon with a pale exit aperture and split ice shards. It is designed to read as a covered chasm opening ahead, rather than open ice floes or a broad ocean horizon.

The only scene implementation is [`src/stormglass_v2j.cpp`](src/stormglass_v2j.cpp), exported by `visions::population::makeStormglassV2j()`. The factory is private to this prototype and adds no registry entry. The native audition harness is [`tools/render_preview.cpp`](tools/render_preview.cpp).

## Audition

The contact sheet contains 12 host renders: three presets across four route times. Each panel was rendered at native **320×240** using the shared Tidal RGB565 palette, then reduced with nearest-neighbour sampling for the montage. The individual previews remain native resolution.

![Icefall Chasm — twelve host route previews](evidence/previews/stormglass-v2j-contact-sheet.png)

The presets adjust the ice and water palette indices:

| Preset | Character |
|---|---|
| **Deep Blue** | Darker blue glacier and subdued water |
| **Meltglass** | Brighter turquoise stream and lagoon surfaces |
| **Polar Glow** | Brighter fracture faces, shelves and ice strata |

`params.x` controls flight pace from 0 to 1. It advances approximately 0.28–0.87 map rows per update. `params.y` controls camera eye height from 12 to 21 map units. The lightweight horizon override supports rows 32–144; `-1` selects the default row 91. The scene clamps the parameters and rebuilds cached projection after a horizon change.

The upper cave edge is a cheap cached screen-column silhouette with short icicle runs; it is composited in front of the voxel projection so the roof visibly occludes the distant world. It is a visual framing layer, not a full volumetric ceiling. The exit light is similarly a bounded per-row/per-column sky aperture behind the map geometry. The walls, lower slopes, channel, lagoon pans and exit shards are generated into a wrapped 128×128 height/material map.

## Memory and bounded work

The scene uses exactly **101,376 bytes** from the supplied arena. The host build measured the scene object at **2,072 bytes**, excluding its arena allocation.

| Storage | Bytes |
|---|---:|
| 128×128 height map, 8-bit | 16,384 |
| 128×128 material map, packed 4-bit | 8,192 |
| Native 320×240 indexed image | 76,800 |
| **Arena total** | **101,376** |
| Scene object, host `sizeof` | 2,072 |

The scene performs at most **48 depth visits per screen column**: 320 × 48 = **15,360 projection visits per update**. The bound counts the ray samples. Each newly visible height sample also reads two neighbouring heights for slope shading. Projection stops early when the screen column is fully covered. The constant depth reciprocal table is 386 bytes of read-only program data; the sine table comes from the shared population library.

The world height/material fields are baked once in `init()`. An update changes the camera, rebuilds 320 roof/exit column values and 240 sky values, then projects the indexed frame. When the engine supplies a compute executor, disjoint column intervals may project in parallel; otherwise it uses the same serial path. The host harness is serial. No PSRAM, secondary frame buffer, audio, network, text, HUD or scaling is used.

Projection visits are a static workload limit, **not** elapsed time or an FPS result. The Xtensa probe's RAM/flash figures below describe a minimal Arduino build, not this scene's runtime heap use in the complete firmware.

## Host replay and control evidence

The host run exercised 19 deterministic cases: 12 route previews and seven control cases. Every case was rendered twice with matching state hash, RGB565 image hash and pixels; every run allocated exactly 101,376 arena bytes and reported the 2,072-byte object. The replay checks also confirmed that all four route times differ within each preset, the presets differ, and each single-variable control endpoint changes the baseline image.

The separately auditioned endpoints were:

- pace: 0 and 1, with horizon and eye held constant;
- eye height: 0 and 1, with horizon and pace held constant;
- horizon: rows 32 and 144, with pace and eye held constant.

Machine-readable hashes and replay details are in [`evidence/previews/preview-manifest.json`](evidence/previews/preview-manifest.json); the complete console receipt is [`evidence/host-replay-001.log`](evidence/host-replay-001.log). The preview frames are renderer outputs, not photographs or CYD LCD GRAM readbacks.

## Reproduction

From the repository root, with Visual Studio 2022 Build Tools installed:

```powershell
cmd.exe /c experiments\voxel-worlds-003\prototype-stormglass-v2x\v2j\tools\build-host.cmd
python experiments\voxel-worlds-003\prototype-stormglass-v2x\v2j\tools\preview.py
```

The second command requires Python 3 and Pillow (`python -m pip install Pillow`). It writes the individual native previews, a contact sheet, a JSON manifest and PPM intermediates under `v2j/build/`.

An isolated **compile-only** classic ESP32 probe was also built with PlatformIO. It is not a production application image and was not uploaded:

```powershell
python -m platformio run -d . -c experiments/voxel-worlds-003/prototype-stormglass-v2x/v2j/platformio.v2j-probe.ini -e v2j-probe
```

The generic `esp32dev` probe used Espressif32 7.1.3, Arduino ESP32 2.0.17, Xtensa GCC 8.4.0, C++17, `-O2`, 240 MHz CPU and 40 MHz flash settings. It compiled and linked successfully. PlatformIO reported 21,032 B static RAM and 247,485 B flash used in the minimal Arduino probe; the resulting probe `firmware.bin` is 247,856 B. These figures include probe/framework code and do not establish CYD production firmware headroom or runtime free heap. See [`evidence/target-build-001.log`](evidence/target-build-001.log).

## Provenance and limits

The source and generated-artifact SHA-256 values are recorded in [`evidence/provenance-001.json`](evidence/provenance-001.json). The worktree base commit was `67c1aa1503be06db2ad32af1e926a64a63bef644`; the v2j source is currently an uncommitted isolated addition.

Visual review is host-only. The cave roof and exit aperture are intentionally lightweight cached screen-space silhouettes, the world repeats after 128 map rows, and the horizontal voxel terraces remain visible on the water. In the preview, the exit reads most strongly as a luminous opening; its split shards are smaller side landmarks rather than a single dominant beacon. No claim is made that the motion, roof occlusion, color balance or exit landmark has been accepted on the physical CYD. The next qualification step is to integrate this factory only into a disposable candidate build, inspect all presets and controls on the mission CYD, and measure isolated render and complete displayed-frame timing separately. No board or serial port was accessed for this prototype.
