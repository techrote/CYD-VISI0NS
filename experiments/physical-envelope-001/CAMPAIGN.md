# Physical campaign — active research record

The owner started the full COM28 campaign on 2026-11-30. The earlier
`HANDOVER.md` describes the preparation checkpoint; this file and the complete
capture receipts supersede its paused/installed-image statements.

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
