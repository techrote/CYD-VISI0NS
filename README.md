# CYD-VISI0NS

**A graphics laboratory and visual instrument for the classic ESP32 CYD.**

Native procedural fields, optical illusions, packed bitplane composition,
CyberSand-inspired materials, software worlds and high-fidelity demoscene
effects on an inexpensive 320×240 RGB565 display. The primary target is the
dual-core ESP32-2432S028R at 240 MHz with a 40 MHz ILI9341 SPI bus. Standalone
graphics are the focus; no PSRAM, radio, audio or auxiliary processor is required.

## Current mission CYD

The mission CYD (COM28, MAC b8:bb:11:82:b2:24) now runs the **same-image DMA preparation comparison** in the Stormglass l/m/n lane: clean source `49c83777af2ee73328212418652139e9bf46d509`, tree `ada9e83001b8318247756673571e0166b9e292f9daa20021c9c70983f5028b86`, app SHA-256 `a367498ae8ff9e16342eb119681a10369a0ab78a28bfe078b70d154e6fb08bde`. The 778,800-byte image is VALID in running/selected slot `0x190000`, with first-frame self-test PASS. It uses O3 application code/O2 dependencies at 240 MHz CPU, 40 MHz LCD, native 320×240, 4 MiB flash and no PSRAM. Seven gated scene/kernel IDs extend the experimental roster to 39; ordinary builds keep 32. The default-off `prepare 0/1` mode and its physical evidence are recorded in [the DMA comparison](experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/PERFORMANCE-RESULTS-001.md). The earlier [l/m/n campaign](experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/README.md) remains a separate immutable baseline.

The same-image preparation comparison completed **24 cohorts / 2,304 frames**. Moving byte swapping into the preceding DMA window reduces complete interval medians by **3.6–7.3%**, with improved P95/maxima in all six tested groups and matching final native output. Lantern stream improves 42.070→39.012 ms (23.77→25.63 median FPS); the more expensive Amber and Breakwater updates still set substantial limits. No resolution, colour, scene-detail or clock change is involved.

The previous clean O3 image's physical matrix covered Voxelworld, Tidelock, Renaissance and Expedition, all three presets, window and stream transport, two repeats and 96 measured frames per cohort: 48 cohorts / 4,608 frames. Every sample passed the >12 FPS floor; pooled median was 20.74 FPS and the slowest measured interval was 55.169 ms (18.13 FPS equivalent). None met the 28 FPS stretch. Window/stream output hashes matched in all 24 paired comparisons, with zero telemetry drops. These are firmware render/submit/transfer intervals on that exact earlier image; LCD GRAM, panel scanout and optical refresh were not measured.

See the [physical qualification report](experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/final-physical-campaign-002/PHYSICAL-QUALIFICATION.md), [immutable app-only package](experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/installed-image-001/README.md), [current board record](docs/CURRENT-STATE.md) and [performance findings](docs/PERFORMANCE.md).
## See every effect

The new [Stormglass l/m/n physical report](experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/PHYSICAL-RESULTS-001.md)
records 3,456 measured frames: all meet the 12 FPS floor; pooled scene median
rates are 23.71 FPS (Lantern Gorge), 17.53 (Amber Shear), and 18.11 (Breakwater
serial traversal). All final software hashes match native oracles. The
same-image kernel/schedule comparison is also complete; this is fixed-step
timing, with panel scanout and full interactive timing still unmeasured.

![Stormglass l/m/n native final-frame references](experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/host-oracles-001/primary-contact-sheet.png)

These native host frames match the completed physical software hashes; they
are not LCD GRAM captures. The [voxel technique guide](docs/voxel-techniques/README.md)
documents the rendering recipes, measured wins and losses, source domains,
memory/transport budgets and next experiments.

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
| Reuse voxel rendering and optimisation tricks | [Voxel technique guide](docs/voxel-techniques/README.md) |
| Understand PR consolidation and independent alternatives | [Merge ledger](docs/MERGEDOWN-001.md) |
| Port shaders into another context | [Shader reference cards](experiments/physical-envelope-001/research/shader-reference/INDEX.md) |
| Inspect physical measurement methodology | [Qualification contract](docs/QUALIFICATION.md), [lab test suite](experiments/physical-envelope-001/TEST-SUITE.md) |

## Independent firmware lanes

The Foundation application provides scene engines, presets, parameters, touch
interaction and a native desktop evaluator. Its registered native lineup
contains five kernel scenes and 27 population scenes, with 96 preset frames.
The gated l/m/n image adds seven experimental selections for 39 total; its
60-cohort campaign is separate from the previous four-family O3 checkpoint.
Neither matrix physically qualifies every registered scene.

The laboratory retains independent kernels and transport experiments. The
oil/material, retro/HQ, optical-texture and richer builds are separate
executables, so competing approaches remain reproducible without forcing one
renderer. Their archived performance results remain bound to each image SHA.

The voxel source now combines the original native-resolution worlds, live
horizon controls, ocean and camera work, Saltglass, Stormglass derivatives,
and the six Renaissance/Expedition worlds. PR #26 and #27 document the early
voxel changes and their cumulative optimization tranche. The exact integrated
source/image qualification is recorded above; older trio, Saltglass and
Stormglass O2 measurements remain useful historical evidence only.

The isolated [Stormglass prototype family](experiments/voxel-worlds-003/prototype-stormglass-v2x/INDEX.md)
now contains v2c–v2n with per-scene source, native host previews, replay
evidence and clearly bounded claims. The v2l–v2n tranche applies and tests
techniques from PR #27: visibility/depth rejection, signed quotient stepping
with fog hoisting, and serial/interleaved/grouped column scheduling. Original
specimens remain isolated; exact v2l/m/n snapshots are now admitted by the
explicit experimental build gate for matched physical tests. Host operation
counts and probes remain distinct from the image-specific physical findings.

The richer gallery has 114 scenes: 36 new demonstrations, 72 preserved Claude
HQ scenes and six dramatic derivatives. It starts a twelve-second automatic
tour. Tap the left third for the previous effect, the right third for the next,
and hold the middle third for 650 ms to toggle automatic scene changes. Effect
animation continues in manual browsing. Physical touch validation is pending.
Serial parameters and deterministic timing/screenshot commands are documented
in the [richer guide](experiments/physical-envelope-001/RICHER-EFFECTS-001.md).

The recovered [artist kernels](experiments/artist-packs-001/README.md) retain
three 512-variant parameterized packs and a standalone spacecraft geometry
study. They remain a separate native prototype collection; their 29/30/31 FPS
labels are design metadata, not measurements or firmware admission. The
[optical/shader audition](experiments/physical-envelope-001/optical-illusion-lab/README.md)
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
