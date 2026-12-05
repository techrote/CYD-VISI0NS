# Saltglass integration and physical progress — interim milestone

> This is the initial-install checkpoint, retained for the build and smoke
> details below. Its O2 app/source hash and “matrix running” status are
> historical. The current installed image and later camera/depth results are
> recorded in the final addendum and [physical framing campaign](physical-framing-ab-001/README.md).

**Recorded:** 2026-12-04. The full physical matrix is still running. This note
records only the completed native suite, O2 build/package, post-install status,
and the corrected one-cohort smoke capture. No data from the live
`physical-saltglass-full-001` output was read or used here. The CYD was not
opened during this documentation pass.

## Registered scene and native qualification

Saltglass is integrated as scene ID **`saltglass`**, index symbol
`SaltglassDunesVoxelIndex`, with its implementation in
[`saltglass_dunes_voxel.cpp`](../../../../src/population/saltglass_dunes_voxel.cpp)
and header. Registration and metadata are in
[`population.cpp`](../../../../src/population/population.cpp); the enum and
factory declaration are in
[`common.h`](../../../../include/visions/population/common.h). The scene uses
the existing 101,376-byte voxel arena.

The Windows native CTest run at 19:57 passed **22/22** tests. The log includes
`PASS saltglass presets=3 arena_budget=101376` in app qualification. This is
host/native evidence; it does not establish target timing. See
[`LastTest.log`](../../../../build-voxel-worlds/Testing/Temporary/LastTest.log).

## O2 target build and package identity

The `cyd-serial-ota-experimental` O2 image is 622,736 bytes, or about **39.6%**
of a 1,572,864-byte OTA slot. The app SHA-256 is
`ffb3af56f7e594b4643d53b69488b45b03b1e3b43104cd4d36dca3abca7e9110`; its
full source-tree SHA-256 is
`463d618337ee76dae45b0cf6e92d451705076c8563bbebf2bc2d3e7d6e73eb1d` at dirty
commit `1671aa12eabf3c48362a38bd02579a01575ad5e7`. The built `.bin` hash
matches the nested app-only package manifest. Package evidence is in the
archived app-only [`manifest.json`](candidate-saltglass-o2/manifest.json) and
the full [`package manifest`](candidate-saltglass-o2/full-system-manifest.json).

Xtensa `size` on the matching build ELF reported text **460,633 B**, data
**161,988 B**, BSS **24,673 B**, total **647,294 B**. These are ELF section
totals, not runtime free SRAM. In the physical smoke status, PSRAM was 0,
Saltglass arena use was 101,376 B, free heap was 126,036 B, and the largest
free block was 86,004 B. Binary and ELF outputs are under
`.pio/build/cyd-serial-ota-experimental/`.

## Installation evidence and one missing event

The post-install status identifies the mission board as MAC
`b8:bb:11:82:b2:24` on COM28 and reports the candidate source-tree fingerprint.
The running and selected OTA offsets are both **0x190000** (slot size
1,572,864 B); `image_state=2`, `state_result=0`, and
`qualification_reject=false` indicate the selected image is valid. The prior
preflight record is also retained. See the archived
[`postinstall-status.json`](candidate-saltglass-o2/installation-evidence/postinstall-status.json),
[`preflight.json`](candidate-saltglass-o2/installation-evidence/preflight.json),
and [`postinstall-uart.jsonl`](candidate-saltglass-o2/installation-evidence/postinstall-uart.jsonl).

The post-install status has empty `startup_records` and
`startup_self_test_records` arrays. Therefore the one-shot OTA startup/self-test
event was **not captured**. Ready status and a valid slot do not substitute for
that event; preserve this gap in qualification records and capture it on a
future permitted read-only status check.

At the time this interim note was first drafted, the package README and
manifest still labeled the nested image `HOLD_BUILD_EVIDENCE_ONLY` and “not
installed.” That package-status conflict has since been reconciled: the
[repo-local app-only candidate record](candidate-saltglass-o2/README.md) now
records it as installed/running/VALID while retaining
`HOLD_PHYSICAL_QUALIFICATION` for the missed FPS gate, running matrix and
uncaptured startup self-test. The exact emitted manifest and app binary are
preserved beside that README. The full-system sibling remains uninstalled and
on build-evidence hold. The package hashes were verified unchanged.

