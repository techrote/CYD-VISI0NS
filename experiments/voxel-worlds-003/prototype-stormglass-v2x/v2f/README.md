# Stormglass v2f — Gale Runner

**Status:** isolated native-resolution prototype. This scene is not registered in the firmware, has not been packaged or flashed, and has no physical FPS qualification.

The implementation is [src/stormglass_v2f.cpp](src/stormglass_v2f.cpp), with its unique factory makeStormglassV2f(). The preview harness is [tools/host_preview.cpp](tools/host_preview.cpp). These files do not modify the shared scene registry or firmware.

## Visual direction

Gale Runner is a very low flight down a dark storm-water trough. Broad water banks lift on each side into long, diagonal surge shelves. Broken cyan crests, wind-driven rain and a rough cloud deck give the route its direction. The horizon stays open above the channel. The scene is designed around the contrast between the small, nearly black fast lane and large wave faces; it does not reuse the reef gates, offshore basalt stacks, or ice floes from v2c–v2e.

The three native presets shift the surge height, foam density and palette indices:

- **NIGHT SURGE**: darker wave faces and the most restrained foam.
- **GLASS CURRENT**: brighter shelf clouds, more cyan glints and a low reflective trough.
- **WHITEWATER RUN**: higher banks and brighter crest bands.

params.x controls forward pace. params.y sets the low camera eye between 18 and 31 map-height units. The lightweight shared horizon control is supported and clamps explicit rows to 32–144. No text, HUD, scaling, or overlays are used by the scene.

## Preview

The contact sheet is a host render at the hardware's native 320×240 size per panel. Columns are presets 0–2; rows are frames 0, 48 and 96. These are previews from the controller renderer, not photographs or CYD LCD readbacks.

![Gale Runner host audition, three presets across three route times](evidence/previews/stormglass-v2f-contact-sheet.png)

Individual native previews: [Night Surge, frame 48](evidence/previews/stormglass-v2f-preset-0-frame-048.png), [Glass Current, frame 48](evidence/previews/stormglass-v2f-preset-1-frame-048.png), [Whitewater Run, frame 48](evidence/previews/stormglass-v2f-preset-2-frame-048.png).

## Arena and bounded work

The scene takes exactly **101,376 bytes** from the caller's arena:

| Buffer | Bytes |
|---|---:|
| 128×128 8-bit height field | 16,384 |
| 128×128 packed 4-bit material field | 8,192 |
| Native 320×240 indexed frame | 76,800 |
| **Total arena** | **101,376** |

The clean host build reports a **1,272-byte scene object**. The instrumented audition adds a 320-byte per-column counter array and reports 1,592 bytes; that measurement array is compiled out of a clean scene build. The scene uses no PSRAM or frame-sized secondary buffer.

The depth loop has 56 samples per column at most: 224 depth units in steps of 4. Its static upper bound is **320 × 56 = 17,920 height/material samples per frame**. Over the 96-update instrumented replay, measured host sample counts were:

| Preset | Mean samples/frame | Maximum observed |
|---|---:|---:|
| Night Surge | 17,854 | 17,920 |
| Glass Current | 17,910 | 17,920 |
| Whitewater Run | 17,809 | 17,920 |

These are algorithmic workload counts, not timing or FPS results. The host checks exact arena use, deterministic 96-update replay, non-static state, distinct presets, and horizon endpoints at rows 32 and 144 before returning to automatic horizon.

## Host build and replay

From the repository root, with Visual Studio 2022 Build Tools available:

The preview conversion script requires Python 3 and Pillow (`python -m pip install Pillow`).

    cmd.exe /c experiments\voxel-worlds-003\prototype-stormglass-v2x\v2f\build_host_preview.cmd
    cmd.exe /c experiments\voxel-worlds-003\prototype-stormglass-v2x\v2f\build_host_size_probe.cmd
    experiments\voxel-worlds-003\prototype-stormglass-v2x\v2f\build-size\stormglass_v2f_size.exe
    python experiments\voxel-worlds-003\prototype-stormglass-v2x\v2f\tools\render_previews.py

The host build uses MSVC 19.38, C++17, /O2, /W4, and precise floating-point mode. render_previews.py runs the checked host replay and converts its nine PPM frames to PNG. The uncompressed controller-format frames are retained under [evidence/previews/ppm](evidence/previews/ppm).

## Provenance and limits

Source SHA-256: ae12d864f629b3bdad934458cb4c2858487b7af6c1d846a33415e1d8eab26cf8.

The build/ and build-size/ directories contain local compiler outputs and are excluded from source control. The checked-in preview harness is the reproducible test entry point.

No Xtensa firmware build was made for v2f. No CYD, serial port, firmware registry, OTA slot, partition table, flash, or eFuse was touched. A future target trial needs to integrate the scene into an isolated candidate, build with the mission's classic ESP32 toolchain, verify compile/link headroom, then compare scene update, projection, and complete displayed-frame intervals on the mission CYD. The sample bound alone cannot predict FPS.
