# PFX campaign review 006 — specialized blend and transport sweep

Date: 2026-12-03  
Status: physical campaign extension complete; longer candidate endurance remains open.

## Purpose and hardware

This review adds the specialized O3 blend candidate and transport sweep to the
PFX parameter-control campaign. The mission CYD was positively identified on
COM28 by MAC `b8:bb:11:82:b2:24`; COM16 and COM27 were left alone. The candidate
was written to the application partition at `0x10000` only after the guarded
flasher matched that MAC. The exact image and write are recorded in
[`flash-physical-ab-003.log`](../retro-pfx-special-blend-001/flash-physical-ab-003.log).

| Item | Value |
| --- | --- |
| Firmware | O3 specialized blend |
| Image SHA-256 | `52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e` |
| Embedded source digest | `ff769721be5a7bd2e5c350f3f1cccd66e38586874116269ab1afd4cae7dcf2d8` |
| Processor | ESP32-D0WD-V3, 2 cores, 240 MHz |
| Display | ILI9341, native 320×240 RGB565, 40 MHz write clock |
| State after capture | `live_pfx`, sign-gated 3×1 tuple |

## Physical measurements

The blend sweep measured each of the four blend operators five times for 120
frames at stream16/PIPE1. The transport sweep measured eight transfer/PIPE
combinations, each five times for 120 frames, with the sign-gated 3×1 tuple.
The tuple was phase 0, speed 4, hue 128, scale Q8 512, layers 3, detail 1.
Intervals include completed frame service and cooperative yield; they are not
optical panel scanout. Each displayed p95 is the maximum of the five cohort
p95 values.

| Blend | Baseline p95 (ms) | Specialized O3 p95 (ms) | Reduction | Candidate rate |
| --- | ---: | ---: | ---: | ---: |
| Average-sum | 66.234 | 56.538 | 14.64% | 17.69 fps |
| Product | 59.473 | 58.806 | 1.12% | 17.01 fps |
| Absolute difference | 64.291 | 55.898 | 13.05% | 17.89 fps |
| Sign-gated | 59.473 | 54.618 | 8.16% | 18.31 fps |

All four modes pass 16 fps at this workload. This 3×1 workload does not reach
24 fps. Product mode gains little from this dispatch specialization; the other
three modes show larger reductions.

| Transfer / rows / PIPE | Candidate p95 (ms) | Candidate rate | Baseline p95 (ms) | Reduction |
| --- | ---: | ---: | ---: | ---: |
| stream / 16 / 1 | 54.618 | 18.31 fps | 59.473 | 8.16% |
| direct / 16 / 1 | 54.660 | 18.29 fps | 59.594 | 8.28% |
| stream / 8 / 1 | 54.673 | 18.29 fps | 59.526 | 8.15% |
| stream / 4 / 1 | 54.783 | 18.25 fps | 59.634 | 8.13% |
| direct / 4 / 1 | 54.954 | 18.20 fps | 60.151 | 8.64% |
| stream / 4 / 0 | 55.334 | 18.07 fps | 60.156 | 8.02% |
| stream / 16 / 0 | 56.698 | 17.64 fps | 61.529 | 7.85% |
| legacy / 4 / 0 | 66.504 | 15.04 fps | 72.346 | 8.08% |

The best streamed settings are tightly grouped: stream16/PIPE1 is the fastest,
but stream8/PIPE1 and stream4/PIPE1 are within 0.34 ms. Smaller streamed tiles
do not provide a useful speed gain here. PIPE1 improves stream16 by about 2.08
ms relative to PIPE0 in the candidate run. Legacy4/PIPE0 is substantially
slower and misses 16 fps. For this rendering tuple, retain stream16/PIPE1 as
the default and avoid claiming a general tile-size optimum from this one case.

## Output, memory and evidence checks

The 3×1 blend sweep and all eight transport runs produced stable repeated
frame hashes matching their same-tuple retained O3 baseline. The validator
checks the firmware/source hashes, full serial RX hashes, receipt counts,
parameters, heap-integrity flags, snapshot JSON/PNG/RGB565 hashes, before/after
GRAM equality, and byte-for-byte comparison against each matched baseline
capture. All 12 candidate settings have paired native LCD-controller GRAM
readbacks; these are panel-memory captures, not camera photographs.

Candidate heap after the timed workload was 236,236 B free with a 110,580 B
largest block; heap-integrity checks passed in every record. This is a sampled
post-run value, not continuous per-frame heap instrumentation. Neither the
CPU frequency nor LCD clock was raised. The full tables and per-run hashes are
in [`PHYSICAL-AB-003-004-REPORT.md`](../retro-pfx-special-blend-001/PHYSICAL-AB-003-004-REPORT.md).

The reproducible evidence validator is
[`validate_pfx_special_blend_campaign.py`](../../tools/validate_pfx_special_blend_campaign.py).
It completed successfully against all nine candidate capture directories.
Raw serial files, receipts, CSV summaries, LCD GRAM dumps, PNG conversions,
and the PowerShell transport matrix driver are preserved under
[`retro-pfx-special-blend-001`](../retro-pfx-special-blend-001/).

## Cumulative record and next work

Adding these nine completed candidate cohorts to the previously reviewed PFX
records through qualification 108 yields 106 completed benchmark directories,
235 configuration instances, 1,371 repeated measurement records, and 164,520
raw timing samples. This count excludes separate live-status checks and known
incomplete host attempts.

The image remains installed and `live_pfx` after this campaign. Next useful
work is a longer stability soak and recovery check on the specialized image,
followed by comparison of the promising transport settings at a second PFX
workload. A separate MAC-guarded flash is required before any further image
comparison.
