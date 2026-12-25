# Stormglass v2g — Eyewall Run

**State:** isolated native-resolution host prototype. It is not registered in the firmware, linked into a firmware image, installed on the CYD, or physically qualified. No FPS claim is available.

`src/stormglass_v2g.cpp` exports `visions::population::makeStormglassV2g()` without changing the shared registry. This work is intentionally separate from the v2c/v2d/v2e source and evidence.

## Scene direction

Eyewall Run follows a low FPV orbit at radius 44 world units through the active spiral field, looking inward toward a calm pool and lighthouse. The baked 128×128 height field has a quiet eye pool (radius 13), a broad angularly varied eyewall crescent (radii 13–24), and spiral rainbands (radii 24–58). The camera path no longer passes through a dead-water corridor. The lighthouse and small stepped island mark the center. Two cached storm-cloud ribbons bend in opposite directions around the eye; the route presets use one, three, and two spiral arms. An init-only separable 1-2-1 smoothing pass softens ocean relief while retaining authored beacon edges. The display remains HUD-free and renders at native 320×240. The latest previews keep the lighthouse visible across the four sampled route frames, but the broad ocean surface still dominates many views and the cyclone read remains weak.

The geometry differs from the other prototypes: v2c is a basalt reef channel, v2d a route between separated offshore stacks, and v2e a broken polar lead. v2g's dominant composition is radial and cyclonic, with a lighthouse held ahead as the camera orbits.

Presets change rainband structure and color treatment: **EYE OF GLASS** uses one broad band in the Tidal palette; **ELECTRIC GALE** uses three narrower arms; **COPPER VORTEX** uses two arms with warm high-energy crests. `ORBIT PACE` changes angular travel; `FLIGHT HEIGHT` sets the camera eye from 22 to 28 world units. Horizon control follows `FrameContext::horizon_row` and clamps to rows 32–144.

## Memory and bounded work

| Resource | Bytes / bound |
| --- | ---: |
| 128×128 height field | 16,384 B |
| 128×128 packed 4-bit material field | 8,192 B |
| Native 320×240 indexed image | 76,800 B |
| **Arena total** | **101,376 B exactly** |
| Fixed scene caches: 240 sky rows + two (top, bottom, color) 320-column ribbons | 2,160 B |
| Reciprocal depth table | 386 B of compile-time data |
| Projection depth samples | at most 48 per column |
| Maximum height/material visits | **15,360 per frame** |

The figures exclude caller-owned display buffers, palette storage, worker stacks and the C++ object pointers/scalars. The world is generated once in `init`; a separable 1-2-1 relief smoothing pass also runs there and uses two 128-byte row buffers. Updates only move the camera, rebuild the two column caches and project the indexed image. Rendering expands the cached image and cloud/sky fields directly to RGB565. No PSRAM, framebuffer scaling, second full image, or update-time dynamic allocation is used. The integer square root and 16-entry octant-angle table are used only while baking the map. The per-frame projection uses bounded integer arithmetic and a reciprocal table.

The projection count is a worst-case bound. Host harness instrumentation reports actual visits for the captured route, but this does not predict classic ESP32 time or displayed FPS. A target build, visual audition on the LCD, serial/dual-core parity, full frame timing, and sustained qualification remain open.

## Host audition and deterministic replay

From the repository root in a Visual Studio 2022 Build Tools shell:

```powershell
cmd /c experiments\voxel-worlds-003\prototype-stormglass-v2x\v2g\build-host.cmd
experiments\voxel-worlds-003\prototype-stormglass-v2x\v2g\build\stormglass_v2g_host.exe experiments\voxel-worlds-003\prototype-stormglass-v2x\v2g\build
python experiments\voxel-worlds-003\prototype-stormglass-v2x\v2g\tools\make_previews.py
```

After the first build, `cmd /c experiments\voxel-worlds-003\prototype-stormglass-v2x\v2g\run-host.cmd` runs audition/replay, saves the console report in ignored `build/host-run.txt` and `evidence/host-audition-001/host-run.txt`, and regenerates previews. The tracked `previews/manifest.json` binds each panel to the current scene source, host harness, and executable hashes.

The isolated scene source also compiles to a classic ESP32 object with the installed Xtensa GCC 8.4.0 toolchain:

