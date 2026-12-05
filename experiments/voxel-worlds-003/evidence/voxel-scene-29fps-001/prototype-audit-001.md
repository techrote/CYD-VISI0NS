# Voxel scene campaign document audit — 001 (refreshed)

**Initial audit:** 2026-12-04. **Status refresh:** 2026-12-04. This is a
read-only documentation audit, not scene qualification. For this refresh I
reread the current world index, Luna handover, campaign instructions, Saltglass
prototype and integration notes, package README/manifests, Skyreef and Abyssal
status pages, and the retained completed physical-results report and analyzer
output. I did not access COM28 or read/parse live capture output. I did not
change source, package or live campaign files.

The initial audit recorded several documentation discrepancies while the
physical integration was being reconciled. The table below preserves that
trail and marks what the current static documents now say.

## Finding ledger

| Earlier finding | Refresh status | Current evidence |
|---|---|---|
| The campaign had an obsolete three-scene example and package path. | **RESOLVED** | The current command uses `out/voxel-saltglass-001/ota-app-only` and requests only `saltglass`. The campaign README explicitly says Skyreef and Abyssal must wait for integration into a new target package. |
| The root index and Saltglass prototype page described Saltglass as unregistered or grouped with unintegrated prototypes. | **RESOLVED** | The current world index, handover and Saltglass prototype README all say Saltglass is integrated/installed and physically measured, while Skyreef and Abyssal remain native-only. The prototype page links to the current campaign evidence and records the smoke miss. |
| Saltglass route-wrap docs and test hook had the 112-versus-160 sample and an overly loose pixel assertion. | **RESOLVED IN CURRENT EVIDENCE** | The current native evidence checks Q8 position 32760→160, route delta 24, the neighboring-step pixel bound, serial/four-thread parity and the 11,520 visit cap. The earlier review remains a useful historical record of the defect; it is not the current test result. |
| Package README/manifest status appeared to conflict with the installed-image report, and installed provenance needed reconciliation. | **RESOLVED IN PACKAGE/HANDOVER DOCS** | Current docs distinguish the nested app-only package (`INSTALLED_RUNNING_VALID`, physical qualification `HOLD_PHYSICAL_QUALIFICATION`) from the full-system package (`NOT_INSTALLED`, `HOLD_BUILD_EVIDENCE_ONLY`). The repo-local app-only manifest and the root index/handover agree on app SHA-256 `ffb3af56f7e594b4643d53b69488b45b03b1e3b43104cd4d36dca3abca7e9110` and source-tree SHA-256 `463d618337ee76dae45b0cf6e92d451705076c8563bbebf2bc2d3e7d6e73eb1d`. This audit checked the documentary identity fields; it did not reread live device output or re-hash the installed flash. |
| The integration milestone said the package README/manifest still claimed “not installed.” | **RESOLVED; HISTORICAL CONTEXT RETAINED** | The milestone now explicitly identifies that conflict as point-in-time, says package status has since been reconciled, and links the current app-only package record. Its earlier observation remains useful history; current status is `INSTALLED_RUNNING_VALID` with `HOLD_PHYSICAL_QUALIFICATION`. |

## Current evidence and open qualification gaps

- **Performance target:** the active stretch goal is strictly over 28 FPS in
every measured frame interval, represented by an integer limit of **≤35,714
µs**. The 20 FPS project floor remains separate. Host timing and software frame
hashes do not qualify physical FPS.
- **Saltglass smoke:** the one completed corrected physical cohort is preset 0
at `(0.5, 0.5)`, `window` transport, 16-row strips, parallel+compute, 240 MHz
CPU and 40 MHz LCD. All **96/96** intervals exceeded 35,714 µs; median/p95/max
were **38,032.5/38,099/38,132 µs**. This is a measured miss, not a qualification
pass.
- **Repeated matrix (complete):** the retained physical report and deterministic
analysis confirm 180 cohorts and 17,280 measured samples across 30 configurations
with six cohorts each. Every sample missed the strict >28 FPS gate: overall
median/p95/maximum were **37,014/38,081/38,192 µs**. No sample exceeded the
separate 50,000 µs (20 FPS) floor. `stream` reduced the median to 37,000 µs
versus 38,022 µs for `window`, but all stream samples still missed >28 FPS.
All configurations retained complete-frame transfers and the maximum telemetry
drop delta was zero. The completed analysis supersedes the older “matrix is
running” wording still present in the root index and handover; those status
sentences are now stale documentation and should be reconciled.
- **Startup qualification event:** `startup_self_test_records` is empty in the
recorded post-install status. The one-shot `ota_self_test` event was **not
captured**. This remains an evidence gap, not a reported self-test failure.
- **Display evidence:** the board does not expose LCD GRAM readback. UART frame
hashes are software-generated hashes and do not prove panel pixels. There is
no documented physical visual-acceptance observation for the Saltglass smoke
cohort.
- **Scene coverage:** Saltglass is the only one of the three current prototypes
registered in the installed image. Skyreef and Abyssal remain unintegrated and
have no target build/install or physical timing in the reviewed records.
Abyssal's wrap-adjacent silhouette comparison also remains open in its native
prototype review.
- **Saltglass README and capture invocation:** the current prototype page
correctly describes Saltglass as integrated and physically measured, and the
campaign sample command points to the current package and scene ID. No stale
status or package path was found in those two documents during this refresh.

