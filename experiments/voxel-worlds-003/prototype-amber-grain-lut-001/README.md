# Exact Amber grain selector: local LUTs and modifier masks

**Host exactness and classic ESP32 compiler qualification pass. Physical timing
and allocation are pending.** This is an isolated implementable candidate, not
an installed optimization. No shared firmware, port, display, quality,
resolution, draw-distance or scene timing was changed.

The baseline is the exact D37 Amber003 math/worker engine, pinned by
[source-inputs.json](source-inputs.json) to commit
`d37ada07f373afb637caaf85b8f28df4fee2aa23`, tree
`501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48`.
The frozen engine SHA-256 is
`a4e62de0b1f9459b524f5a35f79b369f1c53e8a6d9403bf524c83fc2a7d06a05`.
[make_candidate.py](tools/make_candidate.py) replays the small transformation
against those immutable bytes. The renamed reference preserves its rendering
algorithm; the candidate adds a four-byte strategy field and local selector
scratch. Nothing here changes D37's measured physical results.

## Implemented strategies

[grain.h](include/grain.h) exposes `make(Mode, bool worker)` and
`reference(bool worker)`. Select the strategy when constructing the scene;
there is no runtime console or UI integration in this specimen. The math path
and worker-capable path use the same strategy selection.

| Mode | Ordinary voxel span | Additional local storage |
| --- | --- | ---: |
| `Direct` | Original two scalar predicates; control for candidate dispatch overhead | Common candidate stack frame |
| `Lut16` | Build 32 preclamped color entries when ordinary length is at least 16 | 32 B color table |
| `Lut32` | Same, threshold 32 | 32 B color table |
| `Lut64` | Same, threshold 64 | 32 B color table |
| `Masks` | Two rotated 32-bit periodic masks, then shade selection | 8 B mask pair |

In the original `fillSpanFast`, grain selects one of four preclamped shades:
`((a-q)&15)<2`, `((b-q)&31)<3`, where `q` is the specialized signed quotient.
Only those ordinary pixel selections change. The table is indexed by
`uint32_t(q)&31`. The masks rotate `0x00030003` and `0x00000007` right by the
span's fixed `a` and `b` phases and test bit `(-q)&31`. Rotation explicitly
handles a zero shift, avoiding a shift by 32.

The final material rim is deliberately unchanged: clamp **raw** selected shade
plus rim. Adding the rim to an already clamped table entry would be wrong for
negative shades. The original truncating signed quotient initialization and
negative-remainder recurrence remain byte-identical. The generator asserts
those expressions exist before writing either output.

## Exactness and ownership

The final native receipt reproduces:

- 1,054,392 independent selector/rotation cases: every pair of 32 phases with
  `q=-512..511`, signed extremes, negative offsets and zero/full rotations.
  The oracle widens subtraction and uses mathematical modulo rather than the
  candidate's masks. Extreme-value tests concern the helpers; the unchanged
  engine's signed arithmetic remains in its existing bounded scene domain.
- 1,560 complete native RGB565 image comparisons and 8,220 state comparisons
  against the frozen math/worker reference, with all five candidate modes.
- 1,536 mixed groups and 3,840 supplied contexts per strategy; all three
  presets, default/custom seeds, batch counts 1..4 and zero-count no-op,
  immediate controls, horizons auto/32/80/144, eight palettes, null-worker
  fallback, and skewed splits through a persistent real host worker.
- Concurrent tiled render purity, full output guards, scene-arena guards and
  refusal of a one-byte-short arena. Worker dispatch counts are checked against
  the synchronous executor contract.

The LUT and masks live on the executing callback's stack. Each callback writes
only its disjoint column range. Scratch never enters the Scene object,
ProjectionWork or a shared buffer, and the synchronous executor joins before
the stack job can disappear. The original scene owns the same 101,376-byte
arena. The new code performs no per-frame heap allocation. Host-only work
counters are compiled out of normal and target builds; their factory rejects
worker mode, preventing counter races.

## What the host source-work audit says

The serial diagnostic samples 384 displayed-cache projections per preset and
strategy (two seeds, 192 mixed groups each, 960 supplied contexts). Across the
three presets, every strategy sees exactly 5,320,497 spans, 59,220,058 ordinary
pixels and 5,320,497 rim pixels. The audit excludes initialization projections.