```powershell
$out = 'experiments\voxel-worlds-003\prototype-stormglass-v2x\v2g\build\target'
New-Item -ItemType Directory -Force -Path $out | Out-Null
& 'C:\Users\_\.platformio\packages\toolchain-xtensa-esp32\bin\xtensa-esp32-elf-g++.exe' `
  -std=gnu++17 -O2 -fno-exceptions -fno-rtti -mlongcalls -mtext-section-literals `
  -I include -DVISIONS_ESP32=1 -c `
  experiments\voxel-worlds-003\prototype-stormglass-v2x\v2g\src\stormglass_v2g.cpp `
  -o "$out\stormglass_v2g_esp32.o"
& 'C:\Users\_\.platformio\packages\toolchain-xtensa-esp32\bin\xtensa-esp32-elf-size.exe' `
  "$out\stormglass_v2g_esp32.o"
```

This compile-only object was 13,371 B of text with 0 B data/BSS. Compiler, flags, source and object hashes are in [`evidence/target-object-compile.md`](evidence/target-object-compile.md). It verifies source/toolchain compatibility, not a complete firmware link, target SRAM use, runtime, or FPS.

The harness renders frames 0, 180, 360 and 540 for all three presets to 12 native-resolution PPM files. It checks the 101,376-byte arena allocation, changing state across updates, same-seed replay equality, distinct preset state, horizon endpoints, and average/maximum host projection visits per update. In the current MSVC 19.38.33145 x64 `/O2 /W4` run, each route cohort averaged 15,360 visits/update and stayed at or below the 15,360 maximum. The host scene object is 2,232 bytes, including 2,160 bytes of fixed caches; this x64 size is not the Xtensa target object size.

A separate 2×2 endpoint sweep renders frame 180 at all combinations of `ORBIT PACE` 0/1 and `FLIGHT HEIGHT` 0/1. It checks the resulting camera eye values are 22/28 and orbit phases are 32,722/46,042 after 180 updates, verifies all four state hashes differ, and records projection visits. All four combinations passed; each averaged 15,360 visits/update with a maximum of 15,360. The preview script emits lossless native 320×240 PNGs, a **960×960 unscaled** route sheet, and a **640×480 unscaled** control-endpoint sheet. Panels have no labels or test overlays. These are host renderings, not LCD captures. The host metrics macro adds a counter only to the audition build.

Final route state hashes after 540 updates are `d3728c99d6e50c9c` (Eye of Glass), `1b29a5fbe4b03aaa` (Electric Gale), and `50be97fcd924a530` (Copper Vortex). The four endpoint state hashes are `ec86fbac9c3f8273` (pace 0, eye 22), `f7f97f942f0dd8fb` (pace 0, eye 28), `69bc233edd8aa07b` (pace 1, eye 22), and `1b10597db939aadc` (pace 1, eye 28).

The contact sheet rows show route frames 0, 180, 360 and 540; columns show Eye of Glass, Electric Gale and Copper Vortex:

![Stormglass v2g native host contact sheet](previews/stormglass-v2g-contact-sheet.png)

Individual native captures are listed in [`previews/manifest.json`](previews/manifest.json), with dimensions and SHA-256 hashes.

The control endpoint comparison is also native resolution; sheet columns are eye 22 and 28, rows are pace 0 and 1:

![Stormglass v2g control endpoint sheet](previews/stormglass-v2g-control-endpoints.png)

## Open review

- Independent visual review keeps acceptance on HOLD: the raised eyewall crescent and spiral band are more visible, and the lighthouse stays in the sampled route, but most native views still read as layered ocean under cloud bands. The eye-22 endpoint also lets a near-field turquoise wall obscure much of the image. A future pass would need a different projection/topology rather than further parameter tuning here.
- No target performance was measured; compile/link and physical FPS qualification remain open.
- Complete a linked firmware build and inspect flash, DRAM, stack, and runtime headroom before considering an isolated temporary gallery.
- Measure projection, LCD transfer, complete displayed frames, and sustained stability on the mission CYD before any FPS claim.

Source SHA-256: `40e1add357f9798ff9be8200abd54e7d624d816c20da7b87b937380ca35aaa74`. The classic ESP32 source-object compile-only evidence and object hash are in [`evidence/target-object-compile.md`](evidence/target-object-compile.md); it does not constitute a linked firmware build.

No firmware registry, `src/population`, hardware, serial port, or OTA image was changed by this prototype.
