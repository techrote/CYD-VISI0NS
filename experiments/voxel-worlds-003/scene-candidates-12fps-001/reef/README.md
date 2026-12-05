# Stormglass Reach — voxel archipelago candidate

Stormglass Reach is a standalone native-resolution voxel flight scene for the
classic CYD. It flies through a sinuous open-water channel between large,
terraced islands. The island relief, dark basalt shelves, broken foam, shifting
glints, cloud bank and sun provide a readable route and moving depth cues.
There is no HUD or test-pattern overlay. Every target pixel is rendered at
native 320×240 resolution; the host render does not scale a smaller image.

This directory preserves the standalone host prototype and its original
design/performance evidence. The firmware now registers a scene with ID
`stormglass`. Its target source is byte-identical to this prototype's scene
source and header; the tested image and target source-tree identity are recorded
below. The host harness, captures and host timings remain separate evidence and
must not be mistaken for physical measurements.

## Registered target and physical qualification

The corrected trio application registered Stormglass alongside Verdant Sink
and Citadel Pass. Its exact O2 image was installed on the mission CYD and
measured with the display active at native 320×240 RGB565. The image records
its full source-tree fingerprint below. The shared firmware worktree has since
changed in other inputs; at this documentation audit (2026-12-04), its
fingerprint is
`0ce3c10c0b5e04fa670dfd4504b71fa00b45d4f6a7b8e73fd951768e31bd7a51`, so the
current tree is not the installed image's source tree.

| Item | Physically measured target |
|---|---|
| Registered scene ID | `stormglass` |
| Target source | `src/population/stormglass_voxel.cpp`, SHA-256 `bc7991adf5f351cc56bcec1e106e91b3436cab3599c9964e1014b0c388292850` |
| Target header | `src/population/stormglass_voxel.h`, SHA-256 `013afff0afcbfeaca07cfe69f1a7a1a3495da4135ac9fafe2c0a2d99ce52b470` |
| Standalone prototype source/header | `stormglass_voxel.cpp/.h`; each has the same SHA-256 as its corresponding target file above |
| Source commit + source-tree SHA-256 | `1671aa12eabf3c48362a38bd02579a01575ad5e7` + `375f40b016d68a6b8d29dc678a981af4c82e43d144b4c187c0e6abff053d92b1` |
| Installed app | 647,440 bytes; SHA-256 `cf365ff510855d192faa80e6621fcf589336c07c26123d485b7e1551ff33b16c` |
| Board / operating point | ESP32-2432S028R, MAC `b8:bb:11:82:b2:24`; O2, 240 MHz CPU, 40 MHz LCD SPI; 16-row windows, dual-core raster and compute worker |
| Stress run | 9 cohorts / 864 complete samples for this scene across its three presets; normalized route pace and eye height 1.0, horizon row 32 |
| Measured interval | Median 51,001 µs; p95 51,148 µs; max 52,091 µs; slowest observed 19.20 FPS |
| Minimum resources | Free heap 126,944 B; largest block 86,004 B |

The corrected trio's [physical results](../../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/analysis/PHYSICAL-RESULTS-001.md)
and [image provenance](../../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/image-provenance-001/IMAGE-PROVENANCE.md)
are authoritative for the target measurement. The run passed the 12 FPS
complete-frame limit on every tested sample. It recorded firmware-rendered
software frame hashes and accepted pixel counts; this CYD has no LCD GRAM
readback. The result does not prove panel pixel identity or optical quality,
and the repeated stress cohorts are not multi-day thermal or power-cycle
endurance qualification.

## Native audition

Each panel below is a full native 320×240 host render. The side-by-side sheet
joins the three full-size frames; it does not resize them.

![Stormglass three-palette native frames](native-evidence-002/three-palettes-native.png)

Animated examples show six successive route positions in each palette:
[Ember Tidelands](native-evidence-002/motion-p0.gif),
[Glacial Passage](native-evidence-002/motion-p1.gif),
[Verdant Reach](native-evidence-002/motion-p2.gif).

These are host-generated RGB565 scene outputs, not photographs or LCD
readbacks. Native PPM captures and per-frame timing/hash CSVs are preserved in
`native-evidence-002/`.

## Rendering and control

- A 128×128 periodic height map and packed 4-bit material map describe waves,
  beaches, basalt, stratified cliffs, grass, dark canopy and small crystal
  flecks. Seven islands alternate around a protected central flight corridor.
- One view ray per output column projects the height field front-to-back. A
  fixed set of at most 80 depth samples per column stops early when the column
  is fully covered.
