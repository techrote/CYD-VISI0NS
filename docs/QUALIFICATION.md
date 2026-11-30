# Qualification and evidence contract

The classic CYD is the primary platform. Distinguish host simulation, host numerical tests, target build, physical measurement, owner visual acceptance and unmeasured hypotheses.

## Reproducibility

Pin target, compiler, SDK, libraries, firmware source and image hashes; record CPU/flash/LCD clocks, orientation, scene dimensions, precision, seed and workload parameters. Record board variant and observed memory capability; do not assume PSRAM. Preserve donor revisions, notices and evidence provenance.

## Measurement

- Present FPS, inter-present intervals, sample count, percentiles and observed maxima.
- Separate simulation, field generation, rasterisation, compositing, DMA submission/wait/completion and touch/input. Independent overlapped durations are not necessarily additive.
- Internal byte-capable heap minima, largest block, persistent and scratch allocations, stack high-water, allocation failure recovery.
- Logical simulation resolution and update frequency, output area, layers, element counts, precision and actual wire bytes. Match quality and workload across comparisons.
- Portable numerical oracles, tolerances, representative frame/state hashes, and visual inspection for quantisation, aliasing, flicker and motion quality.
- Fixed seeds, warmup, repeats, long scene cycling, instrumentation overhead, uncapped versus capped FPS.
- Task/core occupancy, watchdogs, resets, DMA safety and touch responsiveness. Raw sensor readings are not calibrated temperatures.

Preserve negative results and exact artifacts. No absolute touch-to-photon or panel cadence claim without a suitable fixture.

## Acceptance stages

1. Native host build, correctness, sanitizers where applicable, deterministic previews and negative tests.
2. Pinned CYD target build, memory/size reports and artifact manifest.
3. Owner-authorized physical evaluation with matched donor reference scenes and new scenes.
4. Endurance, repeated transitions, memory stability and owner visual review.

Provide reproducible firmware images, build commands, hashes, Windows-friendly guide and machine-readable receipts. No automatic merge or flashing; no eFuse, bootloader or hardware changes without explicit authorization. Use scoped PASS/FAIL/INCONCLUSIVE/NOT-RUN.
