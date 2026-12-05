# Current recorded state

This is the canonical operational summary, refreshed 2026-12-05. Historical
handovers and evidence directories describe their own source/image
checkpoints. A repository merge or a new host build does not change the
firmware on a physical board.

## Mission CYD

The mission CYD is COM28, MAC b8:bb:11:82:b2:24, ESP32-D0WD-V3 revision
3.1 with 4 MiB flash and no PSRAM. CPU is 240 MHz; ILI9341 writes are 40 MHz
SPI and output is native 320×240 RGB565. COM16 and COM27 are other specimens
and were not accessed during this campaign.

| Identity | Value |
|---|---|
| Retained application | [Clean integrated O3 image](../experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/installed-image-001/ota-app-only/firmware/firmware.bin) |
| Image length | 692,944 bytes |
| Image SHA-256 | 93bab76b81eeb796d82806794565c748a73e19eaf5fc71631db6f95d2b594342 |
| Source-tree digest | 722deee8f04005fa401104affbb47f7fd0145c20b145828c637ef683821e7bae |
| Source commit | 35301f769b7a2e2fcb0d79c7258ab7f19a53b6b6, clean |
| Running/selected slot | 0x190000, VALID (image_state=2, state_result=0) |
| First-frame self-test | PASS; qualification_reject=false |
| Last displayed scene | Renaissance, preset 0, HUD off, window transport; native 320×240 |
| Physical matrix | Four voxel families × three presets × two transports × two repeats; 48 cohorts / 4,608 frames. All frames passed the >12 FPS interval floor; none met the 28 FPS stretch. |
| Package and evidence | [Immutable image record](../experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/installed-image-001/README.md), [install receipt](../experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/ota-install-final-002/receipt.json), [physical report](../experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/final-physical-campaign-002/PHYSICAL-QUALIFICATION.md) |

The exact-image campaign reported pooled median interval 48.220 ms (20.74 FPS),
P95 53.998 ms, P99 54.037 ms and a worst interval of 55.169 ms (18.13 FPS
equivalent). Minimum free heap was 128,152 bytes and the largest free block
86,004 bytes. No malformed UART rows, invalid cohorts or telemetry-drop
increases occurred. Window and stream output hashes matched in all 24 paired
comparisons.

This qualifies firmware frame rendering, submission and transfer timing. LCD
GRAM contents, optical panel scanout, tearing, color correctness and
contact-to-photon latency were not measured. The first-frame OTA self-test did
pass during installation, unlike the older Stormglass and Saltglass records.
The app is an experimental development image, not a production release.

## Previous richer candidate-004 gallery (historical image)

Richer candidate 004 is an earlier exact-image checkpoint and is not the current installation. It has 114
scenes: 36 new fields/material textures, 72 preserved Claude
HQ scenes, and six dramatic derivatives. A separate PFX renderer provides
serial control of layered procedural fields. See the
[richer-effects guide](../experiments/physical-envelope-001/RICHER-EFFECTS-001.md)
for commands and scene ranges.

The repository-root Foundation application registers five kernel scenes and 27
population scenes (96 preset frames). Native and target builds pass; physical
qualification remains scene-specific. The current O3 image is the integrated
Foundation application, not the historical richer gallery. See
[Foundation findings](MISSION-FINDINGS.md) and
[physical evaluation](PHYSICAL-EVALUATION.md). The default PlatformIO
environment is not the resident-OTA application build.

| Gesture | Intended behavior |
|---|---|
| Left third tap | Previous effect, wrapping the complete lineup; enter manual selection |
| Right third tap | Next effect, wrapping the complete lineup; enter manual selection |
| Middle third hold, 650 ms | Toggle automatic scene changes |

Disabling automatic scene changes keeps the selected effect animating. Moving
more than 16 pixels cancels a gesture. Touch polling runs at most once per
rendered frame and no faster than 50 Hz. Coordinate calibration, reliable
gesture response and the isolated polling cost remain **PENDING** owner
hardware evaluation. See [touch implementation notes](../experiments/physical-envelope-001/research/RICHER-TOUCH-001.md).

## Qualification boundaries

Candidate 004 had passing O2/O3 target builds and a 114-scene native integration
check: 228 dispatch/reference comparisons, 684 tile comparisons, 42 motion
checks and 144 comparisons against preserved HQ renderers. These are host and
build results.

