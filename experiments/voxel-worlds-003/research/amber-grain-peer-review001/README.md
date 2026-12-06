# Amber grain 001: independent peer review

**PASS under the documented software/compiler scope. No source-review blocker
or required candidate fix found.** Frozen candidate/shared source, prior
receipts and ports were untouched. Output is confined to this review folder;
no PlatformIO or hardware operation was performed.

## Independently replayed evidence

- All 108 frozen inventory files match tree
  `aaaafa7de5d62530cc403ca7ed160c05fd3ab740f0de5fbdb9b88e9ade92d876`.
- A fresh separate MSVC Release build passes 1,054,392 selector/rotation cases,
  1,536 groups / 3,840 supplied contexts per strategy, 8,220 state comparisons
  and 1,560 guarded complete native RGB565 comparisons.
- All 15 fresh source-work rows and recomputed mode totals match retained
  host002 CSV/summary. Predicates, bit reads, rotations, stores and setup remain
  separate work; they are not interchangeable cycles.
- The real generator ran only on a copied frozen tree in this folder.
  Candidate, reference and generation receipt are byte-identical to the
  author's originals. No generator wrote the frozen source folder.
- Target dependency hashes, optimized symbol roots and candidate/reference ELF
  headers were checked. Both are 32-bit little-endian Xtensa ET_REL, machine 94,
  entry 0. The optimized `projectColumns` callback survives; absence of a
  separately named inlined `projectRange` does not mean projection is absent.

Provenance limit: the retained `-MMD` files bind **13 non-system/local inputs**.
They do not hash the compiler binary or standard/system toolchain headers;
the receipt separately records GCC version text. The tool comment claiming a
full dependency set including toolchain headers is broader than those bytes.
This is not a selector-correctness blocker. For a future full-image checkpoint,
record compiler/package hashes and system dependencies, or label that narrower
scope explicitly. Preserve the frozen 108-file receipt rather than rewriting it.

[Raw build/execution commands and output](commands.jsonl), [fresh host result](result.json)
and [independent replay/check bindings](checks.json) retain commands and hashes.
Build and copied-generator trees are ignored scratch, with relevant artifacts
bound by receipts. One reviewer CSV attempt iterated text characters rather
than lines; the corrected StringIO comparison matches all 15 rows. It was not
a candidate failure and is recorded in checks.

## Contracts reviewed

| Area | Finding |
| --- | --- |
| Signed phases | Unsigned residues match the widened mathematical-modulo oracle through negative phases/q and signed extremes. Helper extremes do not expand the unchanged engine's bounded signed-arithmetic domain. |
| Masks/rotation | Periods 16/32 combine into 32 states. Right-rotated masks and `(-q)&31` select the original shades; shift-zero returns directly, avoiding a shift by 32. |
| Quotient/rim | Truncating initialization and negative-remainder recurrence remain unchanged. Ordinary pixels use preclamped shades; final rim still clamps **raw shade plus rim**. Zero ordinary-length spans do not read uninitialized scratch. |
| Worker ownership | LUT 32 B / masks 8 B are local to each column callback. Immutable inputs are shared; columns/output bytes are disjoint. Executor join precedes stack job expiry; no asynchronous borrowing or new per-frame heap allocation appears. |
| Work audit | Diagnostic factory rejects worker=true, preventing shared counter races. Initialization projections are excluded. Source counts describe this workload, not target cycles/FPS. |
| Compiler scope | Object 308→312 B, callback static frame 176→208 B and text 12,327→20,917 B are compile observations. The five-mode  +8,590 B text cost is significant but not a final linked flash delta. Static frames are not whole-call peaks or physical HWM. |
| Qualification | Candidate dispatch/inlining may cost more than savings. Compare candidate Direct with frozen reference before attributing gains to LUT32/Masks. No target admission, scheduling, bandwidth, cadence or endurance follows from this review. |

## Remaining integration gates

Keep the specimen isolated/default off. Future firmware needs honest
reference/Direct/LUT32/Masks aliases and preserved model/seed/preset/palette/
params/horizon/compute/batch/prepare/transport metadata. Root must rebuild and
qualify the complete fingerprinted image, actual resource admission, stack
watermarks and interval tails, then compare fixed N1/N4 and ordinary traces.
Keep LUT16/64 optional until the smaller study justifies them. This review
implies no physical execution, speedup or visual-quality change.
