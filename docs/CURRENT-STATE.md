# Current recorded state

This is the canonical operational summary for the repository completion on
2026-12-03. Historical handovers and evidence directories describe their own
source/image checkpoints. A repository merge or a new host build does not
change the firmware on a physical board.

## Mission CYD

The last recorded installed image is **richer-effects candidate 004, O3**.
The [flash log](../experiments/physical-envelope-001/evidence/richer-effects-004/flash-o3-001.log)
records a MAC-checked application-only write at `0x10000` on COM28. The device
is ESP32-D0WD-V3 revision 3.1, MAC `b8:bb:11:82:b2:24`, with 4 MiB flash and
no initialized PSRAM. CPU is 240 MHz; ILI9341 writes are 40 MHz SPI. Output is
native 320×240 RGB565. Other connected specimens have independent missions.

| Identity | Value |
|---|---|
| Retained application | [`firmware-o3.bin`](../experiments/physical-envelope-001/evidence/richer-effects-004/firmware-o3.bin) |
| Image length | 601,472 bytes |
| Image SHA-256 | `5925309058dff7abb1dda5fc644e9803363117658bcb81f647667b0acb3e5294` |
| Source-input digest | `316dd213799ae38c2cdaf3f0ed42c23e2e75393dd9e38b9220cc55e05f293b90` |
| Source archive and build receipts | [Candidate 004 package](../experiments/physical-envelope-001/evidence/richer-effects-004/README.md) |
| Last recorded end state | Automatic full gallery, 12 seconds per scene |

This records the last completed capture, rather than a fresh observation of
the screen or a guarantee that the USB device remains connected.

The merged laboratory source additionally restores the original compositor's
wire-order submission type: optimized compositor tiles were already byte
swapped and must use `lgfx::swap565_t` to avoid a second conversion. The mask
path already used that type correctly. This source repair does not alter the
installed candidate-004 image, whose gallery uses `richer_main.cpp` rather than
the original lab's `main.cpp`. A mocked submission regression checks generated
compositor bytes against its scalar oracle; changed-lab physical readback
remains pending a separately identified image and campaign.

## Installed gallery and controls

The image has 114 scenes: 36 new fields/material textures, 72 preserved Claude
HQ scenes, and six dramatic derivatives. A separate PFX renderer provides
serial control of layered procedural fields. See the
[richer-effects guide](../experiments/physical-envelope-001/RICHER-EFFECTS-001.md)
for commands and scene ranges.

The independent Foundation instrument is also present in the repository-root
`src/`, `include/` and CMake/PlatformIO projects. Its 18 engines and 54 presets
have native, target-build and desktop-evaluator evidence, but its physical
CYD qualification remains pending. It is not the last recorded COM28 image.
See [Foundation findings](MISSION-FINDINGS.md) and
[physical evaluation](PHYSICAL-EVALUATION.md). Building the root default
PlatformIO environment therefore produces a different application from the
currently installed richer gallery.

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

Candidate 004 has passing O2/O3 target builds and a 114-scene native integration
check: 228 dispatch/reference comparisons, 684 tile comparisons, 42 motion
checks and 144 comparisons against preserved HQ renderers. These are host and
build results.

The six derivatives each completed three 600-frame physical cohorts, totaling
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

## Next useful physical work

1. Owner check of the three touch zones, including manual-to-auto transitions.
2. Current-image 114-scene timing/readback screen, followed by longer cohorts
   for deadline misses and transition or motion concerns.
3. Profile Lensing Crown's repeat variation and optimize the five derivative
   target misses. Preserve the current visuals and identify approximations.
4. Matched touch-enabled/disabled overhead and sustained gallery qualification.

[Build and run](BUILD-AND-RUN.md) gives reproducible host, build and capture
commands. [Performance](PERFORMANCE.md) explains the measured transport limits
and source/image scope. No reflash is required to collect more candidate-004
measurements while that exact image is still running.
