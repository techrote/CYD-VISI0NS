# Radiance exact hotpath: final ABBA fixed-N1 analysis

Compact recovery, 23 December 2026: this supplied final report and the two
package manifests are available here. The raw captures, aggregate, chart,
cohort CSV and native oracle files named below remain on Main. The stated
replay PASS is the historical donor result; this reconciliation did not rerun it.

Status: **PASS_CLOSED_RUN_REPLAY**; ABBA complete: **True**.
Observed phases: A1, B1, B2, A2. Closed data: **51 cohorts / 4,896 measured frames**.

## Phase coverage

- **A1:** matrix, stellar-once, stellar-repeat (complete)
- **B1:** matrix, stellar-once, stellar-repeat (complete)
- **B2:** matrix, stellar-repeat (complete)
- **A2:** matrix, stellar-once, stellar-repeat (complete)

A phase is complete after its three-repeat Stellar run and nine-case matrix have both closed.

## Quality and timing

- All nine matrix endpoints match across A1/B1/B2/A2 and the native reference by whole-frame RGB565 FNV64 and state hashes: **PASS**, 0 mismatching case keys.
- Separate host-side exact comparison passed 2,016 RGB565/state pairs (9 family/presets x 2 seeds x serial/parallel x 56 checkpoints; init, 48 individual updates with 6 varied parameter/horizon contexts, batch counts 1..4, horizons 32/144/default). This supplements the board's nine final-state endpoints; it is not a substitute for the physical timing captures.
- **12-FPS target:** 4,404/4,896 observed sample intervals exceeded 83,333 µs (89.95%). Observed maximum: 93,081 µs; worst slack: -9,748 µs.
- **10-FPS hard lower bound:** 0/4,896 observed sample intervals exceeded 100,000 µs (0.00%). Observed maximum: 93,081 µs, 6,919 µs below that period.
- The miss counts and maxima describe these recorded windows only; they do not guarantee every future frame.
- Phase timing values are firmware intervals for 30 warmups and 96 samples at fixed N1. They are not optical refresh or LCD cadence.

Pooled across all captured modes, the profile split is:

| Profile phases | Samples | 12-FPS misses | Maximum interval | 10-FPS misses | Margin to 100,000 µs |
|---|---:|---:|---:|---:|---:|
| Baseline (A1 + A2) | 2,496 | 2,494 (99.92%) | 93,081 µs | 0 | 6,919 µs |
| Combined (B1 + B2) | 2,400 | 1,910 (79.58%) | 89,154 µs | 0 | 10,846 µs |


## Matrix paired p50

The case table and chart below use only `mode=matrix` cohorts: one cohort per case and phase in this run. They are separate from the aggregate JSON's `phase_timing_comparisons`, which combines modes for a case.

| Phase | Median of nine case p50 values |
|---|---:|
| A1 | 89,005 µs |
| B1 | 84,008 µs |
| B2 | 84,006 µs |
| A2 | 89,002 µs |

| Case | A1 baseline | B1 combined | B2 combined | A2 baseline | B1 time saved | B2 time saved | A2 minus A1 |
|---|---:|---:|---:|---:|---:|---:|---:|
| Expeditions p0 | 89,974 | 85,070 | 85,070 | 89,971 | 4,904 | 4,904 | -3 µs |
| Expeditions p1 | 91,078 | 87,066 | 87,066 | 91,078 | 4,012 | 4,012 | +0 µs |
| Expeditions p2 | 90,008 | 86,002 | 86,000 | 90,008 | 4,006 | 4,008 | +0 µs |
| Nebula p0 | 86,003 | 81,081 | 81,059 | 86,001 | 4,922 | 4,944 | -2 µs |
| Nebula p1 | 89,005 | 84,008 | 84,006 | 89,002 | 4,997 | 4,999 | -3 µs |
| Nebula p2 | 91,999 | 88,999 | 88,993 | 91,998 | 3,000 | 3,006 | -1 µs |
| Polar p0 | 87,085 | 83,078 | 83,078 | 87,085 | 4,007 | 4,007 | +0 µs |
| Polar p1 | 88,001 | 84,000 | 84,000 | 88,001 | 4,001 | 4,001 | +0 µs |
| Polar p2 | 84,975 | 80,000 | 80,000 | 84,975 | 4,975 | 4,975 | +0 µs |