- The animation advances the camera through the world map. Sea crests are
  world-anchored; a small phase modulation moves their glints without rebuilding
  the height field. The gentle route curve drives a small camera yaw.
- `params.x` controls flight pace (0.14–0.48 world cells per 60 Hz update).
  `params.y` controls eye height (31–53 world units). The common live horizon
  override accepts rows 32–144; `-1` restores the scene's row-90 automatic
  framing. When the effective horizon changes, `update()` rebuilds the small
  sky/cloud lookup tables. `setHorizonRow()` also rebuilds those tables when
  needed, then calls `project(nullptr)` and recomputes the full 320×240 indexed
  frame immediately.
- The three scene presets change terrain accents: Ember Tidelands, Glacial
  Passage and Verdant Reach. Global RGB565 palettes remain selectable by the
  application.
- The projection can use the existing synchronous column work partitioner;
  the native evidence uses a serial path. Each worker would own distinct image
  columns. No worker is retained across a frame.

## Resource and workload bounds

| Resource/work | Bound or native observation |
|---|---:|
| 128×128 byte height map | 16,384 B |
| 128×128 4-bit material map | 8,192 B |
| Native indexed image | 76,800 B |
| Scene arena total | **101,376 B** |
| MSVC x64 scene object | 1,288 B (target ABI size may differ) |
| Projection samples per frame | **25,600** (80 × 320; all six 180-frame host runs hit the cap) |
| Projection reciprocal table | 642 B (`321 × uint16_t`; compile-time read-only data) |
| `project()` indexed-image clear (`std::fill`) | 76,800 byte writes per full frame |
| Terrain vertical-span writes | ≤76,800 indexed-byte writes per full frame |
| Clear plus terrain writes | ≤153,600 indexed-byte writes per full frame |
| Init map construction | One pass over 16,384 cells with up to 7 island shape checks/cell |
| Per-frame allocation | None after `init()` |

The work cap bounds map visits, not cycles. Every visited pixel can perform a
wave lookup, material selection, reciprocal depth projection and a vertical
span fill; target cycle cost needs physical measurement. The scene needs no
PSRAM and uses the existing 101,376-byte arena budget. Object memory is
additional to the arena and will depend on the target compiler ABI.

## 12 FPS target and evidence boundary

The requested “above 12 FPS at all times” goal is a strict complete-frame
deadline of **83,333 µs**. The host timing below does not demonstrate that
target, but the separate corrected-trio run linked above measured all 864
Stormglass frame intervals below the deadline with the LCD active. A 40 MHz
SPI transfer of a full 320×240 RGB565 frame has a 30.72 ms wire-only lower
bound; the remaining time is shared by raster work, driver/DMA waits and
service overhead. The physical interval values apply only to the exact
corrected-trio image, board, clocks, transport and stress settings in that
report.

The native timing executable enables `VISIONS_STORMGLASS_COUNT_WORK` so it can
record each map visit; that counter adds one increment per projection sample
and is not enabled in the target compile. Xtensa GCC 8.4 compiled the same
scene source used by the registered target to an O2 relocatable object with
conversion warnings treated as errors: 11,576 bytes of `.text`, zero `.data`
and zero `.bss` in that standalone object. This is not the linked firmware's
flash/RAM delta. The host timings below describe native harness behavior and
deterministic output only; they cannot be converted into CYD FPS.

| Evidence | Result | Scope |
|---|---|---|
| MSVC Release C++17 harness | PASS | Three presets, 180 measured frames each |
| Deterministic replay | PASS | Three presets × 96 serial frames; state and pixel hashes match |
| Horizon controls | PASS | Rows 32 and 144 differ; `-1` restores the baseline image |
| Eye-height control | PASS | Endpoint images differ |
| Projection cap | PASS | ≤25,600 samples/frame; no target cycles inferred |
| Xtensa GCC syntax | PASS | `-O2 -Wall -Wextra -Wconversion -Werror=conversion -fsyntax-only` |
| Xtensa GCC object build | PASS | O2 object `.text` 11,576 B; no linked-image size claim |
| Complete CYD frame ≤83,333 µs | **PASS for corrected trio image** | Stormglass 864/864 measured intervals passed; see physical report |
| LCD appearance / motion | **UNQUALIFIED** | Native software renders only; no panel screenshot/readback |
| Multi-day thermal / power-cycle endurance | **UNQUALIFIED** | Repeated stress cohorts are not long-duration endurance |

The latest native host summary is in
[`native-evidence-002/ANALYSIS.md`](native-evidence-002/ANALYSIS.md). It reports
host microseconds and the observed sample bound, not embedded performance.

