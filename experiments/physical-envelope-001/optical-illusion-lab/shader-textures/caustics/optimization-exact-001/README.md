# Exact-output caustics optimization candidates

This isolated experiment tests three alternatives for the caustics and marble
renderer. It does not change the baseline kernel or firmware and has no physical
performance measurements.

## Candidates

- `palette_map`: builds a 256-entry RGB565 map once per rectangle, then uses
  one indexed word read per pixel in place of per-pixel strength scaling, hue
  addition, and palette lookup. The local map uses 512 bytes of stack. A
  zero-strength rectangle uses a constant-fill fast path.
- `row_hoisted`: keeps direct palette conversion but computes y-invariant sine
  warps once per row and advances linear phase indices by small increments.
  This removes repeated coordinate products and, per pixel, one y-driven sine
  lookup in each effect.
- `row_mapped`: combines row-hoisted field evaluation with the palette map and
  zero-strength fast path.

The palette map has a fixed 256-entry setup cost for every `renderRect` call.
For a 16-row full-width strip this is 0.05 map entries built per output pixel;
for a 1-row strip it is 0.8. These are operation-count ratios, not timing
predictions. The 512-byte stack table and setup may make it unattractive for
small rectangles. The row-hoisted path has no additional framebuffer or table
storage. Exact equality is required before any candidate is considered for
physical benchmarking.

## Verification

From this directory:

```powershell
python tools/candidate_check.py --compiler 'C:\Program Files\LLVM\bin\clang++.exe'
python tools/build_xtensa.py
```

The host checker links the original renderer as its C++ reference and also
compares every candidate output with the independent Python oracle. It checks
all 32 existing full-frame control vectors, each corresponding nonzero-origin
`(23,29) 73x41` ROI, and the 16-row stitched path for every candidate/control
vector. The controls cover strength and hue endpoints, speed clamp, phase
carry/wrap, zero-speed `UINT32_MAX`, frame 255/256, and maximum-frame speed 8.

The Xtensa script compiles the candidate object at O2 and O3 with warnings as
errors. It also compiles the unchanged baseline with the same toolchain flags
and records renderer symbol sizes. O3 function symbol sizes were 858 bytes for
baseline, 924 bytes for `row_hoisted`, 1,246 for `palette_map`, and 1,222 for
`row_mapped`. O2 sizes were 894, 927, 1,139, and 1,058 bytes respectively.
These are individual function symbols, not a prediction of final linked-image
growth; the candidate object contains all three alternatives.

In the O3 assembly, the compiler allocated a 592-byte stack frame for each
palette-map path (`entry` size 0x250), compared with 96 bytes for row-hoisted
and 128 bytes for the baseline renderer. The 592-byte frame covers the 512-byte
color map plus saved registers/locals. Actual linked stack usage may change if
the function is inlined or the surrounding firmware differs.

## Findings and recommendation

The row-hoisted candidate is the first one worth physical A/B testing: it is
byte-identical, keeps no 512-byte local map, and hoists one y-driven sine-table
read out of each pixel for both effects. At 320x240, that changes those two
field lookups from 76,800 reads to 240 per frame, saving 76,560 reads per
effect/frame. This is a source-level count, not a cycle or FPS prediction.

The palette-map candidates trade a 256-entry build per call and 512 bytes of
stack for one 16-bit lookup in place of per-pixel strength multiplication,
rounded divide by 255, hue addition, and palette lookup. That setup is more
amortized on a full frame or 16-row tiles than on 1-row strips. The toolchain
already lowers constant divisions to reciprocal-multiply/shift sequences, so
this LUT should be measured physically before adoption. The combined
`row_mapped` path may help when math dominates, but has the largest stack and
code-symbol costs among the tested candidates.

There are no physical timing claims in this report. The only measured timing
was the host checker runtime, which is not representative of LX6 performance.
The outputs have not been physically measured on a CYD.

## Provenance

The baseline is the adjacent pack's `src/shader_textures.cpp` and generated
`src/shader_tables.h`. Candidate code is confined to this directory. Receipts
are written to `results/candidate-check.json` and `results/xtensa-build.json`.