Across the nine matrix cases, B1 saved 3,000 to 4,997 µs per interval versus A1; B2 saved 3,006 to 4,999 µs. Returning to baseline in A2 changed p50 by -3 to 0 µs from A1.

## Stellar Estuary representative phases

| Phase | Interval p50 / p95 / max (µs) | Sim p50 | Raster p50 | Present p50 | Prepare p50 |
|---|---:|---:|---:|---:|---:|
| A1 | 92,007 / 93,036 / 93,081 | 58,545 | 9,414 | 32,365 | 2,678 |
| B1 | 88,993 / 89,088 / 89,138 | 54,786 | 9,429 | 32,379 | 2,611 |
| A2 | 92,002 / 92,719 / 93,071 | 58,551 | 9,421 | 32,369 | 2,678 |

## Resource, source, and recommendations

- The candidate uses 256 more scene-arena bytes than baseline (99,584 vs 99,328). Observed minimum sample heap-free bytes by phase: A1 126,404; B1 126,396; B2 126,396; A2 126,404.
- Minimum largest free block stayed at 86,004 bytes in the captures. No memory guard, stack, input-drop, or telemetry-drop failure was recorded.
- Source `0b630a1f5b3614f489b61b36ed2f841cf809f811` (tree `9b46c1921c5095f39b24d4eac64d9616be8eb378627faf84434e07327aafc185`) is preserved at `refs/heads/lab/radiance-exact-hotpath-20261208-001`; the remote ref was verified against the build capsule. Combined app SHA256 `2203c13334caeb5328282ed577c32ba798d5d1550c914b6d849f0e00f121e27d` (986,816 bytes); baseline SHA256 `0a872f7e9834570918f663c272db0e4345fa6d390e96758b81a15217faea6f06` (986,112 bytes).
- The combined O3 app uses `cyd-serial-ota-pr-scenes-radexact-combined` plus `VISIONS_RADIANCE_EXACT_HOTPATH=1` and `VISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP=1`; baseline uses the paired app-only environment without those opt-ins. Combined package is 704 bytes larger. Linked `.iram0.text` is unchanged at 61,387 bytes; `.dram0.data` and `.dram0.bss` are also unchanged at 17,604 / 25,272 bytes. `.flash.text` grows by 212 bytes and `.flash.rodata` by 480 bytes. The package is within the 1,572,864-byte OTA slot. Target object probe used xtensa-esp32-elf-g++.exe (crosstool-NG esp-2021r2-patch5) 8.4.0.
- Exact source change: prepare rays are cached once per horizontal cache column, visible depth is classified once then reused per covered pixel, and the opt-in reconstruction map precomputes pixel x/y coordinates. Integer thresholds, clamping and interpolation rounding remain exact; the extra working state is the two 64-entry int16 ray arrays, with the reconstruction row map in read-only data.
- Keep the exact hotpath opt-in and retain its paired baseline package for rollback. The combined build is a strong exact-performance candidate: all nine images/states match, B1/B2 matrix p50s improve over A1, and A2 returns to within a few microseconds of A1. The 12-FPS target is still missed in most observed samples, so further exact optimization is needed to meet that target across scenes.
- The 10-FPS lower bound had no misses in the 4,896 measured intervals, with a 6,919 µs worst-case observed margin. This supports the bound for these workloads and windows only.

## Limits

- Device samples are firmware interval measurements, not measured LCD scanout, optical cadence, perceived FPS, or touch-to-photon latency.
- Target frame evidence is the firmware's full-window RGB565 FNV64 plus state hash. Native oracle RGB565LE files also have SHA256, but no target raw pixel buffer was exported; this is not a byte-for-byte host copy of target framebuffer memory.
- The native executable has unrelated optional scene catalog lanes disabled; Radiance kernel flags, native image oracles, source identity, and target package identity are pinned separately.
- These ABBA runs used one board and bounded captures. Unobserved environmental states or every-time behavior are not implied. No capture artifacts were changed by this analysis.

## Files

- `aggregate-current.json`: detailed offline replay, per-cohort p50/p95/p99/max, deadlines, phase timings, memory, and hash comparisons.
- `cohort-summary.csv`: one row per closed cohort, with timing and resource statistics.
- `paired-intervals.png` / `.svg`: matrix p50 by A1/B1/B2/A2 with 12-FPS and 10-FPS thresholds.
- Earlier immutable reports are retained in `snapshots/` with script, package, native-oracle, run-log, and capture-time host-input hashes.
