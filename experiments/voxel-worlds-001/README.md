# VOXEL-WORLDS-001

**Scope:** three first-person voxel landscapes inside the independent Foundation
scene registry: Cloudsea Archipelago, The Amber Rift and Lumenopolis.

The renderer draws every output pixel directly at **320×240**. It uses an
indexed 8-bit working image and the shared RGB565 palette expansion; it does
not enlarge a low-resolution view. There are no text or benchmark overlays in
the scene image. The output remains the standard Foundation scene, palette and
parameter interface.

## Current integrated O3 checkpoint — 2026-12-05

The current mission CYD image is the clean integrated O3 build from commit
35301f769b7a2e2fcb0d79c7258ab7f19a53b6b6, source-tree SHA-256
722deee8f04005fa401104affbb47f7fd0145c20b145828c637ef683821e7bae, app
SHA-256 93bab76b81eeb796d82806794565c748a73e19eaf5fc71631db6f95d2b594342.
It runs VALID in slot 0x190000 and passed the first-frame OTA self-test.

The exact-image matrix covered Voxelworld, Tidelock, Renaissance and Expedition:
four scene families, all three presets, window/stream transports and two
repeats of 96 frames. All 4,608 timed frames passed the >12 FPS floor; pooled
median was 20.74 FPS, slowest interval 55.169 ms (18.13 FPS equivalent), and
none met 28 FPS. Window/stream software frame/state hashes matched in all
paired cohorts and telemetry-drop delta was zero. The retained
[image package](evidence/native-rendering-renaissance-001/installed-image-001/README.md),
[physical report](evidence/native-rendering-renaissance-001/final-physical-campaign-002/PHYSICAL-QUALIFICATION.md),
[reproduction analyzer](evidence/native-rendering-renaissance-001/analyze_final_campaign.py)
and [raw evidence](evidence/native-rendering-renaissance-001/final-physical-campaign-002/)
bind the measurements to this build.

The sections below preserve the initial three-world study and candidate 001/002
results as historical exact-image evidence. They do not describe the current
installed app unless explicitly stated.

## Worlds

| Preset | Scene | Visual construction |
|---:|---|---|
| 0 | Cloudsea Archipelago | Seven separated floating mesas, stepped cliff shelves, occasional crystal peaks, a low drifting cloud bank and a low forward flight path through an island gap. |
| 1 | The Amber Rift | A winding 3-cell animated river, 2-cell dark wet banks, an alluvial floor, terraced canyon walls and a hazy outer mesa. |
| 2 | Lumenopolis | Coherent 8×8 building lots, broad orthogonal avenues, a civic plaza, ring roads, a central spire, stable lit windows and a low tangent-facing orbit along the inner boulevard. |

All scenes use the same classic-ESP32-friendly heightfield projection. Each
world has a 128×128 byte height map and a 4-bit material map; lighting is
derived from the neighboring heights while projecting. The camera advances
front-to-back through 168 depth samples per screen ray. The map wraps in both
directions and represents a repeating terrain tile. There are no overhangs or
caves: steep height changes against Air cells provide the floating island
edges.

## Controls

Use the Foundation UART protocol while the application is running:

```text
status
scene voxelworld
preset 0
palette 2
params 0.5 0.5
```

`preset 0..2` selects the world. Parameter X changes steering in Cloudsea and
the Rift, and orbit pace in Lumenopolis; parameter Y changes camera altitude in
all three. The gallery uses palette 2 for Cloudsea, 1 for the Rift and 0 for
Lumenopolis. `next` and `previous` navigate scenes; board touch navigation uses
the Foundation touch UI.

The native renderer can make exact-size previews from the repository root:

```powershell
build-voxel-worlds/Release/visions.exe render --scene voxelworld --preset 0 --palette 2 --frames 45 --out out/cloudsea.bmp
build-voxel-worlds/Release/visions.exe render --scene voxelworld --preset 1 --palette 1 --frames 45 --out out/amber-rift.bmp
build-voxel-worlds/Release/visions.exe render --scene voxelworld --preset 2 --palette 0 --frames 45 --out out/lumenopolis.bmp
```

