# PFX target assembly review 001

The comparison uses the same ESP32 target/toolchain family, source tree,
compiler flags, display settings and PFX parameters. The reference environment
is `cyd-retro-pfx-o3`; the candidate is `cyd-retro-pfx-special-o3`.

## What O3 emits

In the reference O3 ELF, `vl::renderRetroParamLab` is `0x36d` bytes. Its inner
Xtensa hardware loop starts at `0x400ea501`. Inside that loop, the renderer
loads two sine-table values and branches on the runtime blend field at
`0x400ea51a`, `0x400ea520` and `0x400ea526`. The other harmonic groups in the
unrolled body repeat equivalent mode dispatch. The four-way selection is
constant during a frame, but the reference source expresses it in the per-term
loop.

The specialized O3 renderer reads the blend field and dispatches into one of
the four compile-time paths at function entry (`0x400ea3cc` onward). The
selected path then uses `if constexpr` for each tap's blend arithmetic. This
avoids repeating a data-dependent four-way blend switch at every term. The
ESP32 code is larger: the renderer symbol grows from `0x36d` to `0x9d7` bytes,
and PlatformIO's total flash occupancy rises by 1,868 bytes. Static RAM remains
40,936 bytes; the benchmark's free heap and largest block remain unchanged.

This is a measured code-generation observation, not a cycle-count estimate.
The native O2/O3/UBSan checker verifies exact pixels across every blend mode,
128 layer/detail/blend tuples, 64 high-tick boundary cases and the physical
frame-17 RGB565 hash. The exact disassembly listings are in `assembly/` and are
bound by `build-manifest.json`.

## Physical confirmation

With the same product-blend workload and stream16/PIPE1 transport, the
specialized O3 image reduced completed-frame p95 by 5.86% at 1×1, 9.11% at
4×2 and 6.93% at 8×4. At 8×4, render p95 and interval p95 remain within 7 µs,
so computation dominates the interval. Frame hashes and paired native-size
LCD GRAM reads matched the reference at all three loads. The 20-repeat 1×1
candidate cohort also met its 24 fps p95 budget on every repeat. Detailed raw
numbers and validation are in `physical-ab-001/` after baseline/candidate
blend-mode comparison completes.

## Limits

The timing result is for the compiled O3 image, product blend and fixed
240 MHz CPU / 40 MHz LCD write clock. It does not establish an equal speedup
for every blend mode or for O2; those require separate physical comparisons.
The kernel changes no displayed pixels for the tested PFX inputs.
