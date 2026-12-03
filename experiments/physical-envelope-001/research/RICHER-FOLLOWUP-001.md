# Richer follow-up: Mandala regression and Pearl exact work reduction

This is a source/assembly investigation performed while the parent agent
continued physical captures. It changes no HQ implementation or installed
image. The separately authorized Pearl source optimization is documented in
`RICHER-PEARL-001.md` and belongs to a future candidate.

## Physical evidence inspected

The following complete receipts and CSV rows were read directly. All runs used
stream16/PIPE1, 120 frames, ticks 8–127, native 320×240 RGB565, ESP32 at 240 MHz
and LCD SPI at 40 MHz. Heap-integrity flag was 1 in each cited row.

| Image / capture | Scene | Mode | p95 µs | p99 µs | Max µs | Final frame hash |
| --- | --- | --- | ---: | ---: | ---: | --- |
| 001 / `physical-screen-001` | 93 HQ32 Mandala | original FLASH | 56,791 | 56,854 | 56,868 | `ced37a50` |
| 002 / `physical-screen-sram-001` | 93 HQ32 Mandala | SRAM | 71,279 | 71,399 | 71,787 | `ced37a50` |
| 001 / `physical-screen-001` | 32 Pearl Shell | original FLASH | 53,315 | 53,363 | 53,407 | `f9ca5bac` |
| 002 / `physical-lut-flash-control-001` | 32 Pearl Shell | FLASH | 53,141 | 53,195 | 53,214 | `f9ca5bac` |
| 002 / `physical-screen-sram-001` | 32 Pearl Shell | SRAM | 34,654 | 34,668 | 34,669 | `f9ca5bac` |

Evidence is under `evidence/richer-effects-001/` and
`evidence/richer-effects-002/`. Candidate 001 O3 SHA-256 is
`084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`;
candidate 002 is
`70493ac8d9136df384b106c5d18f1e4b1e821fb5176f3c8fd74b6483ddab9648`.
The candidate-002 receipts explicitly record `plan.lut=1` and final
`polar_sram=1` for the SRAM screen, and `plan.lut=0` / `polar_sram=0` for the
FLASH control. Mandala is 14,488 µs, or 25.5%, slower in the cross-image SRAM
comparison. A same-image candidate-002 Mandala FLASH row was not present in
the inspected captures; do not interpret the cross-image result as an isolated
measurement of SRAM versus FLASH.

## What the target assembly establishes

The archived `hq32_pack.cpp` source is identical in candidates 001 and 002:
SHA-256 `1915d47dc97854ad7f4e46907fa493e288b4efed9c5daca188fec3e40086298b`.
Both render the original three-sine Mandala equation. The helper changed from
direct `kPolar` access to the selected row-pointer, leaving field arithmetic
unchanged.

Both archived source sets were extracted into
`.work/richer-followup-001/source-{001,002}/` and cross-compiled as isolated
objects using the target object's recorded GCC 8.4.0 options:

```text
-mlongcalls -ggdb -O2 -O3 -std=gnu++17 -fexceptions -fno-rtti
-ffunction-sections -fdata-sections -freorder-blocks -fstack-protector
-fstrict-volatile-bitfields -fno-jump-tables -fno-tree-switch-conversion
-DVLAB_RICHER_EFFECTS=1
```

The isolated candidate-002 `renderHq32Pack` text section is byte-identical to
the actual candidate-002 target object. Its 11,439 bytes hash to
`c3db04084a8374fffbc0e5d5273092ab6c58a9cee03216f327fcf3c65bfce339`.
The isolated candidate-001 section is 11,403 bytes, hash
`9db323fc96ab94655cc7638579581495694c9dd85579e37ea4217d0bbca9b30f`.
Thus the full dispatch function grew by 36 bytes; Mandala remains inlined in
both objects.

Counting instructions in the two native half-row Mandala loop bodies gives:

| Body | 001 instructions | 002 instructions | Stack loads 001 / 002 | Sine loads 001 / 002 |
| --- | ---: | ---: | --- | --- |
| left half | 68 | 68 | 6 / 6 | 3 / 3 |
| right half | 69 | 69 | 5 / 5 | 3 / 3 |

The bodies still include the angular sign multiply, mirrored 16-fold phase,
three signed 16-bit sine reads, palette/dither reads and one RGB565 store.
The dynamic pointer introduces an actual target `MEMW` and pointer load in
`polarRow` once per row, outside the pixel loops. Even a relaxed C++ atomic
load emits this barrier on the selected Xtensa compiler. There is no new
per-pixel pointer read in this row-walker path and no evidence of increased
per-pixel spill counts in these bodies. Raw disassembly and extracted text
bytes are retained in `.work/richer-followup-001/`.

This narrows the explanation: an extra giant pixel loop or extra per-pixel
spill traffic is not supported by the inspected assembly. It does not rule out
changed instruction scheduling, cache behavior or bus contention.

## Hypotheses, not established causes

1. **Image layout / flash-cache interactions.** The image grew and code/literal
   placement changed. Mandala still does three index-dependent flash sine
   reads and an index-dependent palette read per pixel. Different placement
   could affect those reads or instruction fetches. This is plausible but
   unmeasured; no cache-topology or miss-rate claim is made here.
2. **Storage-specific memory behavior.** Reading the polar table from internal
   SRAM changes the mix of internal loads, flash lookups and output stores.
   Same-image FLASH/SRAM repetitions are needed to distinguish this from
   image/code effects.
3. **Row-entry atomic barrier.** Candidate 002 adds a row-level MEMW. Its
   isolated cost is not measured. There are 240 row entries per full frame,
   not 76,800 in Mandala, so instruction counting alone does not establish
   that it explains 14.5 ms. Keep it as a measurable alternative.

## Smallest useful benchmark plan

First use the installed candidate 002 without flashing: run Mandala under
FLASH then SRAM, with three independent 120-frame repeats per mode at the
same ticks 8–127, parameters and stream16/PIPE1. Retain p95, p99, worst frame,
raw samples, heap flags and final hash `ced37a50`. Restore SRAM afterward.
This isolates storage selection within one image. A source or link-layout
experiment is premature until this control exists.

For a future comparison image, add independently selectable exact alternatives:

| Experiment | Added RAM | Intended change | Evidence required |
| --- | ---: | --- | --- |
| SRAM sine copy | 2,048 B | Isolate three scattered sine reads from flash | Exact full frames plus same-image mode timing |
| Mandala radial sine table | about 2,048 B | Precompute `sinQ12(r*9+7*t)` once per frame for the bounded radius domain | Preserve integer radius and all original rounding |
| Folded-angle table | 128 B for 64 phases | Remove angular mirror arithmetic and sign-dependent work | Verify all 1,024 reconstructed angles before timing |
| Pre-dithered Opal RGB565 palette | 8,192 B for 16 dither phases × 256 colors | Replace palette packing/flash data with one exact SRAM output lookup | Match every palette index and native x/y dither phase |
| Tile-level selected row pointer | no image table | Move atomic selection out of each row after caller serialization | Preserve FLASH/SRAM output and DMA drain contract |

Test each change separately, then combine only measured wins. Retain the
original complete HQ pack path as the reference rather than silently changing
its look. A future image's Mandala timing must also be compared with that
image's own reference path because unrelated link changes may matter.

## Pearl follow-up already prepared

Pearl Shell has an immediate exact win available independently of the Mandala
question: two of its three sine terms depend only on angle and frame controls.
The new source prepares 1,024 signed warp values and 1,024 signed light values
once per full cache key, using 3,072 B of BSS. This removes 151,552 sine
evaluations per frame while preserving every pixel. Native O2/O3/UBSan oracle
tests pass; the candidate-002 renderer extracted from its source ZIP is the
independent oracle. The detailed proof, controls, bounds and physical plan are
in `RICHER-PEARL-001.md`. No new physical Pearl timing is claimed here.
