# Physical campaign — active research record

The owner started the full COM28 campaign on 2026-11-30, superseding the initial
preparation pause. This file preserves experimental chronology. `FINDINGS.md`
contains the final interpretation and `HANDOVER.md` the current installed state.

## Baseline completed

`evidence/campaign-20261130-165602` completed all command families and a
600-second stress cycle. The preserved original image is in
`evidence/baseline-image`, source commit `ec94e9efee7f574ed72ce53645a697a23754fb4e`.
Firmware SHA256: `a8ddfc09e9c28c1314c43e7c1939f914b5ca86dcc690ceb50a29b9a5f0c8f80e`.

The baseline displayed 15,450 frames across the four cyclic workloads in
600 seconds (25.75 whole-loop FPS). Before/after self-checks passed. Internal
byte heap was exactly 252,620 bytes before and after, largest block 110,580
bytes. Feedback/state allocations changed the sampled free heap while active
and were released on transition. This is one finite run, not a zero-leak proof.

## Matched optimization variants

The comparison firmware retains a reference path and supports:

| MODE | Generation/simulation | LCD submission | Cores | Rows |
| --- | --- | --- | --- | --- |
| 0 | Reference scalar | Native RGB565 conversion | 1 | 16 |
| 1 | Matched fast field + bit-parallel Life | Native RGB565 conversion | 1 | 16 |
| 2 | Matched fast field + bit-parallel Life | Already in LCD byte order | 1 | 16 |
| 3 | Matched fast field + bit-parallel Life | Already in LCD byte order | 2 for generation | 16 |
| 4 | Matched fast field + bit-parallel Life | Already in LCD byte order | 1 | 8 |

All modes retain two buffers sized for the maximum 16-row strip: 20,480 bytes.
Mode 4 changes transfer/generation granularity, not provisioned buffer memory.
Simulation stays on core 1; mode 3 splits each output strip between cores.
It includes notification/join overhead in generation timing. The core 0 worker
is created/deleted outside sample timing and consumes a 3,072-byte stack plus
RTOS metadata, which is visible in the memory receipts.

The fast field renderer is pixel-exact against the retained reference. Wire
mode uses explicit `swap565_t` source typing and a pre-swapped palette so
LovyanGFX's source and destination formats match; the caller-owned DMA buffer
is not modified before its transfer completes. This avoids the synchronous
conversion/flip-buffer work of the original native `uint16_t` submission.

Packed Life now has a competing 32-cell bit-sliced B3/S23 kernel with toroidal
word carries. It matches the scalar packed/byte oracles, including narrow
and short toruses. No S3 SIMD instructions or CPU/LCD overclocking are used.

## Qualification method

Native O2/O3 ASan/UBSan tests compare full reference/fast/wire frames at multiple
phases. Bit-parallel Life independently passed 79 deterministic oracle cases
and invalid-input checks. Target self-tests also compare fast/reference tiles,
wire byte order and scalar/word-parallel Life, and read LCD primary colors.

`tools/run_modes.py` creates separate, fresh-boot cohorts. It verifies the
installed firmware MD5, reboots normally, selects an explicit mode, then
captures identity, self-check, scenes, memory and final self-check. `--opt`
adds matched scalar/word-parallel kernel measurements. Every cohort has its
own raw RX, chronological events, receipt and summary; failures remain intact.

SCENES now retains 40 samples per repetition (120 per case per boot), three
warmups and three repetitions. New `FRI` records are consecutive LCD-completion
intervals, including checksum/yield overhead between frames; the preceding
warmups prevent cross-command gaps entering the measured cohort. FR remains
the isolated displayed-frame runner duration; FRC/FRW retain their documented
generation versus submission/wait meanings. FRI is not panel scanout timing.

The LCD sweep now adds pre-swapped `wire-dma` to the original API paths. Input
pattern construction/swapping is outside timing. Each full transfer sends
153,600 RGB565 bytes at the configured 40 MHz. The theoretical wire duration
is 30.72 ms; practical API/frame measurements include additional overhead.

O2 and application-only O3 are separate images from the same source digest.
The driver/framework remain O2 in both. Preserve the compile command receipts
and object disassembly when attributing compiler effects.

Physical variant results and longer endurance are pending until represented
by complete receipts. Owner visual acceptance, true panel cadence, calibrated
temperature, and cycle-accurate CPU occupancy are separate from these timers.

## First optimization iteration completed

All five `sweep-a-o2-m*-r0` cohorts completed with fresh normal reboots and
passing checks before/after. In the matched 128x96 packed Life experiment,
scalar packed median was 5,965 us and bit-parallel median 292 us (768 samples
per case per cohort), with identical final state fingerprints. The 16-row
transfer-only sweep measured native-call median 31,201 us versus 30,797 us
for pre-swapped direct DMA, each n=36. All 240-row allocations skipped as
explicit negative evidence.

The first generic fast generator regressed plasma generation: about 601 us
versus the original specialized reference's roughly 472 us per 320x16 tile.
That negative result remains in the first-iteration report. Its direct-DMA
pipeline still benefited frame time because conversion no longer blocked
submission. These are different mechanisms, not a claim that all fast kernels
are faster.

## Second optimization iteration

Source digest `c1af05aaf88c8bd44cbb6f02746c1804ba1cc9f6fbd93e68fb1d3208cd4803bc`
adds independent paired RGB565 blending and rolling feedback stencil kernels,
removes the per-pixel scene decision from field loops, and reuses doubled
state pixels/rows. O2/O3 sanitizer tests compare all byte outputs against the
references, including feedback torus sizes 1/2/3, multiple dimensions/phases,
and 2,048 RGB565 sample pairs across all 256 input blend weights (weights
above 16 clamp consistently).

