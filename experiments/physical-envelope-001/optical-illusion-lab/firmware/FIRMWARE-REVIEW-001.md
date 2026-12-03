# Firmware integration review 001

## Scope

Read-only review of the combined 12-scene O2/O3 audition application before
physical characterization. Review covered scene dispatch, serial controls,
native resolution and overlays, double-buffered DMA lifetime, benchmark timing,
and memory reporting. No hardware was accessed during review.

## Finding and correction

The motion kernels accept their animation phase through the `frame` argument.
The first audition build passed the unbounded display-frame counter there, so
`SET,PHASE` did not select a motion frame and `BENCH` did not hold motion
controls constant. The adapter now passes the controlled scene phase. Automatic
tour phase remains time-stepped at 125 ms; selecting a phase disables the tour,
and benchmark runs hold it constant. Static mode continues to render the
motion pack's zero-phase baseline.

The first image was written to the mission CYD at `0x10000` and its write hash
was verified. No visual or performance result was accepted from it. The
corrected image requires a new guarded app-only install before physical
qualification.

The same review also found four measurement and pipeline issues, now corrected
in source: the serial tool returned before `BENCH_DONE` and lost run provenance;
the reciprocal of p95 frame duration was labeled as p95 FPS; the largest-block
report omitted the DMA memory capability required by the tiles; and tile byte
swapping occurred after waiting on DMA. The client now waits for the completion
record, the metric is named `fps_at_frame_p95_x100`, the DMA-capable block is
reported separately, and the fresh alternate tile is swapped while the current
DMA transfer is active.

## Remaining qualification

- The owner visually reviewed the 12-scene tour and said it looks fine.
- The corrected pre-map O3 image completed three 120-frame repeats for all 12
  scenes; every heap-integrity check passed. Raw results are in the linked
  physical-qualification report.
- The optional exact radial phase map passes nine complete-frame RGB565 host
  comparisons (691,200 pixels) and O2/O3 target builds. Its matched physical
  timing and heap cost remain open until the new O3 image is installed.
- Preserve the prior O3 application by guarded readback and hash check before
  the next install. Then run matched radial reference/table cohorts, confirm
  memory and heap integrity, and repeat the accelerated cohort.
- Physical LCD-GRAM hashes and sustained-runtime qualification are still open;
  owner visual approval is not a GRAM or endurance result.
