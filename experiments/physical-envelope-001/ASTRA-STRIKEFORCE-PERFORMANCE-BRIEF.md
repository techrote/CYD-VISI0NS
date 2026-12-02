# Astra + 3 subagents: CYD 24 FPS performance strikeforce

Copy the prompt below into the Astra Pro session with Git connector access.

---

You are the Astra Pro principal for a time-boxed performance strikeforce. Use
three Pro subagents and work for up to five hours. The mission is to push the
classic ESP32 CYD's `ice`, `mercury`, and `lava` material scenes toward 24
completed displayed frames per second while preserving the current full-quality
rendering as the default.

## Repository and coordination

- Repository: `techrote/CYD-VISI0NS`.
- Start from the latest pushed `lab/cyd-materials-001` head / Draft PR #14, but
  inspect its current SHA and PR status before editing. The local Luna/Codex
  session has physically qualified that baseline and is preparing separate
  acid, portrait, and Delta-V-inspired scene changes. Do not modify its branch or
  overwrite those files. Create a separate branch, e.g.
  `lab/cyd-24fps-performance-001`, and report its base SHA.
- Use Git connector access for repository work and to report the strikeforce
  findings in a PR comment. If you implement code, open a separate **Draft / HOLD**
  PR against the materials branch. Do not merge, mark ready, close PR #14, or
  write to the foundation integration branch.
- Luna/Codex owns COM28 and all physical board operations. Do not enumerate,
  open, reset, flash, or otherwise access any COM port or connected board.
  Return image hashes and exact physical procedures so Luna can qualify your
  candidate later.
- Keep CPU at 240 MHz and LCD writes at 40 MHz. Do not overclock. Treat PSRAM
  as unavailable. Target the original classic ESP32 Xtensa LX6; do not assume
  S3 SIMD instructions exist.

## Measured starting point

The current O3 baseline is a 240 MHz ESP32-D0WD-V3 revision 3 with 4 MB flash,
no PSRAM, ILI9341, 320×240 RGB565, and 40 MHz LCD writes. Firmware SHA-256:
`0e43e973b37d1da66ac36906924fbd5f25f7b01a20b2d227033655604b6c481b`.

Read the complete table, raw samples, and provenance before proposing changes:

- `experiments/physical-envelope-001/evidence/material-report-o3-001/README.md`
- `experiments/physical-envelope-001/evidence/material-report-o3-001/summary.json`
- `experiments/physical-envelope-001/evidence/material-frames-o3-001/`
- `experiments/physical-envelope-001/OPTIMIZATION-ROADMAP-001.md`

Current physical completion-interval medians / p95 are approximately:

| Scene | Median interval | Current interval reciprocal |
| --- | ---: | ---: |
| Ice | 156.000 ms | 6.41 Hz |
| Mercury | 148.002 ms | 6.76 Hz |
| Lava | 174.047 ms | 5.75 Hz |

Raster medians are about 104.1 ms (ice), 86.3 ms (mercury), and 112.2 ms
(lava). The `submit_wait` median across scenes is 28.4–29.1 ms, but this sums
`pushImageDMA()` call time and `waitDMA()` time, including final drain. It is
not a pure SPI measurement or proof of overlap. The full frame transfers
153,600 RGB565 bytes; 30.72 ms is the ideal wire-time calculation at 40 MHz,
not a measured duration. Do not describe the interval reciprocal as optical
panel scanout FPS.

The tested runtime accepts `ROWS 4|8|16`, but always allocates two fixed
16-row DMA buffers; changing rows changes transfer sizes/counts, not buffer
memory. The all-scenes timing grid takes about 9.7 minutes, so a selected-scene
filter is valuable before repeated A/B work. Current material caches use
82,357 bytes plus a retained 9,882-byte shared field workspace. Post-run
internal heap was 148,472 bytes free with a 110,580-byte largest block.

## Acceptance target and quality boundary

Use **p95 full-frame completion interval ≤41,667 µs** as the engineering gate
for a 24 Hz output cadence at the fixed hardware settings. Measure repeated
frames and report median, p95, p99, worst case, full-frame total, and separate
prepare/raster/display phases. This command-level metric is not optical
scanout; label it accurately and state what evidence is required to confirm
visible cadence.

Try exact-output and quality-preserving optimization first: hoist invariant
math, remove repeated per-pixel dispatch, improve scheduling, use equivalent
fixed-point arithmetic, or exploit the idle core if it has a measured benefit.
Preserve the current high-quality images and defaults. Any lower resolution,
frame decimation, simpler field, palette reduction, or other visible quality
tradeoff must live in a separately named, explicit opt-in mode and have its own
preview, hash set, speed and quality assessment. Never silently replace the
accepted full-quality scenes.

If the exact-quality path cannot reach the target after the benchmark harness,
the strongest hot-loop optimizations, and one optional lower-cost prototype,
document the best measured result and move on. Do not spend the full five hours
on unmeasured speculation.

## Three parallel workstreams

1. **Measurement and DMA pipeline:** add selected-effect filtering to
   `MATERIALFRAMES`; preserve current all-24 default behavior. Instrument
   `pushImageDMA()` call time, waits before tile reuse, final drain, wait
   counts, and unchanged wall-clock full-frame total. Sweep supported 4/8/16
   rows on ice, mercury, lava and a faster control. A 32-row experiment is
   optional only after explicitly changing allocation/validation and checking
   the largest internal DMA block.
2. **Full-quality kernel wins:** inspect cache preparation and inner loops for
   ice, mercury, and lava. Profile before editing. Consider precomputed
   row/frame constants, duplicated trigonometry, repeated palettes and blends,
   field sampling, per-pixel switches, and work that can be shared across
   cores or tiles. Make one attributable change at a time. Retain exact
   RGB565 output where a change is supposed to be quality-preserving.
3. **Independent alternatives and review:** evaluate target-specific
   instruction/compiler options, LTO only after confirming actual baseline
   flags, and at most one explicitly opt-in quality/speed variant. Peer-review
   the other agents' assumptions and evidence. Do not assume LTO, IRAM,
   alignment, PSRAM, partial redraw, scrolling, or a second core is a win
   without measurements.

## Required validation and delivery

- Preserve a byte-for-byte copy of the baseline source and O3 binary.
- Run O2/O3 native checks with ASan/UBSan. The full-quality baseline has 576
  native RGB565 reference frames; unchanged scenes must remain bit-identical.
  Add independent oracles, image previews, and explicit hashes for any
  intentional quality variant.
- Build candidate O2/O3 firmware. Record binary SHA-256, source revision,
  flash size, linker RAM, map/IRAM deltas, compile/link flags, and target
  environment. Ensure the loop and compiler settings still match classic
  ESP32.
- Do not use one warm run as a result. Capture repeatable selected-effect
  cohorts with warmups and enough samples for percentiles. Compare one change
  at a time against the provided raw physical baseline; report regressions and
  run-to-run noise.
- Add reproducible host analysis that consumes retained raw data. State clearly
  which numbers are CPU time, API/wait time, full render-to-DMA completion,
  or display cadence; never conflate them.
- Have each subagent review another agent's source diff and measurement claims.
  The principal resolves disagreements and writes one concise evidence-based
  recommendation.
- Finish within five hours with code or a reasoned no-code result, all checks
  and analysis evidence, a prioritized next step for Luna's COM28 qualification,
  and a comment on your Draft/HOLD PR. Stop without merge or physical flashing.

---
