# Exact row-invariant glow preparation prototype

This isolated, default-off candidate follows the corrected16-bit packed source
61fb96ce. No target timing, firmware install or performance gain is claimed.
The earlier source0b Radiance ABBA is a separate closed physical experiment.

`VISIONS_RADIANCE_GLOW_PRECALC` changes lighting preparation only. For each
cache column and each of four planes, world-space X/Y, density sample, phase,
filament, striation and pulse are constant across the40 cache rows. Prepare
those terms once, then evaluate the original height-dependent envelope and
channel arithmetic for each row. Keep each cell's original four-layer
saturating prefix order; transpose only independent cache-cell writes.

The candidate retains the original `glow()` and row-major loop when the flag
is off. It uses four temporary contexts, each at most16 bytes by static
assertion, with no persistent buffer or arena increase. Stack/frame size and
the cost of strided cache writes require actual compiler/target evidence.
It may do more early arithmetic for columns whose rows all fail the original
height gate; that is a competing cost to preserve in measurements.

Narrowed context fields are exact over their source domains: density0..255;
filament -1..255 (the sine minimum matters); bounded striation/pulse; datum
within the terrain's small integer height range. Phase retains uint32 wrap.
The original signed divisions, height gate3..186, all height-dependent world4
oscillators, and final rounding/clamping remain in their original order.

Two target environments separate this change from packed reconstruction:
`cyd-serial-ota-pr-scenes-radglow` extends current exact-combined; the separate
`cyd-serial-ota-pr-scenes-radpacked-glow` adds it to packed. All default paths
remain unchanged. Native CMake option has the same name and defaults OFF.

Before any target build/install, require a clean committed source, independent
code/domain review, all2016 whole-scene RGB565/state/audit comparisons against
the frozen reference over seeds, parameters, horizons, batch and worker paths,
plus focused Radiance tests. Preserve failed proof attempts. Target resource
and performance qualification must compare same-source flag-off controls and
capture actual image/source hashes, first-frame/VALID and return evidence.
