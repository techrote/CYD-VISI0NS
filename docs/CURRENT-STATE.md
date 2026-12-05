# Current recorded state

This is the canonical operational summary, refreshed 2026-12-05. Historical
handovers and evidence directories describe their own source/image
checkpoints. A repository merge or a new host build does not change the
firmware on a physical board.

## Mission CYD

The current installed image is the O2 voxel app with Stormglass Reach, corrected
Verdant Sink, Citadel Pass, and the Stormglass v2a/v2b derivatives. It was
installed through the resident updater at `0x190000` on COM28. The mission
CYD is ESP32-D0WD-V3 revision 3.1, MAC `b8:bb:11:82:b2:24`, with 4 MiB flash
and no initialized PSRAM. CPU is 240 MHz; ILI9341 writes are 40 MHz SPI.
Output is native 320×240 RGB565. COM16 and COM27 are other specimens and are
not part of this campaign.

| Identity | Value |
|---|---|
| Retained application | [Stormglass v2 registered O2 image](../experiments/voxel-worlds-003/evidence/stormglass-v2-registered-001/ota-app-only/firmware/firmware.bin) |
| Image length | 669,504 bytes |
| Image SHA-256 | `0d65a6a28662344d7052d944742bc15d22e73be358cf75c6ae69a24bf91ea132` |
| Source-tree digest | `0ce3c10c0b5e04fa670dfd4504b71fa00b45d4f6a7b8e73fd951768e31bd7a51` |
| Source commit | `1671aa12eabf3c48362a38bd02579a01575ad5e7` plus dirty changes |
| Running/selected slot | `0x190000`, VALID (`image_state=2`) |
| Last displayed scene | Stormglass v2a, preset 0, HUD off, native 320×240, stream transport; resident status verified after the owner’s reset, both captures and the final transport selection |
| Qualification | Window and stream paths: 36 cohorts / 3,456 samples. Every v2a/v2b preset passed the 12 FPS floor; worst interval 50,220 µs (19.91 FPS). |
| Package/evidence | [Retained app-only manifest](../experiments/voxel-worlds-003/evidence/stormglass-v2-registered-001/ota-app-only/manifest.json), [window physical report](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/stormglass-v2-install-001/physical-qualification-001/PHYSICAL-RESULTS-001.md), [transport A/B and raw evidence](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/PHYSICAL-TRANSPORT-AB-001.md), [reproducible A/B analyzer](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/analyze_transport_ab.py) |

Both physical captures verify the image on COM28 before and after 36 matched
cohorts; the separate post-campaign status also verifies stream selection.
COM16 and COM27 remain separate specimens and were not
touched. The app is an experimental development image, not a release build.
The owner reset the CYD after a suspected title-click hang; read-only status
and the completed capture show a responsive application, so the observed pause
was consistent with unlucky timing rather than a confirmed crash. The
startup `ota_self_test` event was not captured during installation and remains
an evidence gap; the running image reports ready and VALID.

The merged laboratory source additionally restores the original compositor's
wire-order submission type: optimized compositor tiles were already byte
swapped and must use `lgfx::swap565_t` to avoid a second conversion. The mask
path already used that type correctly. This source repair does not alter the
installed candidate-004 image, whose gallery uses `richer_main.cpp` rather than
the original lab's `main.cpp`. A mocked submission regression checks generated
compositor bytes against its scalar oracle; changed-lab physical readback
remains pending a separately identified image and campaign.

## Previous richer candidate-004 gallery (historical image)

Richer candidate 004, which preceded the current Saltglass install, has 114
scenes: 36 new fields/material textures, 72 preserved Claude
HQ scenes, and six dramatic derivatives. A separate PFX renderer provides
serial control of layered procedural fields. See the
[richer-effects guide](../experiments/physical-envelope-001/RICHER-EFFECTS-001.md)
for commands and scene ranges.

The Foundation instrument in the repository-root `src/`, `include/` and
CMake/PlatformIO projects registers 20 scenes and 60 presets. Native and
target-build checks pass; physical qualification is scene-specific. Its
current board image is the Stormglass v2 O2 app recorded above, not the
historical Saltglass checkpoint. The corrected trio remains a prior
exact-image qualification.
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

The installed O2 app registers the original trio plus Stormglass v2a (`Cobalt
Runnel`) and v2b (`Low Squall Run`). The corrected Verdant Sink route and its
three-scene measurements remain qualified for the earlier exact app image;
the current image has not repeated that trio matrix. The current exact-image
measurements cover both new Stormglass derivatives.