## Failed model command and corrected smoke cohort

The first retained physical capture is a **failed command capture**, not a
timing result: the harness attempted `model default` for Saltglass, and the
firmware returned `numerical model unavailable for selected scene`. The
failure is preserved verbatim in
[`physical-saltglass-001/results.json`](physical-saltglass-001/results.json)
and the serial record remains at
[`uart.jsonl`](physical-saltglass-001/uart.jsonl). The corrected harness path
omits that invalid model-selection command.

The corrected one-cohort smoke ran 96 measured frames after 30 warm-up frames,
Saltglass preset 0, parameters `(0.5, 0.5)`, parallel compute enabled, 16-row
strips, `window` transport, 240 MHz CPU and 40 MHz LCD. All **96/96** frame
intervals exceeded the per-sample limit of 35,714 µs: median **38,032.5 µs**,
p95 **38,099 µs**, maximum **38,132 µs** (about 26.3 FPS at the median). This
is a physical UART timing capture, not panel GRAM readback or visual acceptance.

Median component counters were simulation **2,073 µs**, raster **4,079 µs**,
present **34,155 µs**, and transfer ownership **33,775 µs**. Free heap and
largest block stayed at **126,036 B** and **86,004 B** throughout this cohort.
These counters overlap and should not be summed as independent frame costs.
The corrected evidence is in
[`summary.json`](physical-saltglass-smoke-001/summary.json),
[`results.json`](physical-saltglass-smoke-001/results.json), and
[`uart.jsonl`](physical-saltglass-smoke-001/uart.jsonl).

## Initial checkpoint disposition (historical)

This smoke cohort confirms correct scene selection, board identity, package
fingerprint, resource reporting and serial benchmark operation. It **fails**
the >28 FPS per-sample gate. At the time of this initial checkpoint the broader
matrix was still in progress. Its results, this image's later replacement and
the current draw-depth outcome are recorded in the addendum below.

## Late-day camera/depth campaign addendum — 2026-12-04

After the Saltglass depth72/56/48 source variants were target-built and
packaged, each was installed through the resident updater on mission COM28
(MAC `b8:bb:11:82:b2:24`). The final selected image was restored to Saltglass
max-depth72 at `0x010000`, VALID (`image_state=2`): app SHA-256
`bd241542e986a061536fc5541a446bdfeb090b0f6ff38f8967ca34423039987c`, source
tree `ecb014ae275ebe0176319b0b60b49b5ff912b29eabf603a41d056f028416d23f`.
The last run restored Solar Flux preset0, automatic horizon, HUD off and
normal 30 FPS app settings. COM16/27 were untouched.

The matched Saltglass depth comparison contains six 96-frame cohorts (576
samples) per depth at the same route, y=1, horizon, stream16 pipeline and
parallel+compute settings. Full-frame medians at depths 48/56/72 were
37.010/37.001/37.000 ms; depth48 and depth56 reduce the maximum projection
visit bound by 33.3% and 22.2%, respectively, without a meaningful complete
frame-rate gain. Keep depth72 as the quality default; the alternatives remain
optional.

A 99-cohort/9,504-frame camera sweep covered Voxel Worlds, Tidelock, Rift
Causeway, Canopy, Saltglass and Solar Flux. Pooled median/p95/max were
41.751/52.974/56.059 ms, with every sample below the 83.333 ms 12 FPS limit.
The auto/42/32 horizon settings produced distinct software frame hashes in all
33 tested scene/preset/parameter groups. `param_y` is scene-specific; the
comparison is timing+hash evidence, not LCD GRAM readback or repeated
endurance qualification. Full raw UART, manifests and analyzers are linked in
the [physical framing report](physical-framing-ab-001/README.md).

Three additional unregistered native scene candidates were built and
cross-reviewed: [Stormglass Reach](../../scene-candidates-12fps-001/reef/README.md),
[Verdant Sink](../../scene-candidates-12fps-001/jungle/README.md), and
[Citadel Pass](../../scene-candidates-12fps-001/citadel/README.md). Their host
work bounds and visual evidence do not establish ESP32 performance. Each
requires isolated firmware integration and physical 12 FPS qualification.
