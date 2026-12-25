# Stormglass v2d: Tidal Cathedral

**Status:** isolated C++ scene prototype; classic ESP32 source-object compile and native host parity checks pass. It is not registered in Foundation, linked into a firmware image, or physically qualified.

Source: [`src/stormglass_v2d.cpp`](src/stormglass_v2d.cpp). The factory is `visions::population::makeStormglassV2d()`; adding it to the application registry is deliberately deferred for the main integration owner.

## Visual direction

Tidal Cathedral is a low forward flight across a storm sea, threading a periodic S-curve between seven staggered offshore basalt stacks. The islands use stepped caps, pale shoal rings, dark lee faces and narrow lit crowns. Sparse world-anchored foam stitches around their bases. The clear route stays between the stacks, so they form deep lateral sightlines without closing the flight lane. A central sunset window sits above the route.

The three presets are named `CATHEDRAL DAWN`, `BLUE VAULT` and `GREEN TIDE`. They share the island route but vary the palette indices, haze and small baked geometry changes. `x` controls travel pace; `y` controls the low eye height. Horizon control uses the existing `FrameContext::horizon_row` contract.

This differs structurally from v2a's breached seawall, v2b's open trough, v2c's continuous reef canyon walls and v2e's broken ice-shelf floes. Its landmarks are alternating offshore stacks distributed along the route, with a navigable center lane rather than a transverse wall, continuous shoulders or a broad floe field.

![Native 320x240 host snapshots: three presets at route frames 0, 200 and 400](evidence/previews/v2d/stormglass_v2d_montage.png)

## Memory and work budget

The scene allocates exactly **101,376 bytes** from the scene arena:

| Buffer | Bytes |
|---|---:|
| 128×128 height map, 8-bit | 16,384 |
| 128×128 material map, 4-bit packed | 8,192 |
| Native 320×240 indexed frame | 76,800 |
| **Total** | **101,376** |

No PSRAM or second full-frame buffer is used. Sky/cloud columns and the scene object use fixed storage outside the scene arena; a compile-time assertion caps the scene object at 2,048 bytes.

Projection walks at most 56 samples per output column (17,920 height/material visits per complete frame), with early termination once the column is covered. The 224-unit depth range and four-unit step are between the v2a and v2b prototype settings. This is a compute-cost hypothesis only. It does not establish displayed FPS: the final RGB565 presentation still has to transfer through the same LCD path.

The map is baked once at initialization. Frame updates move the camera and reproject; animated wave glints and foam are derived from the frame counter. Parallel computation partitions columns, so each worker writes distinct output pixels. The harness checks the split-column code path with two disjoint calls executed sequentially; it checks parity and ownership ranges, not thread-safety under concurrent scheduling.

## Build and host evidence

- MSVC 19.38, C++17, `/W4`: standalone source and harness compile without warnings.
- ESP32 Xtensa compiler `xtensa-esp32-elf-g++` 8.4.0 (`crosstool-NG esp-2021r2-patch5`), project `-O2` mode: source compiles to an object successfully. The object has 12,536 bytes of text and no data/BSS; this is not a linked firmware-size estimate.
- The native harness in [`tools/stormglass_v2d_native.cpp`](tools/stormglass_v2d_native.cpp) runs all three presets for 500 route frames, crossing the 128-cell fixed-point wrap. It compares `stateHash()` after every frame, compares full RGB565 frames at 100-frame intervals, and checks endpoint parameter/horizon combinations `(0,0,32)`, `(1,1,144)` and `(.5,.5,auto)`. All three presets pass with exactly 101,376 arena bytes used. Initial and sampled frame pixels match between the serial and split-column update paths.
- There are no FPS, target SRAM-capacity, or display-throughput claims from the host harness. The target object compile validates source/toolchain compatibility only; the scene is not in the firmware source filter and no full image was linked.

Rebuild from the repository root in a configured Visual Studio developer shell. The Xtensa command assumes PlatformIO's 8.4.0 toolchain `bin` directory is on `PATH`:

```powershell
cl.exe /nologo /EHsc /std:c++17 /W4 /I include `
  /Fo:experiments\voxel-worlds-003\prototype-stormglass-v2x\build-v2d\ `
  experiments\voxel-worlds-003\prototype-stormglass-v2x\tools\stormglass_v2d_native.cpp `
  experiments\voxel-worlds-003\prototype-stormglass-v2x\src\stormglass_v2d.cpp `
  src\population\sine.cpp src\app\palette.cpp `
  /Fe:experiments\voxel-worlds-003\prototype-stormglass-v2x\build-v2d\stormglass_v2d_native.exe
experiments\voxel-worlds-003\prototype-stormglass-v2x\build-v2d\stormglass_v2d_native.exe `
  experiments\voxel-worlds-003\prototype-stormglass-v2x\build-v2d

xtensa-esp32-elf-g++ -std=gnu++17 -O2 -fno-exceptions -fno-rtti `
  -mlongcalls -mtext-section-literals -I include -DVISIONS_ESP32=1 `
  -c experiments\voxel-worlds-003\prototype-stormglass-v2x\src\stormglass_v2d.cpp `
  -o experiments\voxel-worlds-003\prototype-stormglass-v2x\build-v2d\stormglass_v2d_esp32.o
python experiments\voxel-worlds-003\prototype-stormglass-v2x\tools\stormglass_v2d_snapshots.py
```

The harness emits native PPM frames. The snapshot script needs Pillow to convert them and regenerate the montage. The PNGs stored in `build-v2d` are lossless, native-resolution outputs from the harness; they are not LCD photographs.

## Checks still required

- Integrate in an owner-controlled temporary native gallery and visually review all three presets at native 320×240. Confirm the island shoulders remain separated from the S-curve at all route phases and parameter extremes. The attached montage is only a first host audition.
- Re-run serial and genuinely concurrent dual-core state/frame checks after integration; current split-path parity is sequential on the host.
- Review camera continuity at horizon rows 32/auto/144 and abrupt parameter changes; the host harness checks matching output paths, not subjective continuity.
- Run the standard physical 96-frame repeated cohorts on the mission CYD before making any FPS, visual-acceptance or sustained-stability claim.

No COM port, board, OTA image or shared registry was touched while authoring this prototype.