The retained PNGs in [`previews/`](previews/) are exact 320×240 native-host
renderer output converted losslessly to PNG. They are not LCD captures.

### Native previews

![Cloudsea Archipelago, native-resolution host render](previews/cloudsea-archipelago.png)

![The Amber Rift, native-resolution host render](previews/amber-rift.png)

![Lumenopolis, native-resolution host render](previews/lumenopolis.png)

## Resource budget

| Allocation | Bytes |
|---|---:|
| Height map (128 × 128 bytes) | 16,384 |
| Packed material map (4 bits × 128 × 128 cells) | 8,192 |
| Native indexed projection (320 × 240 bytes) | 76,800 |
| **Scene Arena use** | **101,376** |
| Foundation scene Arena ceiling (144 KiB) | 147,456 |
| Remaining budget below that ceiling | 46,080 |

The 101,376-byte request is a single contiguous internal-SRAM Arena allocation.
On the first physical startup attempt, the previous 125,952-byte variant failed:
free internal heap was 236,700 bytes, but the largest block was only 110,580 B
after the display and DMA buffers. Packing the 10-value material enum to four
bits per cell and deriving lighting from the same height neighbours removed
24,576 Arena bytes without quantizing the native indexed frame. The redesigned
request leaves 9,204 B against that observed largest block; confirm the actual
largest block and live allocations again on hardware before accepting it.
Scene update/render timing, touch responsiveness and sustained cycling remain
physical qualification gates.

## Rendering refinements

The projection preserves native pixels while avoiding a variable integer
division for every depth sample. A 338-byte read-only Q16 reciprocal table covers
depths 2–168; bounded quotient correction restores exact C++ truncation toward
zero for positive and negative numerators. Materials that do not need vertical
elevation compute shade and distance fog once per visible voxel sample, then
fill its vertical span; the detailed path remains for canyon strata, lit city
windows and spire flecks. Avenue lane accents still apply only at the projected
surface edge. The 4-bit material packing and derived lighting preserve the
previous 8-bit output codes. These changes add no full-frame quantization.

Cloudsea's moving cloud veil is generated only over unoccluded sky in a bounded
108-row band. It uses two sine-table evaluations per eligible sky pixel and
adds no memory. Its actual frame cost still needs target timing; the upper bound
is 69,120 table lookups per Cloudsea frame before island occlusion.

### Lumenopolis camera and collision

The city camera now runs at street height: at the default altitude parameter
`Y=0.5`, its eye is 75 world units above the map, compared with road surfaces
at 58–61. The altitude control changes that eye height over a bounded 18-unit
range. Lumenopolis follows a widened, ten-cell inner civic ring road around
the central spire. Its view points along the orbit tangent, keeping movement
and perspective aligned. Parameter X changes the orbit pace between 16 and 32
phase units per frame; it never stops at the default midpoint. The camera still
uses the height-aware collision check and two-cell clearance as a safety guard.
Cloudsea and The Amber Rift retain their free-flight camera.

The initial 8-cell ring candidate matched serial and dual-core projection at
frame hash `b5404fe09ab168b8` and state hash `4ae1ea95407dcd5f`, but a longer
collision audit found that its orbit stopped after 1,636 frames. The ring was
widened to ten cells;
the corrected 4,000-frame serial and dual-core run now matches at frame hash
`acac57e91169d95d` and state hash `14d6f1db02f5a0ca`. The corrected native-only
4,000-sample run produced 4,000 unique frame hashes with no repeated adjacent
frame. At 126 frames, Cloudsea and The Amber Rift also matched
between serial and dual-core projection. These checks establish host output
determinism and route continuity; the separate CYD camera and timing evidence
appears below.

The following frame is a 320×240 native host render from the 4,000-frame city
run. It is software output, not a photograph or LCD GRAM readback.

![Lumenopolis after the street-height camera has followed the city route for 4,000 frames](previews/lumenopolis-street-camera-4000.png)

