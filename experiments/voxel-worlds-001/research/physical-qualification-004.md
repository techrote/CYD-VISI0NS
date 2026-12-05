# Candidate 004 physical qualification

**Capture disposition: PASS. Visual acceptance of the new Tidelock scenes is pending.**

## Installed image and board

| Item | Value |
|---|---|
| Board | CYD ESP32-2432S028R, COM28 |
| Verified MAC | `b8:bb:11:82:b2:24` |
| Source commit | `fc94a4bf5f509d559140cfeb0292db1b50d0bd2b` |
| App image | 543,440 bytes, SHA-256 `af1cab167a2faf3abeb3e1fbe6d6e0829e07a89233f3d65346ec5f70df5836c3` |
| Install | App only at `0x10000`; esptool write hash and read-back verify passed |
| Full flash backup | 4,194,304 bytes, SHA-256 `c51fff20e139e7bbcb169e8395421105a85b5ebf5b2d756694d70a6f67f0ba32` |
| CPU / LCD clock | 240 MHz / 40 MHz |
| Electrical changes | None; no eFuse, bootloader or partition-table writes |

The backup is private, outside the repository at the ignored local path
`out/voxel-worlds-004-install/full-flash-private.bin`. Its hash is recorded
here so the install receipt can be audited without publishing prior flash
contents. COM16 and COM27 were not accessed.

## Capture method

Both cohorts ran from the installed app with six windows each and 96 samples
per window. All 12 windows and both analysis receipts passed. No window was
incomplete. Each window generated and submitted 7,372,800 pixels (320×240×96)
with a full-screen submission fraction of 1.0.

| Cohort | Display path | Projection comparison |
|---|---|---|
| Tidelock, presets 0–2 | 16 rows, parallel spans | Main-core compute vs dual-core worker |
| Existing voxelworld, presets 0–2 | 8 rows, serial spans | Main-core compute vs dual-core worker |

These are separate configured plans, not a direct display-strip comparison.
Reproduction commands and every raw window are retained in
`../evidence/camera-route-004/physical-*`. Recreate the summaries with:

```powershell
python tools/analyse_capture.py experiments/voxel-worlds-001/evidence/camera-route-004/physical-tidelock-001
python tools/analyse_capture.py experiments/voxel-worlds-001/evidence/camera-route-004/physical-voxelworld-001
```

## Results

`FPS` is the firmware's reported present rate for the sampled window.
Microsecond percentiles are exported separately; phases overlap and should
not be summed as if they were sequential.

### Tidelock: 16-row strips with parallel spans

| Preset | Projection | Reported FPS | Simulation p95 (ms) | Present p95 (ms) | Interval p95 (ms) |
|---:|---|---:|---:|---:|---:|
| 0 | Main core | 15.60 | 28.98 | 34.32 | 65.04 |
| 0 | Dual core | 19.92 | 14.88 | 34.32 | 51.04 |
| 1 | Main core | 16.49 | 25.85 | 34.33 | 62.03 |
| 1 | Dual core | 20.62 | 13.28 | 34.32 | 49.10 |
| 2 | Main core | 15.42 | 30.30 | 34.37 | 66.06 |
| 2 | Dual core | 19.81 | 15.44 | 34.37 | 51.11 |

Dual-core projection cuts the simulation p95 by about 46–49% across the three
presets. It improves the reported rate to about 20 FPS, but does not meet
24 FPS. Full-screen present p95 remains about 34.3 ms, and the measured frame
interval remains about 49–51 ms on the dual-core path.

### Existing voxelworld: 8-row strips with serial spans

| Preset | Projection | Reported FPS | Simulation p95 (ms) | Present p95 (ms) | Interval p95 (ms) |
|---:|---|---:|---:|---:|---:|
| 0 | Main core | 17.55 | 16.87 | 39.18 | 57.11 |
| 0 | Dual core | 20.00 | 9.64 | 39.18 | 50.11 |
| 1 | Main core | 14.71 | 32.57 | 34.42 | 68.05 |
| 1 | Dual core | 18.87 | 17.10 | 34.37 | 53.04 |
| 2 | Main core | 18.05 | 19.95 | 34.29 | 56.12 |
| 2 | Dual core | 21.41 | 11.07 | 34.25 | 47.10 |

The dual-core path reduces simulation p95 by about 43–48%, but the most
expensive preset remains below 19 FPS. Preset 2 reaches the best reported rate
in this cohort at 21.41 FPS.

## Memory and interpretation

| Cohort | Minimum free heap | Minimum largest block | Maximum loop stack high-water | Maximum worker stack high-water |
|---|---:|---:|---:|---:|
| Tidelock | 129,756 bytes | 86,004 bytes | 4,124 bytes | 3,516 bytes |
| Existing voxelworld | 129,744 bytes | 86,004 bytes | 4,124 bytes | 3,484 bytes |

The small heap difference between cohorts is stable across all windows; no
allocation failure appeared. The CPU busy percentages are tick-sampled task
attribution, not cycle-exact usage. DMA ownership, rendering and present
intervals overlap. Software present completion and accepted pixel counts do
not prove physical panel scanout or color correctness.

## Follow-up

Keep the candidate installed while developing and then measure lower-cost
world geometry. Prioritize the exact projection optimizations listed in
[`projection-optimizer-review.md`](projection-optimizer-review.md):
material-specific elevation elision, exact elevation recurrence and simpler
reciprocal correction. Preserve the current quality path and report any
reduced-quality variants separately. Then audition Tidelock's three routes on
the LCD and record owner visual acceptance before changing the PR disposition.
