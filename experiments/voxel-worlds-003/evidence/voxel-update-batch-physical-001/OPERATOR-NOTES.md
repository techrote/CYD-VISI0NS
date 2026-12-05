# Update batching: physical experiment boundary

This is the preserved **pre-install plan checkpoint**. The later
[completed report](PHYSICAL-RESULTS-001.md) records actual image-bound results;
the pending-work wording below is historical and is not current board state.

This is the operator's run contract, not a physical result. The mission CYD's
baseline preflight in this directory identifies the previously qualified
`49c8377` DMA image. It does not contain update batching or the new recorder.

## Work being removed

The ordinary firmware accumulator can supply up to four fixed simulation steps
before one presentation. Current l/m/n updates advance camera/state and build
a complete indexed image on every step. Only the final image is presented.
The batching candidate retains all supplied FrameContexts and camera/state
updates, then produces the final projection once. Generic scenes retain their
sequential fallback. A scene that reads its projected image needs its own proof
before it can override the fallback.

`batch 0/1` selects the comparison at runtime, initially off. Four FrameContexts
use 112 bytes on the classic ESP32 ABI; there is no new pixel buffer or
per-frame heap allocation. The bounded recorder reuses the existing 128-sample
storage. Complete linked size, stack observations and device time still need
the new complete application, not the earlier retention probe.

## Two distinct measurements

The fixed-work comparison supplies N=1/2/3/4 steps before each present. Off
executes N ordinary steps; on batches those same contexts. Three preset-0
scenes, four N values and off/on/on/off order give 48 cohorts / 4,608 timed
presents. Native final references end at 126*N steps including 30 warmups.
N=1 measures overhead. Larger N tests projection work that is not presented.
Different N values visit different final camera states, so each matched N pair
is its own comparison.

The ordinary-playback trace follows the real accumulator, elapsed clamp,
four-step cap, drop accounting and frame cap. It warms for 30 ordinary
presentations and records 96, then dumps after collection. Every sample retains
its actual step count. For three scenes and cap0/cap30, ABBA gives 24 cohorts /
2,304 recorded presents. Final native references are generated for each closed
capture's actual App frame; sum(sample.steps) must equal final minus
collection-start frame. Fixed-work timing and ordinary playback remain separate
reports, even when they use the same storage and image.

## Timing, identity and admission

- Freeze and build the complete resident-OTA candidate; verify package bytes,
  source commit/tree and full native references. Install only on COM28 after
  matching MAC `b8:bb:11:82:b2:24`, retaining first-frame self-test and VALID slot.
- Hold native 320×240, CPU240/LCD40 MHz, 16 rows, preparation on, both workers,
  seed, palette, parameters and automatic horizon fixed. Vary batching and the
  explicit workload/cap only. No quality setting is reduced by this experiment.
- Drain the recorder header before warmup. At the collection boundary exclude
  only the UART barrier pause from clock anchors, retaining the last warmup
  presentation's elapsed contribution and the accumulator remainder. Exercise
  nonzero render/update/barrier delays in the actual-main software model.
- No capture commands or UART transmission belong inside timed collection.
  Busy/status attempts, touch changes, noise, reset, telemetry loss, raw cohort
  reordering, wrong effective modes or divergent final references invalidate
  the corresponding controlled cohort. Preserve failures.
- Report interval P50/P95/P99/max, median/average/peak FPS, update/present phases,
  step distribution, dropped/clamped deltas, heap/largest block and task-stack
  observations. Deadline misses are valid negative performance evidence.

The previous normal-playback smoke recorded dropped/clamped time despite
passing liveness. Batching is intended to address that cost, but there is no
new physical speedup, smoothness, optical or touch result at this checkpoint.
The earlier fixed-one-step DMA comparison cannot establish this new gain.
