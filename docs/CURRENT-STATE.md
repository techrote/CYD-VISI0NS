# Current recorded state

This is the canonical operational summary, refreshed 2026-12-08. Historical
handovers and evidence directories describe their own source/image
checkpoints. A repository merge or a new host build does not change the
firmware on a physical board.

The owner now accepts a **10 FPS hard floor**, with **12 FPS or higher** as
the optimization target where plausible, preserving the accepted visuals.
Reports retain both 100,000 us and 83,333 us deadlines and observed maxima.

## New mission board — 8 December 2026

**Current runtime, 21:44 UTC:** Radiance ABBA has closed 51 cohorts / 4,896
measured frames with passing capture/native endpoint/freeze gates. Exact A6
App0 restoration then passed first-frame and VALID. Both WANDER helper002
attempts are closed host failures with safe `b` rollback and no gameplay input:
run001 console encoding, run002 diagnostic bytes/text mismatch after LAB_READY.
Corrected helper003 then passed bounded forward/reverse/stop, frame progression,
ordinary saves and verified `b` return, with10 persisted no-TX windows and all
final audit/freeze/package gates passing. NVS now contains those normal game
saves; do not rerun fresh-save assumptions or erase them. Source244/A6 is selected/running App0
VALID; Aurora Fjords was restored animated, HUD off, with normal optimized
runtime settings in [the latest audition receipt](../experiments/voxel-worlds-003/evidence/fresh-cyd-intake-2026-12-08-001/audition-after-functional-smoke-003/receipt.json).
COM28 is closed; no physical session is active.

COM28 now contains **MAC `b4:a6:4a:7a:fd:a8`**, a separately identified
classic ESP32-D0WD-V3 rev3.1 with4MiB flash. Owner-authorized bootstrap and a
normal resident update pass: exact source244194f/appa6bd72…d380da, retained
first-frame self-test, and now a second normal commit to **selected/running
0x10000 VALID** to protect the baseline. Animated Aurora Fjords was restored
and the owner accepted its image and animation.
The old MAC and December5 measurements below belong to the previous specimen.
[New-board intake and source/backup/install evidence](../experiments/voxel-worlds-003/evidence/fresh-cyd-intake-2026-12-08-001/README.md)
is authoritative for onboarding. The separate
[new-board baseline report](../experiments/voxel-worlds-003/evidence/new-board-baseline-20261208-001/analysis-capture-002/report.md)
records288 timed frames and three exact native endpoints: P50 complete
intervals52.998/62.998/91.999 ms for Coral Labyrinth/Manta Drift/Stellar Estuary.
The first two meet12FPS in96/96 intervals each; Stellar meets0/96. None meets
20/24/28/30FPS. These are fixed N1 measurements on this image/board, not a
cross-board speed comparison or optical cadence measurement.

The active epic also supports CYD-WANDER and CYD-WANDERER as remote agents
iterate. [WANDERER motion002](../experiments/voxel-worlds-003/research/cyd-wanderer-intake-20261208-001/smoke-capture-001/analysis-physical-run-002/report.md)
passes short ordinary-travel/serial-steering checks on its independent8a5cab/
dirtytree3b753333/appb3d1c615 image. Mean software completion rates are
20.41/24.16/21.72Hz(Rift/forest/ocean), maxima49.849/42.258/47.076ms across299
reported intervals. Held-turn signs, release-to-hold and reverse toggles pass.
All3 cadence bounds persist; independent raw replay covers7 stored no-TX
windows, while the live audit counts11 with4 missing saved bounds. Physical
touch, optical cadence and broader routes remain untested. Run001 stays a
host-audit failure. The normal resident return restores exactA6 App0 with
first-frame PASS.

