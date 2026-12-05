# CYD-VISI0NS

**A graphics laboratory and visual instrument for the classic ESP32 CYD.**

Native procedural fields, optical illusions, packed bitplane composition,
CyberSand-inspired materials, software worlds and high-fidelity demoscene
effects on an inexpensive 320×240 RGB565 display. The primary target is the
dual-core ESP32-2432S028R at 240 MHz with a 40 MHz ILI9341 SPI bus. Standalone
graphics are the focus; no PSRAM, radio, audio or auxiliary processor is required.

## Current mission CYD

The recorded mission-board image is the O2 Stormglass v2 gallery on the
classic ESP32 CYD (COM28, MAC `b8:bb:11:82:b2:24`). The exact app binary,
manifest and source fingerprint are retained in the
[physical image record](experiments/voxel-worlds-003/evidence/stormglass-v2-registered-001/README.md).
Its matched stream-transport campaign measured **21.89 average / 22.73 peak
FPS** for Stormglass v2a and **20.68 average / 20.92 peak FPS** for v2b; all
3,456 measured frames across window and stream paths met the 12 FPS floor.
Stream is the recorded selected transport. These are exact-image results for
the six Stormglass scene/preset cohorts, not a blanket rate for every effect.
See [physical performance findings](docs/PERFORMANCE.md) and the
[current board and qualification record](docs/CURRENT-STATE.md).

## See every effect

The **[complete FX atlas](docs/fx-atlas/README.md)** contains an individual
screenshot for every catalogued test effect, grouped by firmware family, with
source paths and capture provenance. LCD GRAM readbacks and host renders are
labelled separately. Scene IDs belong to their named firmware lineup.

The atlas covers **1,992 effect, preset and parameter-variant entries across
20 families**: 69 retained LCD GRAM captures and 1,923 host frames. This includes
1,536 related artist-pack variants; the count does not mean 1,950 independent
engines or physically qualified effects. Native frames retain their original
pixels, while compact scaled contact sheets provide navigation.

![Six derivative scenes captured from LCD GRAM](experiments/physical-envelope-001/evidence/richer-effects-004/physical-derivatives-600-001/physical-atlas/atlas-6-lcd-gram.png)

These six images are controller-memory readbacks at native 320×240. All match
their tick-17 host RGB565 references exactly. Static readbacks do not establish
motion quality or optical panel refresh rate.

![36 richer demonstrations captured from LCD GRAM](experiments/physical-envelope-001/evidence/richer-effects-002/physical-new600-snapshots-001/physical-atlas/atlas-36-lcd-gram.png)

The second sheet belongs to richer candidate 002. Each image in the atlas links
to its own source evidence; later source changes do not relabel historical
captures as current-image qualification.

## Start here

| Task | Guide |
| --- | --- |
| Browse every test effect | [FX atlas and coverage inventory](docs/fx-atlas/README.md) |
| Build, run and reproduce checks | [Build and run](docs/BUILD-AND-RUN.md) |
| Identify firmware lanes and last recorded board image | [Current state](docs/CURRENT-STATE.md) |
| Understand measured limits and rendering choices | [Performance findings](docs/PERFORMANCE.md) |
| Understand PR consolidation and independent alternatives | [Merge ledger](docs/MERGEDOWN-001.md) |
| Port shaders into another context | [Shader reference cards](experiments/physical-envelope-001/research/shader-reference/INDEX.md) |
| Inspect physical measurement methodology | [Qualification contract](docs/QUALIFICATION.md), [lab test suite](experiments/physical-envelope-001/TEST-SUITE.md) |

## Independent firmware lanes

The Foundation instrument provides scene engines, presets, parameters, touch
interaction and a native desktop evaluator. Its refreshed native gallery now
includes five kernel scenes plus all 27 population scenes (96 preset frames).
The physical laboratory retains
independent kernels and transport experiments. The lab's oil/material, retro/HQ,
optical-texture and richer builds are separate executables, allowing competing
approaches to remain reproducible without forcing a common renderer.

