# Shader effects: first physical campaign

**Image:** O3 SHA-256 `28ff17597718c9ac78e65131a267cb833b7e272e56ef35d18a023bad5c5b524a`  
**Embedded source digest:** `82df11d9753926accbb6796075e69ea8e7a1080e552bea4e008ec82488705b0e`  
**Board:** COM28, mission ESP32-D0WD-V3, MAC `b8:bb:11:82:b2:24`  
**Settings:** 240 MHz CPU, 40 MHz ILI9341 write, native 320×240 RGB565, O3.

The guarded install checked the expected MAC, wrote only the application image
at `0x10000`, and passed esptool write verification. Runtime STATUS returned the
embedded digest, 18-scene scene bound, and 321,396 bytes free heap. No other
specimen port was used.

## New shader results

Each scene completed three cohorts of 120 displayed frames at fixed controls:
augment, strength 220, hue 0, phase 64, speed 1. Heap integrity passed in all
cohorts. Results are the p95 completed-frame-service reciprocal, not an FPS
percentile.

| Scene | Kernel p95 | Frame p95 | Rate implied by frame p95 | 24 fps goal |
|---|---:|---:|---:|---|
| Silk Flow | 86.831 ms | 91.695 ms | 10.90 fps | Miss |
| Braided Currents | 74.599 ms | 79.473 ms | 12.58 fps | Miss |
| Pool Caustics | 34.980 ms | 39.845 ms | 25.09 fps | Pass |
| Turbulent Marble | 36.257 ms | 41.141 ms | 24.30 fps | Pass |
| Liquid Crystal | 65.616 ms | 70.727 ms | 14.13 fps | Miss |
| Thin-Film Moiré | 102.146 ms | 107.126 ms | 9.33 fps | Miss |

All cohorts held free heap at 321,396 bytes and largest DMA-capable internal
block at 110,580 bytes. This is a very repeatable baseline, but four effects
are substantially below target. Exact-output optimization work is in progress;
quality-reducing approaches remain separate and optional.

## Combined-image comparison

The other 12 scenes also completed three 120-frame cohorts on this 18-scene
image. Their rates stayed within the previous O3 baseline ranges: eleven met
30 fps, while Radial Sequence remained at 24.46 fps. Detailed results are in
[`physical-qualification-20261203T001148Z/REPORT.md`](physical-qualification-20261203T001148Z/REPORT.md).

New shader raw evidence and validated analysis are in
[`physical-qualification-20261203T001443Z/`](physical-qualification-20261203T001443Z/).
Both reports retain `serial-rx.bin`, `events.jsonl`, `benchmarks.csv`,
`receipt.json`, and `analysis.json`. The script restores the live automatic
tour after each successful capture.

The six host previews are collated at
[`shader-textures-contact-sheet.png`](../../optical-illusion-lab/shader-textures/previews/shader-textures-contact-sheet.png).
They are native 320×240 host renders with documentation labels outside the
image tiles, not LCD photographs. The physical tour is currently running with
hue offset 48 for visual review.

## Qualification boundary and next work

The firmware/image install, identity, host equivalence, target builds, and
fixed-control timing cohorts are verified. LCD appearance review and sustained
endurance remain open. None of the six shader effects meets 30 fps at the
current settings; four miss 24 fps. The current findings justify exact-output
kernel optimization first, followed by one matched physical comparison build.
