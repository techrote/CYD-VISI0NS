# Stormglass v2h — Beacon Archipelago

**Status:** isolated native-resolution host prototype. It is not registered in the firmware, has not been built with the classic ESP32 toolchain, and has not been physically qualified. No hardware or serial port was accessed.

The scene exports the unregistered factory `visions::population::makeStormglassV2h()` from [`src/stormglass_v2h.cpp`](src/stormglass_v2h.cpp). All code, scripts, and generated previews for this prototype are contained in this directory.

## Visual direction

Beacon Archipelago is a low, forward voxel flight between broken basalt table-islands. Short gaps between the eight laterally offset shelves expose a winding water route, while jagged rims, shallow caldera cuts, dark fissures, and stepped strata give each island a distinct silhouette. An 11×11-cell stepped plinth and beacon crown sit on a right-side island; broader, higher near islands frame the channel with stronger silhouettes. The rotating scan ray is both an in-world land/water highlight and a cached screen-space ray through the storm ceiling, so the visible beam leads back to the structure as it approaches.

This scene uses a broad fractured archipelago and a rotating landmark. It is not a narrow reef channel, a chain of offshore stacks, or a polar ice lead. The cold storm ceiling has two cached cloud bands. Water glints, foam, moving beam hits, and the cloud grain animate deterministically from the scene frame and seed.

The three presets are **BLUE HOUR** (dark water and restrained storm), **SQUALL LANTERN** (brighter current and denser cloud shelf), and **ASHEN WATCH** (dimmer basalt under a subdued ceiling). Material indices use the application's selected palette; the saved audition images use the Tidal palette. Presets adjust the indexed scene lighting and cloud values rather than hard-coding RGB565 colors.

`x` controls flight pace, `y` controls eye height, and the standard horizon control clamps to rows 32–144. The camera follows a deterministic, smoothly curving route through a collision-free channel. The output is native 320×240, with no text, HUD, scaling, or other overlay.

## Host audition

The host renderer initializes the scene twice, replays the same deterministic frame count, compares scene and RGB565 hashes and pixel vectors, checks the exact arena use, then writes a native-size PPM. The Python driver converts the result to PNG and builds a compact nine-frame contact sheet. It also exercises all four combinations of the horizon endpoints and parameter extremes, plus route samples at frames 180, 360, and 540 to cover the camera wrap and a full beacon rotation.

From the repository root, run:

```bat
experiments\voxel-worlds-003\prototype-stormglass-v2x\v2h\tools\build-host.cmd
experiments\voxel-worlds-003\prototype-stormglass-v2x\v2h\tools\run-previews.cmd
```

The build script uses the Visual Studio 2022 Build Tools x64 environment when one is not already active. This audition used Microsoft C/C++ Optimizing Compiler **19.38.33145.0**, x64, with C++17 and `/O2 /W4 /EHsc /fp:precise`. The previews and replay log are deterministic for the same compiler, source, seed, and parameters. Input and binary SHA-256 values are recorded in [`source-provenance.json`](evidence/source-provenance.json); the exact build output is in [`host-build-001.log`](evidence/host-build-001.log).

![Three presets at frames 0, 48, and 96](evidence/previews/stormglass-v2h-contact-sheet.png)

Individual native 320×240 previews:

- **Blue Hour:** [frame 0](evidence/previews/blue-hour-f000.png), [frame 48](evidence/previews/blue-hour-f048.png), [frame 96](evidence/previews/blue-hour-f096.png)
- **Squall Lantern:** [frame 0](evidence/previews/squall-lantern-f000.png), [frame 48](evidence/previews/squall-lantern-f048.png), [frame 96](evidence/previews/squall-lantern-f096.png)
- **Ashen Watch:** [frame 0](evidence/previews/ashen-watch-f000.png), [frame 48](evidence/previews/ashen-watch-f048.png), [frame 96](evidence/previews/ashen-watch-f096.png)

Parameter-boundary auditions:

- [Horizon 32, lowest pace, lowest eye](evidence/previews/control-low-horizon.png)
- [Horizon 144, highest pace, highest eye](evidence/previews/control-high-horizon.png)
- [Horizon 32, highest pace, lowest eye](evidence/previews/control-fast-low-eye.png)
- [Horizon 144, lowest pace, highest eye](evidence/previews/control-slow-high-eye.png)

Longer route samples: [frame 180](evidence/previews/blue-hour-f180.png), [frame 360](evidence/previews/blue-hour-f360.png), and [frame 540](evidence/previews/blue-hour-f540.png).

All 16 runs reported `replay=PASS`, native dimensions, and `arena=101376`; see [`preview-manifest.json`](evidence/previews/preview-manifest.json) and [`host-replay-001.log`](evidence/host-replay-001.log) for exact deterministic hashes. These hashes identify host-rendered state/pixels; they do not identify an installed firmware image.

## Arena and bounded work

Scene-owned arena allocation is exactly **101,376 bytes**:

| Allocation | Representation | Bytes |
|---|---|---:|
| Height field plus transient beam flag | 128×128, 7-bit elevation + transient high-bit flag | 16,384 |
| Material field | 128×128, 4-bit packed | 8,192 |
| Native indexed frame | 320×240, 8-bit | 76,800 |
| **Total arena** | | **101,376** |

The source asserts this exact byte count and a scene object smaller than 4,096 bytes. Elevations stay at or below 95, so the height field's otherwise-unused high bit carries the transient beam-hit flag. A 72-entry `uint16_t` list remembers only the cells touched by the last beam update; their flags are cleared before the next beam is set. Projection masks the flag out before using heights. This reuses 2,048 bytes inside the existing height field without a full-map clear or an extra arena allocation.

Compared with a separate 1-bpp beam map, this leaves 2 KiB more arena for the firmware. It adds three `& 0x7f` masks to each projected height/slope sample and grows fixed scene-object state by 144 bytes for the touched-cell list; in return, each beam update clears at most 72 former hits instead of clearing 2,048 bytes. That is a source-level tradeoff only: no ESP32 cycle comparison has been made.

Outside the arena, fixed arrays occupy 3,264 bytes: 240 sky indices, nine 320-byte band/beam caches, and the 144-byte touched-cell list, followed by scalar state and pointers. The depth reciprocal table contains 193 `uint16_t` entries (386 bytes of source-level table data). The shared sine table comes from the repository.

Projection visits at most **48 depth steps × 320 columns = 15,360 terrain samples per frame** (the farthest columns stop sooner once their scanline is fully covered). Each visible sample reads a height, unpacks one material nibble, checks two neighbor heights for slope lighting, and uses the reciprocal depth table with integer correction. The beam path takes 48 forward ray steps per update, with 24 alternating adjacent-cell hits; its previous flags require no more than 72 clears before the next path is set. The sky/band caches are rebuilt over 320 columns, and the screen beam uses no more than 360 integer Bresenham iterations plus a compact flare. The 128×128 world build is init-only and checks at most eight island footprints per cell.

The normal update uses deterministic integer and fixed-point operations for map traversal, lighting, beam placement, and projection. The shared parameter normalization at the scene boundary uses floats. No PSRAM or update-time dynamic allocation is used. The optional compute executor partitions disjoint projection columns; serial rendering follows the same kernel.

These bounds describe source-level work and allocation. They do not predict classic ESP32 frame rate. The init-only island map cost, ESP32 compiler output, worker contention, LCD transfer, flash fit, and sustained board behavior remain unmeasured.

## Qualification still required

- Build and link the prototype with the mission's classic ESP32 target toolchain; record flash, DRAM, and stack placement.
- Integrate it only in a separate temporary candidate build and verify the native scene output on the mission CYD.
- Check that the beacon remains visually attached to the island across the full camera route, all three presets, horizon limits, and serial/dual-core render paths.
- Measure init time, isolated projection time, complete update/render time, LCD presentation, frame-time variance, and sustained stability on hardware.
- Obtain an owner visual review of the beam/tower balance and island readability at normal viewing distance.

No target FPS, target memory headroom, or physical visual result is claimed by this host-only prototype.