## Completed physical matrix and later camera/depth follow-up

The original Saltglass 180-cohort campaign remains as reported above and is
bound to its earlier app/source hashes. Its incomplete first-run recovery and
telemetry-counter corrections are preserved in that report. A later
source-matched camera/depth campaign is documented separately in the
[physical framing report](physical-framing-ab-001/README.md).

That follow-up physically compared max-depth 48, 56 and 72 images, with six
96-frame cohorts each, then exercised horizon auto/42/32 across Voxel Worlds,
Tidelock, Rift Causeway, Canopy, Saltglass and Solar Flux. The camera sweep
contains 99 cohorts / 9,504 complete frames; median/p95/max are 41.751/52.974/
56.059 ms, and every frame met the requested 12 FPS floor. All 33 tested
scene/preset/parameter groups produced distinct end-frame hashes for the
three horizon settings. The depth comparison's three interval medians are
37.010/37.001/37.000 ms for depth48/56/72: fewer projection visits did not
produce a meaningful complete-frame speedup. Full-quality depth72 remains
the default; shorter variants are optional.

No LCD GRAM readback exists, and the matrix used one cohort per camera setting;
it is not an optical-motion review or repeated endurance qualification. Three
new unregistered host scenes were developed and cross-reviewed in the
[12 FPS candidate pack](../../scene-candidates-12fps-001/README.md). Their
12 FPS goals remain unqualified until target integration and physical runs.

## Source links

- [Campaign instructions and current Saltglass command](README.md)
- [Completed Saltglass physical results](physical-saltglass-analysis-001/PHYSICAL-RESULTS-001.md)
- [Deterministic analysis summary](physical-saltglass-analysis-001/analysis.json)
- [Later depth/horizon physical framing report](physical-framing-ab-001/README.md), [depth analysis](physical-framing-ab-001/depth-comparison-001/PHYSICAL-RESULTS-001.md), and [99-cohort camera matrix](physical-framing-ab-001/scene-camera-matrix-001/analysis/PHYSICAL-RESULTS-001.md)
- [Three new native voxel scene candidates](../../scene-candidates-12fps-001/README.md); unregistered and target FPS unqualified
- [Integration and corrected smoke milestone](integration-progress-001.md)
- [Current world index](../../README.md)
- [Current Luna handover](../../serial-ota-prototype/LUNA-HANDOVER.md)
- [Current Saltglass prototype and native qualification](../../prototype-saltglass-dunes-001/README.md)
- [Current Saltglass native summary](../../prototype-saltglass-dunes-001/evidence/route-wrap-fix-001/current/measurement-summary.md)
- [Current Saltglass native raw run](../../prototype-saltglass-dunes-001/evidence/route-wrap-fix-001/current/native-run.txt)
- [Historical route-wrap review 002](../../prototype-skyreef-performance-001/cross-review/saltglass-route-wrap-review-002.md)
- [Integrated Saltglass optimization review](../../prototype-skyreef-performance-001/cross-review/saltglass-integrated-optimization-review-001.md)
- [Skyreef status](../../prototype-skyreef-performance-001/README.md)
- [Abyssal Archive status](../../prototype-abyssal-archive/README.md)
- [Saltglass O2 app-only candidate README](candidate-saltglass-o2/README.md) and [emitted manifest](candidate-saltglass-o2/manifest.json)
- The uninstalled full-system package is local build output under ignored `out/voxel-saltglass-001/`; its HOLD disposition is retained in the package/campaign notes.
- [Registered scene implementation](../../../../src/population/population.cpp) and [scene indices](../../../../include/visions/population/common.h)