The second iteration performs its final-tile fingerprint once per scene
window. Its FRI timing therefore excludes the former per-frame fingerprint
cost. Warmup frames also yield before the first measured interval, making
all captured FRI samples include the scheduler yield. Do not pool FRI between
iterations or attribute all inter-iteration FPS change to computation alone.
Within the second image, every mode has identical observer boundaries.

The first O2 cohort measured large-case medians: reference/packed blending
619/470 us, reference/rolling feedback 2,532/1,738 us, scalar/word-parallel
Life 5,965/292 us. Their paired final fingerprints match. Plasma generic
fast/wire generation is still 515 us versus 472 us for the specialized
reference: retain the specialized mathematical reference where wire output
is not needed. Repeated physical qualification is in progress.

## Final pipeline competitor

MODE 5 uses core 0 for the *next* state step while core 1 streams the current
field. It preserves two state buffers: core 0 reads immutable a and writes b;
main joins before swapping, then marks the next state as prefetched. The first
frame primes synchronously. Native O2/O3 tests compare the full displayed
state against the scalar canonical evolution for both simulations across 32
generations and repeated resets. A read-only concurrency review found no
notification or buffer lifetime defect.

The `VERIFY` command renders eight frames per scene under MODE 2 and MODE 5,
comparing each final tile (not the entire framebuffer) on the device. It
preserves the selected strip height and restores the prior mode. The final
`ROWS 4|8|16` control changes actual generation and transfer geometry; the
fixed two-buffer reservation remains sized for 16 rows. FRB measures the
background next-state worker span, overlapping current rendering and DMA;
it is not additive with FRC or FR and is not scheduler CPU occupancy.

Final source/image provenance is recorded in the current build manifest and
subsequent complete capture receipts. Previous image snapshots are retained
under baseline-image, iteration1-image and iteration2-image. No firmware from
a later iteration is to be silently substituted for those physical cohorts.

## Final matched matrix and qualification

Final source is frozen at commit `c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13`,
digest `dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5`.
Both O2 and application-only O3 completed MODE0/2/3/4/5 fresh-boot cohorts;
each also completed three fresh boots at MODE5/ROWS8. O2 additionally exercised
MODE5/ROWS4. All seventeen cohorts completed SELFTEST, VERIFY, OPT and SCENES,
with matching paired outputs and no reported check failure. Selected O2/O3
MODE5/ROWS8 gives about31.25FPS on every scene. Exact groups/CSVs are under
`evidence/pooled-final`; reproduce membership with `tools/reproduce_reports.py`.

Final O2 endurance completed300seconds and9374frames, all four scenes, pre/post
SELFTEST/VERIFY passing, free internal byte heap248560B and largest110580B
before/after. O3 completed1800seconds and56238frames (31.2433whole-loopFPS).
All four scenes ran; pre/postSELFTEST/VERIFY/heap checks passed. Internal byte
heap returned to248560B and largest block stayed110580B. Four additional
worker-transition cohorts passed; a small24B free-heap variation settled across
the last two cohorts with no largest-block change. Fresh-boot post-endurance
SCENES/SELFTEST/VERIFY also passed. Compositing/format work is a separate revision.

The owner compared the unusual retained feedback frame against the native
reference and replied "Matches the reference". This accepts the static pattern,
not full-cycle aesthetic, tearing or scroll behavior. The response and artifact
are recorded in `evidence/owner-visual-review.json`.

Follow-up DSP/FPU, concurrency, DMA and controller-offload research is reported
in repository conversation comments, indexed by `RESEARCH.md`. Those static
proposals have not been silently incorporated into this frozen firmware.

## Current graphics revision and physical screenshots

Source6fcfcf1470aae4e7e2391f145627c8aab01de56e adds seven compositing scenes,
ARGB1555, two RGB222 coverage interpretations, masked invert, split-core tile
rendering and actual1/2/4/8 full1bpp modifier planes. Both O2/O3 builds and native
sanitizer oracles passed. COM28 entered download mode manually; app-only O3 was
installed with flash-hash verification, source digest and runtime MD5 agreement.
Current images/packages are preserved in `evidence/core-masks-image` separately.

Eleven frame17 images generated by the actual optimized MODE3 path were read
from LCD GRAM at4MHz. All844800pixels match native references. Raw serial rows,
byte streams, hashes, PNGs and gallery are under `evidence/lcd-shots-core*`.
These are controller memory readbacks, not optical animation/tearing tests.

One current-image MODE2/ROWS8 control and two MODE3/ROWS8 fresh-boot cohorts
completed compositing/mask suites with pre/post checks. Dual reports contain240
completion samples/case and cross-boot deterministic hash agreement. Six
compositors reach30.303FPS, the four-layer scene23.985FPS. Four modifier planes
reach30.303FPS, eight28.572FPS. Timings/boundaries are in GRAPHICS-FINDINGS.md.

Current-image sustained qualification and final state are appended after the
bounded run. C7 thirty-minute endurance remains separate evidence.

## Closed physical campaign window

Current MODE3/ROWS8 COMPSTRESS840 completed24,693frames in840.024446s, all7scenes twice. MASKSTRESS240 completed7,120frames in240.024743s, all4counts. Released internal8bit heap248,472B and largest110,580B before/after; all logical/integrity checks pass. The8-plane stress segment is roughly27.8FPS, below finite28.572FPS; cause unmeasured.

Fresh boot MODE5/ROWS8 original SCENES has120 pipeline samples/scene near31.25FPS, then STRESS240 completed7,499frames over all4scenes. Final SELFTEST/VERIFY/COMPCHECK/MASKCHECK/MEM pass; released heap248,472B/largest110,580B. COM28 is idle and released. Offline reproduction/audit passes62 captures bound to11 stored images. Work is paused for owner review, PR10 Draft/HOLD; no further tests or automation are running.
