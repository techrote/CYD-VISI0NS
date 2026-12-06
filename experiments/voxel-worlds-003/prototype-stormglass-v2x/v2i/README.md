# Stormglass v2i — Thunderhead Cliffs

**Status:** isolated prototype with native-resolution host previews and a
classic ESP32 compile-only check. It is not registered in firmware and has not
been physically qualified. No hardware or serial port was accessed.

The unregistered factory `visions::population::makeStormglassV2i()` is in
[`src/stormglass_v2i.cpp`](src/stormglass_v2i.cpp). This specimen owns its
source, preview tools, logs, provenance and image evidence in this directory.

## Scene

Thunderhead Cliffs is a low flight along a dark coastal trough. Two stratified
basalt walls trace a broad curved route, with broken faces, shadowed fissures,
foam seams and a raised storm shelf. A transverse headland narrows around one
notched cleft. Forked lightning pulses from the shelf into the low central
throat of the notch, meeting the opening at the waterline rather than striking
the high wall. The bolt gives the distant opening scale and remains tied to the
terrain. The flight continues through the notch and along the coast; it does
not stop at the headland.

The three presets are **Black Basalt**, **Cleft Flash** and **Ember Squall**.
They alter lighting, water and cloud values through the selected palette. The
host previews use the Tidal palette, so the Ember preset remains a tonal
variation in this audition. No HUD, text, decorative overlays, render scaling
or non-native image buffers are used. Output is 320×240.

The standard `x` control changes flight pace, `y` changes eye height, and the
shared horizon control accepts rows 32–144. The route keeps the camera inside
the cleft and coastal channel. Lighting and cloud motion are deterministic for
the scene frame and seed.

![Twelve native 320×240 route previews across all three presets](evidence/previews/stormglass-v2i-contact-sheet.png)

The contact sheet is reduced only for navigation. Individual native-size
captures are available for each preset at frames **0, 48, 96 and 144**:

- **Black Basalt:** [frame 0](evidence/previews/black-basalt-f000.png), [48](evidence/previews/black-basalt-f048.png), [96](evidence/previews/black-basalt-f096.png), [144](evidence/previews/black-basalt-f144.png)
- **Cleft Flash:** [frame 0](evidence/previews/cleft-flash-f000.png), [48](evidence/previews/cleft-flash-f048.png), [96](evidence/previews/cleft-flash-f096.png), [144](evidence/previews/cleft-flash-f144.png)
- **Ember Squall:** [frame 0](evidence/previews/ember-squall-f000.png), [48](evidence/previews/ember-squall-f048.png), [96](evidence/previews/ember-squall-f096.png), [144](evidence/previews/ember-squall-f144.png)

Longer route samples are [frame 180](evidence/previews/black-basalt-f180.png),
[360](evidence/previews/black-basalt-f360.png) and
[540](evidence/previews/black-basalt-f540.png). Four additional previews
exercise opposite pace/eye combinations at horizon rows 32 and 144. The
individual outputs, normalized parameters, state hashes and RGB565 hashes are
listed in [`preview-manifest.json`](evidence/previews/preview-manifest.json).

## Reproduce

From the repository root in a Visual Studio 2022 Build Tools command prompt (or
an ordinary PowerShell window with those Build Tools installed):

```bat
experiments\voxel-worlds-003\prototype-stormglass-v2x\v2i\tools\build-host.cmd
experiments\voxel-worlds-003\prototype-stormglass-v2x\v2i\tools\run-previews.cmd
```

The host build used Microsoft C/C++ Optimizing Compiler **19.38.33145.0**,
x64, C++17, `/O2 /W4 /EHsc /fp:precise`. The preview driver creates two fresh
instances per case and compares state hashes, RGB565 hashes and every output
pixel. Each of the 19 cases reported `replay=PASS`, native 320×240 output and
exactly 101,376 arena bytes. The deterministic run log is
[`host-replay-001.log`](evidence/host-replay-001.log); build output is
[`host-build-001.log`](evidence/host-build-001.log).

A separate target-compiler translation-unit check can be repeated with:

```bat
experiments\voxel-worlds-003\prototype-stormglass-v2x\v2i\tools\compile-target.cmd
```

This used Espressif Xtensa `xtensa-esp32-elf-g++` **14.2.0** with
`-std=gnu++17 -O3 -Wall -Wextra`. The scene compiled without diagnostics. GNU
`size` reported 17,446 bytes in the object text section, with zero data and BSS
for that translation unit. This is an **object-only compile check**, not a
firmware link or a complete flash/DRAM/stack budget. See
[`target-compile-001.log`](evidence/target-compile-001.log).

## Resource and work bounds

The scene requests and consumes exactly **101,376 bytes** from its arena:

| Allocation | Representation | Bytes |
| --- | --- | ---: |
| Height field | 128×128 bytes | 16,384 |
| Material field | 128×128 packed 4-bit indices | 8,192 |
| Indexed output | 320×240 bytes, expanded through the active palette | 76,800 |
| **Total** | | **101,376** |

The source asserts the arena size, a 48-step projection depth and a maximum of
**15,360 terrain projection visits per frame** (320 columns × 48 depth steps).
Columns stop early when the projected terrain has covered the display. World
geometry is built once during initialization. Updates rebuild the sky/cloud
column caches, advance the camera and project terrain; they do not allocate
memory. A lightning pulse uses fixed screen-column caches and at most 328
Bresenham steps plus five endpoint marks. The scene object is compile-time
limited to less than 4,096 bytes. Shared sine and reciprocal-depth tables are
outside the arena.

These are source-level memory and operation bounds. They do not predict frame
rate. The compile-only object does not determine linked firmware size or
available CYD heap.

## Qualification limits

- Only host rendering/replay and translation-unit compilation were performed;
  there are no target frame-rate or stability claims.
- The target object was not linked into the application, so final flash size,
  internal-SRAM placement, stack use and parallel-worker behavior are unknown.
- The images are host-rendered references, not LCD GRAM captures or optical
  photographs. Owner review and physical orientation checks remain open.
- The cleft transit and extreme horizon/eye combinations have host previews,
  but need visual review on the native panel. Quality, aliasing and perceived
  cloud depth may differ on hardware.

Source, tool, dependency, compiler, binary and preview hashes are recorded in
[`source-provenance.json`](evidence/source-provenance.json). The artifact is
host-only/compile-only evidence and is not an installed firmware identity.