## Reproduce

From the repository root with Visual Studio 2022 C++ tools and CMake. The
captured host build used CMake 3.31.6 and MSVC 19.38.33145 for x64; the target
compile check used Espressif Xtensa GCC 8.4.0 (`esp-2021r2-patch5`):

```powershell
cmake -S experiments/voxel-worlds-003/scene-candidates-12fps-001/reef `
  -B out/stormglass-candidate-001 -G "Visual Studio 17 2022" -A x64
cmake --build out/stormglass-candidate-001 --config Release --parallel
out/stormglass-candidate-001/Release/stormglass_native.exe `
  experiments/voxel-worlds-003/scene-candidates-12fps-001/reef/native-evidence-002
python experiments/voxel-worlds-003/scene-candidates-12fps-001/reef/make_gallery.py `
  --evidence experiments/voxel-worlds-003/scene-candidates-12fps-001/reef/native-evidence-002
python experiments/voxel-worlds-003/scene-candidates-12fps-001/reef/analyze_native.py
```

The native harness writes six frames per preset at frame indexes 0, 35, 71,
107, 143 and 179 plus a raw 180-row CSV with update, raster and combined host
microseconds, ray sample counts, state hash and RGB565 frame hash. The gallery
builder preserves each 320×240 capture at full size. The analyzer verifies the
CSV length/order, non-static pixel hashes and the 25,600-sample source bound
before writing `ANALYSIS.md` and `analysis.json`.

The target syntax-only check used for the evidence is:

```powershell
C:\Users\_\.platformio\packages\toolchain-xtensa-esp32\bin\xtensa-esp32-elf-g++.exe `
  -std=gnu++17 -O2 -Wall -Wextra -Wconversion -Werror=conversion -fsyntax-only `
  -I include `
  -I experiments/voxel-worlds-003/scene-candidates-12fps-001/reef `
  experiments/voxel-worlds-003/scene-candidates-12fps-001/reef/stormglass_voxel.cpp
```

The separate object-build command used for the 11,576-byte Xtensa `.text`
record was:

```powershell
C:\Users\_\.platformio\packages\toolchain-xtensa-esp32\bin\xtensa-esp32-elf-g++.exe `
  -std=gnu++17 -O2 -Wall -Wextra -Wconversion -Werror=conversion -c `
  -I include `
  -I experiments/voxel-worlds-003/scene-candidates-12fps-001/reef `
  experiments/voxel-worlds-003/scene-candidates-12fps-001/reef/stormglass_voxel.cpp `
  -o experiments/voxel-worlds-003/scene-candidates-12fps-001/reef/native-evidence-002/stormglass_voxel_xtensa.o
C:\Users\_\.platformio\packages\toolchain-xtensa-esp32\bin\xtensa-esp32-elf-size.exe `
  experiments/voxel-worlds-003/scene-candidates-12fps-001/reef/native-evidence-002/stormglass_voxel_xtensa.o
```

## Exact host and target provenance

The final native run used Git base `1671aa12eabf3c48362a38bd02579a01575ad5e7`
in the shared dirty worktree. This candidate and its host evidence are
uncommitted. The exact standalone candidate inputs and final host executable
SHA-256 values are listed in [`SHA256SUMS.txt`](SHA256SUMS.txt). Inputs were
seed `0x4f434541`, normalized parameters x=0.53 and y=0.38, automatic horizon,
a serial render path, 60 Hz fixed update delta and 180 measured frames per
preset. Scene preset 0 used global palette Tidal (index 2), preset 1 Mineral
(index 4), and preset 2 Verdant (index 7). Native timing records are preserved
unchanged under `native-evidence-002/`.

The installed target is identified by source-tree SHA-256
`375f40b016d68a6b8d29dc678a981af4c82e43d144b4c187c0e6abff053d92b1` and app
SHA-256 `cf365ff510855d192faa80e6621fcf589336c07c26123d485b7e1551ff33b16c`.
The shared tree now has the different fingerprint recorded above. The target
scene source/header hashes are also the standalone prototype hashes above; the
full source-tree fingerprint and app image hash remain the identity of the
physically measured build.

## Current target disposition

The historical integration handoff has been superseded: `stormglass` is
registered and physically measured in the corrected trio O2 image identified
above. Future firmware edits belong in the registered source under
`src/population/`; rebuild and requalify any changed image before carrying
forward this result. The corrected-trio campaign establishes the tested 12 FPS
floor only. Panel pixel identity, optical visual acceptance and multi-day
endurance remain unqualified.
