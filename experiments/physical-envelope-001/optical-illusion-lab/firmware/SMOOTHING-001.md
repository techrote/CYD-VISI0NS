# Shader smoothing and frame-time follow-up 001

**State:** O3 installed and physically compared on mission CYD COM28; 18-scene
tour and matched shader cohorts complete. The board is back in smooth quality,
two-core automatic-tour mode.

## Finding

The six added shaders had stable but low displayed rates in the single-core
O3 image. At fixed controls, p50 and p95 frame times were nearly identical,
which points to sustained per-frame work rather than sporadic stalls.

| Scene | Frame p95 (ms) | Conservative rate (fps) |
|---|---:|---:|
| Silk Flow | 91.695 | 10.90 |
| Braided Currents | 79.473 | 12.58 |
| Pool Caustics | 39.845 | 25.09 |
| Turbulent Marble | 41.141 | 24.30 |
| Liquid Crystal | 70.727 | 14.13 |
| Thin-Film Moiré | 107.126 | 9.33 |

The auto tour also advanced four phase units only every 125 ms. That produces
eight visible phase updates per second at the same average speed as 32 one-unit
steps per second, so animations can look jerky even when frame timing itself is
consistent.

## Changes in candidate

- Auto-tour phase now advances at 32 evenly spaced steps per second. The
  existing 256/512 phase periods and 8/16-second scene cycles are preserved.
- A core-0 worker renders the lower 8 rows while the Arduino loop on core1
  renders the upper 8 rows of each 16-row tile. The two internal DMA tiles and
  40 MHz LCD transfer remain unchanged. `SET,CORES,1|2` allows a matched A/B.
- `SET,QUALITY,reference|smooth|fast` selects render quality externally;
  there are no on-screen diagnostics or UI.
  - `reference` retains the original quarter-wave implementations.
  - `smooth` uses a 256-entry signed-sine lookup for Silk Flow, Braided
    Currents, Liquid Crystal, and Thin-Film Moiré. It returns identical RGB565
    pixels for the same fixed phase.
  - `fast` opts into separate approximations for Flow, Caustics, and Thin-Film
    Moiré. Liquid Crystal remains on its exact-output fast-lookup path.
- All three paths render at native 320×240 RGB565. There is no scaling,
  overlay, audio, network code, overclock, or display-controller change.

The dual-core source review found no DMA buffer ownership race or obvious
notification deadlock. It did flag one blocking join per tile (15 per frame)
as a possible source of worker imbalance stalls. Aggregate kernel and DMA
times are already captured; per-half/join instrumentation remains a follow-up
if physical A/B shows an irregular tail.

## Checks and provenance

- Row-split host comparison: 51,840 cases, including all three quality modes
  for the six shader scenes and all three motion modes.
- Flow full-sine path: eight native-size RGB565 frames per effect match the
  independent Python oracle byte-for-byte. Agent host timing measured 0.460×
  Silk and 0.471× Braid compute time versus quarter-wave code on Windows Clang
  O3; these are host ratios, not ESP32 predictions.
- Fast Flow presets: 20 full-frame cases pass the independent oracle. Fast
  Caustics pass 16 oracle cases per effect plus 240 stitched-strip cases.
- Candidate O2/O3 firmware builds passed with `-Wall -Wextra -Werror`.
- Build source digest: `58ab9978c1bd96f0cacd3279283bf86a78d3b1aeffd654ca9cfd1d2be0d405c8`.
- O3 image SHA-256: `14cfb858dda9e1054123c0254e598feaca4a1a5be2f0067563653500542e76e9`.
- O2 image SHA-256: `bc644fc782858a21fbdb9bce8a91597497b61cd87f0806a8101d674bfc2c812a`.
- O3 image size: 398,128 B; PlatformIO flash: 397,769 B; static RAM: 24,480 B.
- Installed O3 image SHA-256:
  `14cfb858dda9e1054123c0254e598feaca4a1a5be2f0067563653500542e76e9`.

Evidence and repeatable code checks:

- Build manifest and logs: `evidence/optical-illusion-lab-001/`.
- Prior physical shader timing cohorts:
  `evidence/optical-illusion-lab-001/physical-qualification-20261203T001443Z/`.
- Native Flow quality previews:
  `shader-textures/flow/optimization/quality-candidates/previews/`.
- Native Caustics quality previews:
  `shader-textures/caustics/optimization-approx-001/previews/`.
- Native Thin-Film alternatives:
  `shader-textures/optics/experiments/exact-optimization-001/build/approx/previews/`.

## Physical comparison results

The guard-checked install matched mission MAC `b8:bb:11:82:b2:24`; only the
application partition at `0x10000` was written. Esptool verified the image
hash. Runtime STATUS confirmed the embedded source digest, smooth quality,
dual-core rendering and intact DMA-capable heap. All tests used the normal
240 MHz ESP32 clock, 40 MHz LCD write clock, and native 320×240 RGB565 output.

Each row below summarizes three repeats of 120 displayed frames per scene.
Rates are reciprocal bounds from p95 complete-frame service time, not an FPS
percentile. The full 18-scene smooth/two-core tour held at or above 30.29 fps
for 17 scenes; Thin-Film Moiré was the only lower result at 26.01 fps. Heap
integrity passed in all 54 scene cohorts, with free heap 316,536 bytes and the
largest DMA block 110,580 bytes throughout.

| Shader | Smooth, 2 cores (fps) | Smooth, 1 core (fps) | Reference, 2 cores (fps) |
|---|---:|---:|---:|
| Silk Flow | 30.39 | 18.19 | 20.41 |
| Braided Currents | 30.48 | 19.20 | 23.35 |
| Pool Caustics | 30.29 | 24.54 | 30.29 |
| Turbulent Marble | 30.59 | 24.10 | 30.59 |
| Liquid Crystal | 30.52 | 19.90 | 26.02 |
| Thin-Film Moiré | 26.01 | 14.08 | 17.51 |

The exact-output full sine lookup is a performance optimization on Flow and
Optics, not a visual compromise: fixed-phase RGB565 frames match the oracle.
Two-core rendering is important for these workloads. The separate fast
Thin-Film approximation reached 21.51 fps, faster than reference (17.51) but
slower than exact smooth (26.01), so it is not the recommended path. It remains
selectable for further visual experimentation rather than as an acceleration
setting.

Reports and raw serial receipts:

- All 18 scenes, smooth/two-core:
  `evidence/optical-illusion-lab-001/physical-qualification-smoothing-001-smooth-core2/REPORT.md`.
- Shader-only, smooth/one-core:
  `evidence/optical-illusion-lab-001/physical-qualification-smoothing-001-smooth-core1/REPORT.md`.
- Shader-only, reference/two-core:
  `evidence/optical-illusion-lab-001/physical-qualification-smoothing-001-reference-core2/REPORT.md`.
- Thin-Film approximation, fast/two-core:
  `evidence/optical-illusion-lab-001/physical-qualification-smoothing-001-fast-tfm/REPORT.md`.

The repeated cohorts were deterministic in per-scene timings; no heap decline,
corruption or failed frame completion was recorded. Exact fixed-phase frame
equivalence is host-checked. The automatic tour phase now moves in smaller
steps about every 31 ms, addressing the visible cadence hitch without changing
the scene's pixel workload. The user had previously reported the displayed
scenes looked fine; this run focused on smoothing cadence and measurable frame
service.

The offline report validator in `tools/summarize_qualification.py` was also
corrected to compare `quality` as a string. All four raw capture hashes,
expected scene/repeat counts, source digests, control settings and heap
integrity checks now validate and produce `analysis.json` and `REPORT.md`.