| Strategy | Eligible spans | Fraction of all spans | Ordinary pixels served by LUT | Selector predicates, including table build and unchanged rim |
| --- | ---: | ---: | ---: | ---: |
| Direct control | 0 | 0% | 0 | 129,081,110 |
| LUT16 | 1,169,943 | 21.99% | 40,644,536 | 122,668,390 (4.97% fewer) |
| LUT32 | 487,316 | 9.16% | 25,563,401 | 109,142,532 (15.45% fewer) |
| LUT64 | 102,983 | 1.94% | 8,902,633 | 117,866,756 (8.69% fewer) |

This is a count of source predicates, **not instructions, time, FPS or a total
kernel reduction**. LUT16 builds more entries than pixels for every eligible
16..31-pixel span. LUT32 gives the best reduction in this particular audit,
but also adds table stores, indexed loads, setup and strategy tests. Masks
replace 118,440,116 ordinary scalar predicates with 118,440,116 bit reads plus
9,294,572 rotations; the unchanged rim still evaluates 10,640,994 predicates.
Unlike operations cannot be compared as if they cost the same. Actual LX6
code and hardware timing must decide whether either idea is worthwhile.

Raw per-preset counts and totals are retained as `work.csv` and
`work-summary.json` in the host evidence checkpoint. The helper checks every
mode has identical span, pixel and threshold populations.

## Real classic ESP32 compile evidence and negative result

The probe invokes the installed Xtensa ESP32 GCC directly at `-O3`,
`-fno-rtti`, `-fno-exceptions`, with the frozen real scene headers. It produces
ET_REL objects, full disassembly, symbol inventory, compiler dependency hashes
and `-fstack-usage` files. It does **not** link/install a complete image or
prove allocation, worker scheduling, cache behavior or speed on hardware.

| Resource | Unchanged reference | Five-mode candidate |
| --- | ---: | ---: |
| Scene arena | 101,376 B | 101,376 B |
| Target Scene object | 308 B | 312 B |
| Synchronous ProjectionWork | 20 B | 20 B |
| Object text | 12,327 B | 20,917 B |
| Object data / BSS | 0 / 0 B | 0 / 0 B |
| Column callback compiler static stack | 176 B | 208 B |
| `setHorizonRow` compiler static stack | 176 B | 208 B |
| `update` compiler static stack | 80 B | 224 B |
| `updateBatch` compiler static stack | 96 B | 240 B |

The runtime comparison code changes compiler inlining: the reference retains
a separate `project` method (192 B static frame), whereas candidate projection
is inlined into several entry points. These per-function values are neither
whole call-chain peaks nor physical stack high-water measurements. The object
text increase of 8,590 B is a meaningful cost and is **not** a final linked
image flash delta. This five-mode design may be too expensive for a small
gain. No speedup is claimed; preserve it as negative evidence if physical A/B
does not repay the overhead.

The first probe incorrectly required a separately named `projectRange` symbol.
GCC inlined it into the retained `projectColumns` callback. The failed check is
preserved in [target-001/NEGATIVE.md](evidence/target-001/NEGATIVE.md). The
corrected probe verifies `projectColumns`, `updateBatch`, `renderSpan` and the
factory without disabling inlining. ABI-size probe arrays are compile-time
extents only and are never linked or allocated.

## Reproduce and decide whether to integrate

From this directory, use Visual Studio CMake or another C++17 toolchain:

```powershell
python tools/make_candidate.py
cmake -S . -B build-fresh -G "Visual Studio 17 2022" -A x64
cmake --build build-fresh --config Release --parallel 3
python tools/qualify.py --build build-fresh --output evidence/host-fresh
python tools/target_probe.py --output evidence/target-fresh
```

The output paths must be fresh; old receipts are never overwritten. The
target probe requires the installed `toolchain-xtensa-esp32` and makes no
PlatformIO, port or hardware calls. Final file inventories are in
`evidence/provenance.json`.

For physical qualification, root should first add separately gated aliases
for the unchanged reference, candidate Direct control, LUT32 and Masks.
Then compare fixed N1/N4 with equal seeds, presets, controls, batch/prepare,
worker and transport, using the existing identity/raw/native gates and ABBA
order. Compare Direct to the frozen reference to expose strategy-dispatch and
inlining overhead before attributing gains to the LUT or masks. Add LUT16/64
only if the smaller trial justifies them. Follow with ordinary-clock traces,
all presets, full final native checks and compiler/physical memory margins.
No image, state or timing observation may occur inside a batch. Keep any
optimization off until all exactness, worker lifetime and tail tests pass.

The implementation is repository-derived; there is no new donor code. Preserve
the repository's existing license status and component notices on reuse.