The isolated `lab/voxel-worlds-001` branch adds three **native-resolution 3D
worlds** to Foundation: Cloudsea Archipelago, The Amber Rift and Lumenopolis.
Their design, SRAM budget, host previews and physical qualification status are
recorded in [VOXEL-WORLDS-001](experiments/voxel-worlds-001/README.md).
The current branch continues with Canopy, Rift Causeway and Solar Flux view
controls, a Saltglass depth study, and several voxel scene packs. The mission
CYD now runs the O2 image with the original trio plus Stormglass v2a/v2b. The
v2 repeated stress campaign recorded 1,728 full-frame samples; all met the
12 FPS floor, with a worst observed interval of 50.220 ms (19.91 FPS). The [voxel-worlds iteration
003 index](experiments/voxel-worlds-003/README.md) and [day progress
ledger](experiments/voxel-worlds-003/evidence/voxel-day-20261204-001.md)
separate implementation, physical evidence, agent reviews and remaining
qualification work.

The current mission image is the Stormglass v2 O2 candidate, app SHA-256
`0d65a6a28662344d7052d944742bc15d22e73be358cf75c6ae69a24bf91ea132`, source
tree `0ce3c10c0b5e04fa670dfd4504b71fa00b45d4f6a7b8e73fd951768e31bd7a51`.
It is displaying v2a with stream transport selected. Matched window/stream
trials preserve identical preset seeds and final frame/state hashes; average rates are 21.89 FPS for
v2a and 20.68 FPS for v2b on stream. See the [transport comparison](experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/PHYSICAL-TRANSPORT-AB-001.md).
The prior Saltglass and corrected-trio campaigns remain valid for their exact
historical images. See the [v2 physical report](experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/stormglass-v2-install-001/physical-qualification-001/PHYSICAL-RESULTS-001.md),
[original trio report](experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/analysis/PHYSICAL-RESULTS-001.md)
and [candidate pack](experiments/voxel-worlds-003/scene-candidates-12fps-001/README.md).

The richer gallery has 114 scenes: 36 new demonstrations, 72 preserved Claude
HQ scenes and six dramatic derivatives. It starts a twelve-second automatic
tour. Tap the left third for the previous effect, the right third for the next,
and hold the middle third for 650 ms to toggle automatic scene changes. Effect
animation continues in manual browsing. Physical touch validation is pending.
Serial parameters and deterministic timing/screenshot commands are documented
in the [richer guide](experiments/physical-envelope-001/RICHER-EFFECTS-001.md).

The recovered [artist kernels](experiments/artist-packs-001/README.md) retain
three 512-variant parameterized packs and a standalone spacecraft geometry
study. They are a separate native prototype collection; their 29/30/31 FPS
labels are design metadata and they have not been admitted to CYD firmware.
The [optical/shader audition](experiments/physical-envelope-001/optical-illusion-lab/README.md)
adds eighteen independent illusion and texture scenes with its own firmware,
controls, host oracles and historical physical evidence.

## What the hardware has demonstrated

A full RGB565 frame is 153,600 bytes, giving an ideal 30.720 ms payload time at
40 MHz SPI. Qualified fast paths reach approximately 30.77 ms service intervals
by overlapping native tile computation with DMA and using a continuous address
window. Exact specialization and internal-SRAM lookup placement leave more CPU
budget for useful detail. They do not increase the SPI payload capacity.

In richer candidate 002, 35 of 36 new scenes completed their 600-frame cohort
with zero 30 FPS deadline misses. Candidate 004's six dramatic derivatives ran
three 600-frame repeats each; Ringed World passed its 16 FPS target, while the
other five missed their inherited targets. These are frame-service results,
scoped to exact firmware hashes and parameters. They are not blanket FPS claims
for the repository. See [the measured tables](docs/PERFORMANCE.md).

Raw UART, frame samples, receipts, build logs, native references, source archives,
and retained binaries live under `experiments/physical-envelope-001/evidence/`.
Failed optimisations and target misses remain useful research evidence. The
merged source tree requires its own hardware qualification before its timings
can replace those of an archived image.

## Development and provenance

Start with [AGENTS.md](AGENTS.md), [roadmap](docs/ROADMAP.md) and the qualification
contract. Preserve full-quality defaults, make approximations explicit, and
measure compute, transfer and input costs independently where possible. Classic
ESP32 does not provide S3 SIMD. Never infer board identity from a COM number.

The historical [cyd-diviner campaign](https://github.com/techrote/cyd-diviner/pull/7)
and [USBaudio-ESP32S3](https://github.com/techrote/USBaudio-ESP32S3) supplied
measurements and numerical research. CyberSand inspired shader interpretations;
source provenance and reuse limits are recorded in shader cards and component
notices. This repository does not assert a blanket license for donor code or
assets. Review the relevant notice before reuse.

Integration consolidates research and documentation. It is not a production
release, a new flash operation or a declaration that every hardware gate passed.