| Scene | Presets/cohorts | Frames | Median | p95 | Max | Worst observed | Minimum free heap / largest block |
|---|---:|---:|---:|---:|---:|---:|---:|
| Stormglass v2a — Cobalt Runnel | 3 × 3 | 864 | 46,082 µs | 48,173 µs | 49,034 µs | 20.39 FPS | 126,956 / 86,004 B |
| Stormglass v2b — Low Squall Run | 3 × 3 | 864 | 48,988 µs | 50,038 µs | 50,220 µs | 19.91 FPS | 126,964 / 86,004 B |

Each 1,728-sample transport run used full native frames with one fixed
simulation step and zero per-cohort telemetry drops, totaling 3,456 samples.
The tested floor was 12 FPS (maximum interval
83,333 µs); both derivatives passed at maximum scene parameters and horizon
row 32. Stream transfer matched each preset's final frame/state hash and
improved median/p95/max across all six scene/preset combinations. Average FPS
was 21.56→21.89 for v2a and 20.44→20.68 for v2b; peak samples were 22.73 FPS
(v2a) and 20.92 FPS (v2b) on stream. The setting is now selected on the CYD.
Both modes leave at least 33 ms of measured frame-interval headroom over the
12 FPS floor. Median presentation time remains about 34–35 ms, so LCD transfer
is still the largest single component. The captures provide software frame
hashes and UART timings, not LCD GRAM readback or multi-day endurance. See the
[window report](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/stormglass-v2-install-001/physical-qualification-001/PHYSICAL-RESULTS-001.md)
and [transport A/B report](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/PHYSICAL-TRANSPORT-AB-001.md).

The previous Saltglass physical matrices and depth comparisons remain valid
for their exact earlier images, but no longer describe the installed app.
Their hashes and limits are retained in the [Saltglass campaign report](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-saltglass-analysis-001/PHYSICAL-RESULTS-001.md)
and [depth comparison](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/README.md).

The installed experimental O2 image includes `horizon ROW|auto` and live
`params X Y`. `horizon` is available in all six physically exercised voxel
families; automatic/42/32 settings changed software frame hashes in all 33
tested scene/preset/parameter groups. Saltglass maps Y to camera eye height
27–39. In Voxel Worlds, Tidelock, Rift Causeway, Saltglass and the Canopy
routes, Y is scene-local (camera height on terrain scenes, density on Canopy).
Canopy preset 1 produced identical low/high Y frame hashes; Solar Flux Y is
flare lift, not camera height. This is software-frame evidence, not LCD GRAM
readback.

The 99-cohort framing matrix sampled Voxel Worlds, Tidelock, Rift Causeway,
Canopy, Saltglass and Solar Flux at automatic, row 42 and row 32 framing. It
recorded 9,504 frames with pooled median/p95/max 41.751/52.974/56.059 ms; all
met the 83.333 ms (12 FPS) floor. The comparison is exploratory, one cohort
per configuration, not repeated endurance qualification.

Saltglass draw depth is not live-adjustable. Three O2 images from the same
source fingerprint were physically measured at compile-time depths 48, 56
and 72, each with six 96-frame cohorts. Their medians were 37.010/37.001/37.000
ms, so fewer projection visits did not materially improve complete-frame
cadence. Keep depth 72 as the full-quality default. Depth 56 and 48 remain
optional variants; their evidence and host pixel-difference audition are in
the [physical framing campaign](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/README.md).

The exact installed artifact, corrected/failed capture evidence and current
optimization hypothesis are recorded in the [voxel day ledger](../experiments/voxel-worlds-003/evidence/voxel-day-20261204-001.md)
and [durable handover](../experiments/voxel-worlds-003/serial-ota-prototype/LUNA-HANDOVER.md).

## Next useful physical work

1. Collect an owner visual judgment of v2a versus v2b while each runs on the
   LCD; this physical performance campaign has no LCD GRAM readback.
2. Run longer heat/power-cycle stability on the selected Stormglass scene.
3. Profile scene generation against the roughly 35 ms median presentation
   component, then use measured timing headroom for optional detail without
   degrading the current full-quality defaults.
4. Requalify the corrected three-scene set on the new image if it is to remain
   a routine lineup; its existing results remain bound to the earlier image.
5. Preserve both v2 image provenance and the corrected trio package as
   recoverable checkpoints.

[Build and run](BUILD-AND-RUN.md) gives reproducible host, build and capture
commands. [Performance](PERFORMANCE.md) explains the measured transport limits
and source/image scope. Earlier richer candidate-004 measurements remain
historical and are not measurements of the currently installed voxel image.