[WANDER's two pending-image trials](../experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/PHYSICAL-RESULTS-001.md)
pass first-frame LAB_READY and both serial-b and explicit100msRTS rollback to
A6 App0 VALID. The foreign app never becomes VALID. Actual on-device4096-byte
table SHAe119a55a and App0 embedded digest66a2d272 match their pinned expectations;
this remains separate from a host ROM readback. No owner buttons were needed.
The [bounded software-control smoke](../experiments/voxel-worlds-003/research/cyd-wander-labbridge-20261208-001/functional-smoke-003/physical-run-003/session.json)
also passes. Menu/journal/atlas inputs were sent, but current UI screen is not
exposed in status. Broader gameplay, physical touch and optical timing remain
separate tests.

Before the new A1 install, source244194f/appa6bd72…d380da was selected/running
App0 VALID, animated Aurora Fjords P0/palette2, window16/compute1/parallel1,
prepare1/batch1/cap30,HUDoff/damageoff,params(.5,.5),horizonauto,advancing.
[Pre-comparison receipt](../experiments/voxel-worlds-003/evidence/fresh-cyd-intake-2026-12-08-001/audition-after-wander-trials-001/receipt.json).
The [closed Radiance ABBA report](../experiments/voxel-worlds-003/evidence/radiance-exact-physical-20261208-001/analysis/abba-fixed-n1-001/final-report.md)
records 51 cohorts / 4,896 measured fixed-N1 frames with every final software/
native image-state pair and independent raw/input replay passing. All nine
matrix cases improve about 3–5 ms; A2 returns to A1 within a few microseconds.
Stellar p50 is 92.007 -> 88.993 -> 92.002 ms. Combined2400 samples have no
10 FPS misses, maximum89.154 ms;1910 exceed the12 FPS target period. Baseline
2496 samples have no10 FPS misses, maximum93.081 ms. Frozen source0b630a1/
tree9b46c192 is remotely preserved, with exact baseline/combined packages.
These are bounded software intervals, not optical cadence or every-route
guarantees. The [qualified return receipt](../experiments/voxel-worlds-003/evidence/radiance-exact-physical-20261208-001/installer-return-001/receipts/a6-return-001/receipt.json)
restores source244/A6 App0; the later WANDER failed attempts also return to it.
Automatic ROM entry remains unqualified; use resident updates.

## Historical image and reboot pause — 2026-12-05

Physical testing is closed for the computer reboot. COM28 is released. The mission CYD/MAC `b8:bb:11:82:b2:24` runs clean source `244194ff7912dbb7edfe845def887e81677a584f`, input tree `ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`, app SHA256 `a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da`. The 986,112 B app is selected/running VALID at0x10000, with retained first-frame PASS. Linked program/static RAM985753/42876 B; slot headroom586752 B. CPU 240/LCD 40 MHz, native 320×240, noPSRAM, appO3/dependenciesO2. Native64/64 and target builds pass; all 209 inputs and all8 linked overrides are audited. [Exact integration](../experiments/voxel-worlds-003/evidence/pr-scenes-batch-integration001/README.md).

The installed source 244 image passes **32 ABBA cohorts / 3,072 measured frames** across eight baseline-selected representatives. Equal N4 complete-interval P50 falls **47.87–65.30%**. All modes retain the same 504-step native final image/state endpoint. This is a same-image fixed-work comparison; the new all 72 ordinary playback is deferred.

[Comparison evidence](../experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/PHYSICAL-RESULTS-001.md) includes raw UART and prelaunch/post-run source snapshots; smoke adds192 samples. All 34 final software/native pairs match.

The historical source 7d baseline is fully closed:144 cohorts/13824 samples/all 144 final pairs PASS. FixedN1 preset averages10.812–21.740 FPS; ordinary accumulator averages3.764–12.469 FPS, with12262 measured dropped steps. These are separate workloads, not equal-work A/B. [Canonical baseline/atlases](../experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/report-baseline001/report-002/REPORT.md).

Final liveness control leaves Aurora Fjords (`atlas-celestial` P0/palette2), batch1/prepare1/compute1/parallel1, window16, cap30, benchsteps1, HUDoff/damageoff, params(.5,.5), horizonauto, pausedfalse; its App step advances. This is a control observation, not a new FPS result. Runtime choices are volatile; power-on defaults remain Amber003 worker with batchoff. [Final status](../experiments/voxel-worlds-003/evidence/pr-scenes-batch-integration001/selected-runtime-001/results.json).

The [reboot checkpoint](../experiments/voxel-worlds-003/evidence/reboot-checkpoint-2026-12-05-001/README.md) indexes all recent work and negatives. Resume only when the owner requests it, starting with non-reset source/tree/VALID identity; no BOOT/RESET is needed for resident application updates. Finite async display and Lumen Marsh remain unflashed. Optical cadence, broader controls/routes, physical touch and endurance remain separate.

## Previous allocation-probe image — repeated admission PASS

Clean source `3c8744f8eab50fea86a4654105c34ef2fd539aea`, full tree `5360b3680b078a676d659f088a297d78ed2b74b7b37c3dd013fed15dca714e52`, app SHA256 `7bd22c2c8891721c1080e01f7f727580acaa457929cee38e1715d72b6601e51e`, BIN 847,040 B/program 846,677 B/static 42,956 B. [Resident install](../experiments/voxel-worlds-003/evidence/async-admission-integration-001/install-candidate-001/receipt.json) captured first-frame PASS and selected/running `0x10000` VALID. Full quartet preflight matches mission MAC/source/tree and normal readiness.

The [final phase report](../experiments/voxel-worlds-003/evidence/async-admission-results001/report-003/REPORT.md) retains closed1→3→10 runs: all 14 jobs/42 contexts/126 phase rows pass strict raw/progression/public-scalar/frame 0 audits. Every active snapshot has 39,648 B free/largest 14,324 B; every restored/one-second-settled snapshot has 126,996/largest 86,004 B. The first200 B pre-entry gap is unassigned. Observed released→active allocation change87,672 B includes allocator charges; nominal requests/type sizes total87,608 B. Owner/producer remaining-stack minima3,836/7,416 B. Sync/RX/input/telemetry losses 0. Regional historical minimum 33,816 B is not a simultaneous peak. Prepared cache is not displayed; no new FPS, restored-pixel or RTOS-reclamation proof is claimed.

[Selected runtime](../experiments/voxel-worlds-003/evidence/async-admission-integration-001/selected-runtime-001/results.json) confirms animation resumed: worker p0/palette 1, compute1/parallel1, batch1/prepare1, window 16/cap 30/HUDoff/damageoff, params(.5,.5)/horizonauto, pausedfalse and advancingstep146. COM28closed. Next is finite displayed overlap after its own reviewed integration/build/install/resource gates. The D37 timing/installation records below are historical checkpoints.

## Previous Amber003 comparison — timing qualified

The mission CYD now runs clean source
`d37ada07f373afb637caaf85b8f28df4fee2aa23`, firmware tree
`501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48`,
app SHA-256 `1abe1bbb7624fb444f15a450f81ab1736612aa851fed24d5bbfb34816bdd735b`.
BIN 803,856 B, linked flash803,493 B, static RAM 42,876 B. The dedicated
`cyd-serial-ota-amber003` lane retains native 320×240, CPU 240/LCD 40 MHz,
rows 16, the 101,376 B arena and 20,480 B strips. It adds three gated exact
Amber cache/math/worker aliases for 42 selections; normal/LMN lanes remain32/39.

The [retained installation](../experiments/voxel-worlds-003/evidence/amber003-physical-001/install-candidate-001/receipt.json)
passes first-frame self-test and selected/running `0x190000` VALID. The
[four-record preflight](../experiments/voxel-worlds-003/evidence/amber003-physical-001/postinstall-preflight-001/results.json)
confirms worker capability/compute, seed0x414d4252, App step 2789,
heap 127,276 B/largest 86,004 B and actual scene-object allocation308 B.
Both final shared native runs pass 16/16; independent overlay and rig reviews
pass. Status/finish bounds are 1,472/3,292 bytes against 1,535/3,401 limits.
Eight fresh fixed native keys retain compute 0/1 and cross-alias exact equality.

The [fixed24 and trace24 rig](../experiments/voxel-worlds-003/evidence/amber003-physical-001/README.md)
separates equal N1/4 work from ordinary cap 0/30 scheduling. Both captures are
terminal and strict/native-valid:48 cohorts/4,608 measured presents, all final
pairs exact. Fixed math improves complete medians5.37–5.38%, worker20.14–21.26%;
cache-only is slightly slower. Ordinary cap-0 averages are 18.371 reference,
18.217 cache,19.366 math and 23.080 worker. All measured ordinary drops/clamps
are zero. All 4,608 intervals pass 12 FPS; none 24/28. The
[combined report](../experiments/voxel-worlds-003/evidence/amber003-physical-001/PHYSICAL-RESULTS-001.md)
retains both generated reports, raw data, exact software oracles and limits.
All D37 CI workflows pass. Current audition is worker p0/palette 1, batch 1/
prepare 1, window 16, cap 30, HUD off after those profiles. The same-image
[follow-up](../experiments/voxel-worlds-003/evidence/amber003-followup-001/README.md) also completed 48 cohorts / 4,608 intervals across presets 0/1/2 and N1/N4, with strict replay and all 48 final native pairs exact. Source/image are unchanged. Cache→math with compute off improves complete medians 5.38–5.58%; same-worker compute 0→1 improves 15.46–16.69%. Both repeats improve P50/P95/P99/maximum in all twelve comparisons. Worker averages 22.87–23.00 FPS, with observed peaks 23.35–23.69 FPS. All follow-up intervals pass 12 FPS; none reaches 28 FPS. COM28 is closed.

The [latest non-reset status](../experiments/voxel-worlds-003/evidence/amber003-physical-001/selected-runtime-002/results.json) at 09:27:59 UTC confirms worker p0, App step 54,266, unchanged 127,276 B free heap/86,004 B largest block, zero input/telemetry losses, and the same normal VALID slot. This is an endpoint/liveness check; intervening fixed-work cohorts prevent deriving an uninterrupted playback rate from earlier status steps.

Initial plus follow-up evidence contains 96 cohorts / 9,216 timed intervals and 96 exact cohort-final native pairs. This is not a native check of every displayed frame. Broader control extremes/routes, owner motion, optical cadence and endurance remain separate. The older
batching/DMA images below remain independent immutable checkpoints.

## Admission build checkpoint — subsequently installed above

The [admission integration](../experiments/voxel-worlds-003/evidence/async-admission-integration-001/README.md) is clean source 3c8744f8, tree 5360b368 (full values in its report), app SHA256 `7bd22c2c8891721c1080e01f7f727580acaa457929cee38e1715d72b6601e51e`. Full dedicated target/post-freeze native 16/16 pass. BIN 847,040 B/static 42,956 B. All168 input bytes match HEAD; methods/compiler hash/ELF-map provenance pass. Model67 restores/11faults and nine offline installer guards pass. It completes an opt-in copied job then restores frame 0; no prepared image is displayed or FPS claimed. That build checkpoint preceded the installation and 14-cycle campaign recorded above; retain its build/provenance scope separately.

## Completed update-batching timing qualification — 2026-12-05

The previous qualified batching image was clean source
`6802b11316588576eb86d6a4c81a35572256b740`, firmware tree
`141fe681bd9f6e523c5728072998ceb5fb9de5349d63db30d355851fdf41145b`,
application SHA-256
`ee50fd49109900ae4a37311a1b57811aaf4f702e4519f55538edd73f2ed5845d`.
The BIN is 791,568 B, linked flash 791,197 B and static RAM 42,876 B. It retains
240 MHz CPU / 40 MHz LCD, native 320×240, 16-row strips and the 101,376 B arena.
[Resident installation](../experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/install-candidate-001/receipt.json)
captured first-frame self-test PASS and selected/running `0x10000` VALID.
[Exact app package](../experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/installed-image-001/ota-app-only/manifest.json)
and [strict rig](../experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/README.md)
are retained. The fixed-work hardware campaign completed 48 cohorts / 4,608
frames; raw all-command/cohort/mode and final native audits pass. For four
supplied steps per present, complete median intervals are Lantern
58.449→40.001 ms (31.56% lower), Amber 116.989→54.985 ms (53.00% lower), and
interleaved Breakwater 69.739→42.786 ms (38.65% lower). Single-step medians
change by at most 1 µs. The ordinary-playback trace matrix also completed: 24 cohorts / 2,304
intervals, dynamic final native audits PASS. Cap-0 average FPS improves
18.74→25.00 / 8.55→18.22 / 14.25→23.40 for L/M/N. Amber loses 192 dropped
steps and 1,631,297 µs clamped time per 96-present control cohort; Breakwater
loses 20 dropped steps; all batched cohorts record zero drop/clamp. This is
firmware cadence and final software-state evidence, not optical qualification.
The 12 fresh final-step references pass native
compute 0/1 parity and carry the full matching firmware tree marker.

`batch 0/1` defaults off, `benchsteps 1…4` defaults one, and `trace` records the
ordinary accumulator/cap/clamp/drop path using existing sample storage. Host
models and actual-shared regressions pass; their software scope is separate
from the physical campaign. Both captures are terminal. The last non-reset
status confirms an advancing interleaved Breakwater p0, palette 2, window,
batch 1/prepare 1, cap 30, HUD off; COM28 is closed. All 3,456 batched timed
intervals pass 12 FPS across both profiles; none of the 6,912 total samples
meets 28 FPS. Two later read-only status receipts, about16 minutes apart,
advance App steps 29,922→87,873 with unchanged heap/block/stack and no increase
in cumulative drop/clamp counters. This is sparse liveness evidence, not a
frame-rate or uninterrupted-endurance measurement. See the
[completed report](../experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/PHYSICAL-RESULTS-001.md).
Remaining owner visual/endurance checks are separate.
The completed DMA comparison below belongs to the previous image and is
preserved independently.

## Completed DMA-preparation comparison — 2026-12-05

The preceding mission image ran the default-off live `prepare 0/1` comparison
image in the same resident-OTA l/m/n lane. The complete target build and fresh
native evaluator passed. All 21 scene/preset references retain the earlier
frame/state output and compute/alias parity. The same-image ABBA campaign and
its [results record](../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/PERFORMANCE-RESULTS-001.md)
are separate from the completed baseline below.

| Installed identity | Value |
|---|---|
| Source commit, clean | `49c83777af2ee73328212418652139e9bf46d509` |
| Source-tree SHA-256 | `ada9e83001b8318247756673571e0166b9e292f9daa20021c9c70983f5028b86` |
| Application SHA-256 | `a367498ae8ff9e16342eb119681a10369a0ab78a28bfe078b70d154e6fb08bde` |
| Application bytes / slot | 778,800 / 1,572,864 |
| Linked static RAM / linked program flash | 42,820 / 778,429 bytes |
| Running / selected slot | `0x190000`, VALID; first-frame self-test PASS |
| Exact package / installation | [App-only package](../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/installed-image-001/ota-app-only/manifest.json), [retained-session receipt](../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/install-candidate-001/receipt.json) |

The same-image ABBA matrix completed 24 cohorts / 2,304 frames. All raw/mode/
order/final native audits pass. Preparation reduces complete medians by
2.053–3.058 ms (3.60–7.27%) across all six scene/transport groups, with P95 and
maxima improving too. All intervals pass 12 FPS; none reaches 28 FPS. Minimum
sampled free heap/largest block: 127,552/86,004 B. The separate
[normal-playback smoke](../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/playback-smoke-002/results.json)
passes all nine scene/preset transitions and final advancement (steps 57→209).
It records 336 dropped steps and 2,266,897 µs clamped time over the run; this is
liveness evidence, not a smoothness/FPS pass. No input/telemetry drops occur.
The failed first smoke is preserved: Windows rejected a receipt write;
post-failure identity/VALID status passed and the atomic-write fix was tested.

Selected continuing runtime: interleaved Breakwater, preset 0, palette 2,
stream, `prepare 1`, cap 30, HUD/damage off, both workers on, automatic horizon.
The sole COM28 connection was closed after the recorded advancing status.

CPU/LCD, native dimensions, scene arena and two 16-row strips remain as below.
The new mode prepares a free peer's wire byte order while the preceding DMA
transfer is pending. It adds no pixel buffer. The source also corrects serial
Breakwater's capability metadata: that variant does not dispatch update work;
interleaved and grouped-four variants do. Output is unchanged.

## Completed Stormglass l/m/n baseline — 2026-12-05

COM28 was updated through the resident serial loader to the explicit
`cyd-serial-ota-stormglass-lmn` lane. Its 39-scene roster includes seven gated
scene/kernel selections; ordinary builds retain the previous 32-scene roster.
Application sources use O3; framework/libraries use O2. CPU/LCD remain 240 MHz /
40 MHz, native 320×240, with two 16-row strips and a 101,376-byte scene arena.

| Installed identity | Value |
|---|---|
| Source commit, clean | `9d3ce64d9933048e745a4977de1d61693929fc56` |
| Source-tree SHA-256 | `5411fd31f6cf15d69abb43a873d3582860169853402e55e70c5b992665f32c45` |
| Application SHA-256 | `86e07ef403fbd50ff064aaab3f3f4f505afc3040d5f81cd68b05303d9576dc72` |
| Application bytes / slot | 777,472 / 1,572,864 |
| Running / selected slot | `0x10000`, VALID; first-frame self-test PASS |
| Exact package / installation | [App-only package](../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/installed-image-001/ota-app-only/manifest.json), [retained-session receipt](../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/install-candidate-001/receipt.json) |

The primary-scene matrix completed 36 cohorts / 3,456 frames, all within the
12 FPS floor. Pooled P95/P99/worst intervals: 58.050/58.842/59.119 ms; none met
28 FPS. All nine preset groups matched across transports/repeats, and all 36
final frame/state pairs matched exact 126-step native oracles. Minimum free
heap/largest block: 128,128/86,004 B. The exact-output kernel matrix also passed:
24 cohorts / 2,304 frames, all final software hashes matching native oracles.
Breakwater interleaved update is 9.088 ms versus serial 18.737 ms, with complete
frame medians 45.786 versus 55.115 ms. Lantern bounded/direct update medians
are 5.802/8.069 ms with the worker; visibility-only is no improvement. See
[the l/m/n campaign](../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/README.md).
See [the physical report](../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/PHYSICAL-RESULTS-001.md)
for scene-specific timing and scope. DMA preparation is absent from this
preserved baseline image. Earlier image-specific results below
remain historical evidence; they do not characterize this new image.

## Previous four-family mission image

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

## Previous four-family voxel campaign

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
5. Keep Stormglass v2c–v2k prototypes outside the registered firmware until
   host cross-review and a matched target image provide useful evidence. v2g
   retains a visual HOLD; v2i–v2k have host replay and bounded compile evidence
   only. v2l–v2n now have the gated application and physical evidence at the top
   of this document. Next compare the exact-output DMA, Amber and update-batch
   candidates, followed by longer endurance and full interactive timing.

[Build and run](BUILD-AND-RUN.md) gives reproducible host, build and capture
commands. [Performance](PERFORMANCE.md) explains the measured transport limits
and source/image scope. Earlier richer candidate-004 measurements remain
historical and are not measurements of the currently installed voxel image.
