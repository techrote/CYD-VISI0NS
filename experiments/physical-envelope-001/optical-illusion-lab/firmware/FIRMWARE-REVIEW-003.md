# Firmware review 003 — shader smoothing candidate

**Review state:** source and physical review complete; COM28 candidate installed
and timing-qualified. Smooth dual-core mode is restored for the live tour.

## Reviewed changes

- FreeRTOS worker on core0 computes rows 8–15 while the Arduino loop on core1
  computes rows 0–7. The main task waits for the worker notification before it
  byte-swaps or queues the tile, so the worker never writes a DMA-owned buffer.
- The alternating 16-row DMA tile buffers are unchanged. The existing
  push/wait order continues to prevent buffer reuse before transfer completion.
- Runtime controls expose `SET,CORES,1|2` and
  `SET,QUALITY,reference|smooth|fast`; status and benchmark lines report both.
- The smooth profile uses generated full sine tables for Flow/Optics. Existing
  oracle comparisons confirm byte-identical output at fixed phase.
- The fast profile dispatches to isolated native-resolution approximations;
  it is a separate runtime choice and does not change the smooth renderer.
- Automatic phase cadence is tested from the same `phaseAt` helper used by the
  firmware. 60 Hz samples advance by at most one phase unit, and expected
  cycle boundaries wrap correctly.
- COM28 remains the only device intended for this campaign. No reset or flash
  is part of build or host validation.

## Build and host checks

- `host_tile_split_check.py`: PASS, 51,840 scenes/controls/quality cases.
- Flow full-sine oracle check: PASS, eight complete frames per effect.
- Flow fast quality check: PASS, 20 complete frames over five variants.
- Caustics fast quality check: PASS, 16 control cases and 240 stitched strips
  for each effect.
- PlatformIO O2/O3: PASS, warnings are errors.
- O3 SHA-256 `14cfb858dda9e1054123c0254e598feaca4a1a5be2f0067563653500542e76e9`,
  source digest `58ab9978c1bd96f0cacd3279283bf86a78d3b1aeffd654ca9cfd1d2be0d405c8`.
- Firmware provenance and physical qualification state are recorded in
  `evidence/optical-illusion-lab-001/build-manifest.json` and
  `SMOOTHING-001.md`.

## Physical qualification

- The application-only O3 write at `0x10000` was MAC-guarded to mission board
  `b8:bb:11:82:b2:24` and verified by esptool. Flash record:
  `evidence/optical-illusion-lab-001/flash-o3-smoothing-001.log`.
- The installed digest matched `58ab9978c1bd96f0cacd3279283bf86a78d3b1aeffd654ca9cfd1d2be0d405c8`.
- Three 120-frame repeats per scene completed for all 18 scenes in smooth,
  two-core mode. Seventeen scenes met or exceeded the conservative 30 fps
  service-rate bound; Thin-Film Moiré measured 26.01 fps.
- Matched three-repeat shader cohorts compared smooth single-core, reference
  dual-core, and the fast Thin-Film approximation. The exact smooth lookup plus
  dual-core rendering was the best measured option. Fast Thin-Film reached
  21.51 fps, below the exact smooth path's 26.01 fps.
- Heap integrity passed in every cohort. Free heap and largest DMA block stayed
  at 316,536 and 110,580 bytes. The display ran at 320×240 RGB565, 240 MHz CPU
  and 40 MHz LCD write clock.
- The phase cadence change reduces animation steps to one phase unit about
  every 31 ms while keeping the existing cycle duration. It does not alter
  fixed-phase pixels. The user had previously confirmed the scenes looked
  correct; no screen corruption or heap drift appeared in these runs.

Raw serial captures, event logs, receipts, analysis and reports are retained
under `evidence/optical-illusion-lab-001/physical-qualification-smoothing-001-*`.
The qualification summarizer initially parsed the new quality label as a
number; that validation bug was fixed, and all four evidence folders now pass
their provenance/control/hash checks and regenerate their reports.
