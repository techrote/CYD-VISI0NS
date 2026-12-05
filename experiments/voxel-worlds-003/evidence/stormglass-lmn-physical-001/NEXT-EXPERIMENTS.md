# Next voxel experiments

## Preserve the physical baseline

Keep image `86e07ef4…6dc72`, its package, 60 cohorts / 5,760 samples, native
oracles and installation receipt immutable. Use a new candidate directory for
every source change. Current selected runtime is interleaved Breakwater p0,
Tidal palette, HUD off, cap30, compute/raster workers enabled, slot0x10000 VALID.
COM28 is closed. No BOOT/RESET is required for ordinary resident updates.

## 1. Prepare SPI byte order while the peer is in DMA

Integrate the **combined alternative**
`prototype-dma-overlap-002/prepare-live-control.patch`; do not also apply its
original preparation-only patch. Keep defaultoff. Build the complete resident
application, package with exact source identity, install with retained-session
self-test and VALID-slot checks. Preserve the strict receiver/rollback hooks.

Run same-image prepare0/1 comparisons on all three primary scenes, both
transports, two repeats: 24 cohorts / 2,304 frames at preset 0. Assert the mode
in status and bench_begin and include it in grouping keys. Existing capture
scripts do not yet vary or group this new mode. Compare frame/state hashes,
interval tails, prepare/submit/wait/present, heap and stack. Retain losses.
Use corrected `runtime-capacity-002.json`;001 is superseded. Never add
overlapping phase times as independent elapsed time.

## 2. Amber's exact cached rendering kernels

`prototype-amber-kernel-002` variants0/1 preserve the 101376-byte arena. Variant 2
adds8736 bytes for an exact SRAM quotient LUT (arena 110112). Start with 0/1,
register honest aliases plus the frozen baseline, and compare same-image
cohorts across presets/transports. Admit the larger arena only after measuring
allocation and internal-heap/largest-block headroom. Host parity and object
size reduction do not establish a target speedup. Keep the LUT optional.

## 3. Avoid intermediate voxel projections during catch-up

`prototype-voxel-update-batch-001/update-batch.patch` preserves every fixed-step
camera/state update, projecting only the final image in a batch. Host tests
and independent review pass. The scheduler branch still needs target build and
execution coverage, stack measurements and physical playback timing.

Measure supplied batches of 2/3/4 steps and normal interactive catch-up, with
step counts, presentation intervals, dropped/clamped time and service gaps.
The existing one-step benchmark intentionally bypasses the new scheduler path;
it cannot prove this improvement. Preserve exact final frame/state for supplied
step sequences and separately observe the changed wall-time motion behavior.

## 4. Spend measured headroom on optional fidelity

After selecting exact-output wins, revisit shorter horizons/high-eye framing,
bounded view-distance alternatives, richer materials and terrain detail. Keep
quality-sacrificing options explicit. Follow with long scene transitions,
endurance, owner panel review and power-cycle cohorts. No physical overclock,
PSRAM assumption or irreversible board changes are part of this programme.