The compact host frame hashes for seed `0x574f524c`, 45 scene updates, and the
gallery palettes (2, 1, 0) are `b6d8c0bd5f34813e`, `b3b8f0e652cb5d1b`, and
`c414961091d317b8`, matching the earlier 125,952-byte renderer exactly. New
state hashes are `097c03010e0b69bb`, `c1ae521386eae24f`, and
`f819baf20e0b1edb`. The exact render commands appear above; physical smoothness
and FPS are not inferred from these hashes.

## Build and qualification status

From the repository root:

```powershell
python -m platformio run -e cyd
cmake -S . -B build-voxel-worlds -G "Visual Studio 17 2022" -A x64 -DVISIONS_BUILD_TESTS=OFF
cmake --build build-voxel-worlds --config Release --target visions
```

The target build is O2, classic ESP32 at the Foundation defaults of 240 MHz CPU
and 40 MHz LCD SPI. The compact scene was installed and booted on the mission
CYD (MAC `b8:bb:11:82:b2:24`) with the full 101,376-byte Arena and no allocation
failure. Physical startup reported 134,348 bytes free heap, 128,868-byte heap
minimum, and an 86,004-byte largest free block; each display strip used 10,240
bytes. These values apply to compact candidate 001, before the current camera
change.

The 96-frame, uncapped physical baseline for candidate 001 was stable (zero
telemetry drops):

| World | Median FPS | Median frame interval | P95 frame interval | Median simulation | Median raster | Median present |
|---|---:|---:|---:|---:|---:|---:|
| Cloudsea Archipelago | 17.24 | 57.988 ms | 58.050 ms | 17.413 ms | 25.111 ms | 38.745 ms |
| The Amber Rift | 14.71 | 68.001 ms | 68.099 ms | 32.128 ms | 8.936 ms | 34.237 ms |
| Lumenopolis | 18.18 | 54.995 ms | 55.342 ms | 19.135 ms | 8.773 ms | 34.191 ms |

The table separates full displayed-frame cadence from software projection and
raster time; LCD transfer/presentation is a substantial part of each interval.
Candidate 001 did not meet 24 FPS. Candidate 002 is installed and booted on
the mission CYD. Its 6-case, 96-frame physical campaign was repeated twice at
240 MHz CPU and 40 MHz LCD SPI, with HUD off, no FPS cap, 8-row strips,
full-screen window transport and matched gallery palettes:

| World | Serial FPS | Dual-core compute FPS | Serial / compute median interval | Serial / compute P95 interval |
|---|---:|---:|---:|---:|
| Cloudsea Archipelago | 17.20 | 19.61 | 58.024 / 51.005 ms | 59.009 / 51.082 ms |
| The Amber Rift | 14.93 | 18.87 | 67.000 / 53.000 ms | 67.089 / 53.062 ms |
| Lumenopolis | 17.89 | 21.00 | 56.004 / 47.922 ms | 56.187 / 48.104 ms |

Serial and dual-core frames matched exactly for every world. The repeat
campaign reproduced the medians within 23 µs. Compute improved displayed
throughput by 14–27%, but the full-screen worlds remain below the 24 FPS goal.
Minimum free heap during these runs was 129,760 bytes, the largest block was
86,004 bytes, and the scene Arena used 101,376 bytes. Telemetry drops were
zero. See the per-window breakdown and limits in
[`evidence/camera-route-002/`](evidence/camera-route-002/README.md), with raw
captures in [`physical-campaign-001/`](evidence/camera-route-002/physical-campaign-001/)
and [`physical-campaign-002/`](evidence/camera-route-002/physical-campaign-002/).

The app image was written and separately readback-verified at `0x10000`; the
existing bootloader and partition table were retained. The firmware booted
with the expected source and allocator. The owner reviewed the CYD display and
confirmed that the corrected Lumenopolis route looks spatially coherent. LCD
GRAM readback has not been run.

The existing 39-preset population qualification receipt predates this scene;
the new voxel worlds have not been included in that historical test cohort.

## Source

- Scene implementation: [`src/population/worlds.cpp`](../../src/population/worlds.cpp)
- Registry: [`src/population/population.cpp`](../../src/population/population.cpp)
- Arena contract: [`include/visions/scene.h`](../../include/visions/scene.h)
- Renderer gallery: [`tools/gallery.py`](../../tools/gallery.py)
