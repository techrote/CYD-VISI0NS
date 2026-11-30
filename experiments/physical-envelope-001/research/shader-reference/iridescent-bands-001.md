# IRIDESCENT-BANDS-001 — sparse chromatic carrier specimen

**Retrieval tags:** IRIDESCENT-BANDS-001, original OILSLICK-001, semantic
bitplanes, chromatic interference, sparse diagonal carriers, XOR highlight,
RGB565, preserved visual checkpoint.

This is the original PR #11 effect that the owner described on the physical
CYD as amazing while explicitly observing that it does not look like oil.
Its complete preserved source/image/screenshot identity is in
[IRIDESCENT-BANDS-001.md](../../IRIDESCENT-BANDS-001.md). Keep that checkpoint
when developing the separate CyberSand-inspired liquid shader.

## Model to reimplement

The background is a very dark native RGB565 procedural substrate. An integer
coordinate/hash warp controls sparse channel glows. Four full-screen packed
LSB-first semantic planes select ordered cheap pixel operations. Each 320x240
plane consumes 9,600 bytes; four consume 38,400 bytes plus allocation overhead.
They are structural controls, rather than colour surfaces or a reduction in
LCD transfer bytes.

The planes use different affine/hyperbolic carrier terms, per-layer phase
rates, coarse spatial hash perturbations and narrow modulo-64 coverage bands.
At each pixel apply active layers in ascending order:

| Layer | RGB565 operator |
|---|---|
| 0 | Add bounded R/G/B channel amounts 2/10/5 |
| 1 | Remap to `(B,2*R,G/2)` in 5/6/5-bit channel units |
| 2 | XOR packed pixel with `0x8010` |
| 3 | Multiply each channel by 3/4 with integer truncation |

Order matters because these operators do not commute. One/two/four layers
change the active operator set as well as coverage. Preserve this fact in
comparisons. Regenerating planes each frame produces the animated effect;
retaining planes while moving the substrate is a frozen-overlay lower bound.

Its visual fingerprint is sparse, fine, chromatic diagonal structure on a
very dark field. It has simple phase evolution and periodic hash changes. It
should not be described as liquid advection or the CyberSand marbled-oil model.

## Preserved reproduction and checks

Exact source commit: `c2d9183c42845cb127788174a73964df46a0aaf3`, retained by
tag `visual/iridescent-bands-001`. Source digest:
`37f5310c34dbdd1058d51bc478845dafadbc7354fb0c12f9412a642c9d18fdbb`.
The preserved O3 image SHA-256 is
`b2a452552b37367070d233aac6d08668613e153084e156ea3c1a99c13b7d8dae`.
Use `MODE 2`, `ROWS 8`, `DEMO oil`; `SNAP oil 17` captures its deterministic
reference. The retained 76,800-pixel physical LCD-GRAM frame equals the native
reference and has RGB565 SHA-256
`aec68470560b968be5b65f9aa31a17bd35ed746f399d1b633e722758f86c10c0`.

`tools/oil_check.cpp` tests independent channel operators, all RGB565 colours
and ordered mask combinations, full-frame/tile/crop parity and invalid inputs.
Preserve native colour representation: the kernel writes native RGB565, so
the display overload must interpret native data correctly. Passing that buffer
as already-swapped RGB565 changes its colours.