The six derivatives in candidate 004 each completed three 600-frame physical cohorts, totaling
10,800 samples. Ringed World met its inherited 16 fps deadline in all repeats;
the other five missed their inherited targets. Every derivative's tick-17 LCD
GRAM readback matched its host RGB565 reference byte for byte. Heap remained
stable at 145,776 bytes free, largest block 110,580 bytes, with integrity
checks passing. These results are bound to candidate 004 and the recorded
transport/configuration in the [physical report](../experiments/physical-envelope-001/evidence/richer-effects-004/PHYSICAL-RESULTS-001.md).

The other 108 scenes have historical evidence on earlier images; they have
not all been physically requalified on candidate 004. The 35/36 new-scene
30 fps result belongs to candidate 002. Pixel readbacks establish controller
memory content; optical cadence, tearing and animation appeal require their
own observations. A source merge accepts research and reproducibility; it
does not convert pending or failed measurements into physical acceptance.

## Current voxel campaign

The exact installed O3 image contains the original native voxel worlds, Tidelock,
Renaissance and Expedition. The final physical matrix exercised Voxelworld,
Tidelock, Renaissance and Expedition at all three presets, over window and
stream transport, with two repeated 96-frame cohorts per configuration. HUD was
off, FPS cap disabled, 16-row strips and dual-core compute enabled, and the
horizon remained automatic. It generated and submitted all 76,800 native pixels
per frame.

| Scene | Preset | Window median FPS | Stream median FPS | Window max interval | Stream max interval | 12 FPS floor |
|---|---:|---:|---:|---:|---:|---|
| Voxelworld | 0–2 | 21.28 / 20.00 / 22.22 | 21.28 / 20.00 / 22.22 | 47.062 / 50.064 / 45.140 ms | 47.088 / 50.089 / 45.124 ms | All 1,152 pass |
| Tidelock | 0–2 | 21.71 / 22.17 / 21.75 | 21.74 / 22.22 / 21.80 | 47.220 / 46.062 / 47.177 ms | 47.096 / 46.137 / 47.128 ms | All 1,152 pass |
| Renaissance | 0–2 | 18.52 / 20.83 / 20.00 | 18.52 / 20.83 / 20.00 | 55.169 / 48.150 / 51.128 ms | 54.114 / 48.220 / 50.094 ms | All 1,152 pass |
| Expedition | 0–2 | 19.23 / 19.23 / 18.87 | 19.23 / 19.23 / 18.87 | 52.089 / 52.180 / 54.132 ms | 52.186 / 52.132 / 54.128 ms | All 1,152 pass |

FPS values are reciprocal median intervals, not peak frame rates. Each scene/preset
row pools two repeats × 96 frames × two transport modes; the full matrix has
4,608 timed frames. No frame reached 28 FPS. All 24 paired transport runs had
matching seeds and identical final software frame/state hashes. The physical
report, analyzer, per-cohort CSV, raw capture data and UART record are retained
under [final physical campaign 002](../experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/final-physical-campaign-002/).

The app reports a 101,376-byte scene arena and two 16-row RGB565 strip buffers
totalling 20,480 bytes. Minimum free heap across samples was 128,152 bytes,
with an 86,004-byte minimum largest block. The renderer source provides live
horizon and parameter controls; this timing matrix used automatic horizon and
fixed parameters (0.5, 0.5). These tests do not imply visual or panel-scanout
acceptance of every registered scene.

Earlier corrected-trio, Saltglass and Stormglass O2 results remain valid for
their exact historical images and settings, but they do not qualify the current
O3 image. Their source and raw evidence remain linked in the voxel campaign
ledger and reports.

## Next useful physical work

1. Capture the current four-family O3 matrix with LCD GRAM readback where the
   screen-capture path is available; the existing UART run does not see panel
   memory or scanout.
2. Compare projection and simulation budgets in Renaissance and Expedition,
   which own the slowest cohorts, then test quality-preserving work reduction
   against the 20.74 FPS pooled baseline.
3. Run a longer thermal and power-cycle stability cohort on the exact current
   image after the optimization choice is frozen.
4. Expand physical timing to the remaining registered scenes before describing
   the whole Foundation lineup as qualified.
5. Keep Stormglass v2c–v2n prototypes outside the registered firmware until
   host cross-review and a matched target image provide useful evidence. v2g
   retains a visual HOLD; v2i–v2k have host replay and bounded compile evidence
   only; v2l–v2n now have host parity/work-count evidence and compile probes for
   PR #27's visibility/depth, exact scanline-stepper and column-scheduling
   techniques. None of those prototypes has a physical FPS result or a proven
   on-device speedup.

[Build and run](BUILD-AND-RUN.md) gives reproducible host, build and capture
commands. [Performance](PERFORMANCE.md) explains the measured transport limits
and source/image scope. Earlier richer candidate-004 measurements remain
historical and are not measurements of the currently installed voxel image.
