# Minimal next physical qualification: exact update batching

This is a proposed experiment, not installed behavior or a measurement. Keep
the existing one-fixed-step benchmark as the default. Do not infer batching
benefit from that benchmark alone.

## Small implementation delta

Apply the isolated source patch to a new matched resident-OTA candidate.
Rebuild all scene/App objects because the Scene virtual table changes. Add a
live `batch 0|1` switch and an explicitly selected qualification step count
1…4; both must appear in status and `bench_begin`. Reject changes while a
benchmark is active. Default to batching off and one step per presentation.

For the optional fixed-work qualification path, both modes receive the same
N exact fixed steps before every present. Off performs N `App::step()` calls;
on performs one `App::stepBatch(N)`. Preserve the current 30 warmup presents and
96 timed presents, record actual `steps=N`, and retain seed/parameters/horizon/
compute/strip/transport metadata. Use existing sample storage and counters;
add no per-frame allocation, intermediate pixel buffer or continuous UART log.
Only the opt-in path changes benchmark stepping.

## First physical matrix

Use one exact image for both modes. Retain its source tree/app hash, guarded
OTA installation, first-frame self-test and final VALID-slot receipt; run the
usual non-reset MAC/source/slot preflight before any configuration. Start with
Lantern production, Amber and interleaved Breakwater, preset 0, their recommended
palettes, parameters (.5,.5), horizon auto, HUD/cap/damage off, native 320×240,
16-row window transport, compute and raster workers on, unchanged 240/40MHz.

For each scene and N=1/2/3/4, run off/on/on/off: **48 cohorts and 4,608 timed
presents**. Start with the N=1 pair as a correctness/overhead smoke check. The
warmup plus measured sequence ends at App frame `126*N`; generate fresh exact
host frame/state oracles at 126/252/378/504 steps with the same seed, palette,
controls and source fingerprint. Both modes must match those final software
oracles and each other. These are final-frame checks, not a claim about every
intermediate panel frame. Require raw temporal ABBA order, full metadata,
96 ordered samples, no intervening commands and no telemetry loss.

Report interval P50/P95/P99/max, average/median/peak FPS, update and presentation
phases, counts of N supplied steps, heap/largest block and stack observations.
N=1 exposes batching overhead; N=2…4 tests eliminated unpresented projection
work. Keep negative results. Do not add overlapping phase times as elapsed CPU
savings or call projection-count reductions an FPS gain.

## Ordinary interactive behavior

After fixed-work correctness, add a bounded opt-in interactive trace using the
existing fixed sample buffer: execute the normal accumulator/clamp/drop path,
record 96 presents, then dump after collection. Do not route it through the
fixed-step benchmark branch. Record per-present step count, interval, update/
present phases and service-gap observations plus beginning/ending dropped and
clamped totals. This is a small recorder mode, not a new timing framework.

Compare batch off/on with matched controls and uncapped/capped-30 auditions.
The elapsed time and subsequent catch-up distribution will differ naturally;
validate state against the reported simulation frame, not equal wall time.
Observe tail hitches, input/service gaps, motion and camera coherence. Follow
promising settings with repeated transitions and longer runs, watching heap,
largest block, task stack headroom, watchdog/reset events and sustained motion.
Panel readback/owner visual acceptance remain separate from software hashes.

Keep quality and native resolution unchanged. Adopt only after complete target
build, exact output, resource checks and physical interactive evidence pass;
retain live batching-off fallback for comparison and recovery.
