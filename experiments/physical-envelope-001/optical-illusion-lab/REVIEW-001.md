# Optical illusion pack cross-review

Review scope: the 12 host-rendered kernels in `geometric/`, `motion/`, and
`contrast-inversion/`. Each author reviewed one other pack; the authors then
fixed their own findings in isolated folders. The review found several issues
worth correcting before hardware audition.

## Corrections completed

- **Geometric Moiré endpoints:** the second binary plane previously drifted
  between phase 0 and phase 255 even though strength returned to its base.
  Carrier offset now uses the zero-at-both-ends envelope; the host oracle
  checks exact base-frame equality for both augment and cancel motion.
- **Café Wall wrap:** the animated motion version previously wrapped after
  20 pixels although its alternating tiles repeat every 40 pixels. Its Q4
  phase now wraps at 640 units; the oracle checks the half-period differs and
  the full period matches exactly.
- **Radial sequence geometry:** the angle approximation previously folded
  within alternate octants. The corrected slope bucket covers every quadrant;
  the oracle checks all buckets, axes, diagonals, and fourfold symmetry.
- **Simultaneous contrast:** an extra outline around each target weakened the
  direct surround comparison. Targets are now unoutlined, identical gray
  squares on distinct luminance fields, with exact boundary assertions.
- **Motion renderer parity:** the motion pack now compares its actual C++
  renderer to the independent Python oracle over 31 full frames (2,380,800
  pixels) plus 20 pixel probes.
- **Reproducible controls and checks:** the motion pack documents
  `renderRect` as the efficient integration API and `renderPixel` as a probe
  helper. Pillow is needed only for PNG output, not for `python -S` host checks.
- **Timing and build provenance:** geometric phase timing now states 16 seconds
  per half-cycle / 32 seconds per cycle at the example step rate. The contrast
  pack records the reproduced 6,244-byte LX6 O3 relocatable object and exact
  compiler invocation.

## Remaining performance questions

- Zöllner's fixed-modulus distance calculations remain the likely geometric
  compute hotspot. Its source estimate is not a measured cost; time it on the
  CYD before using it in a high-FPS scene.
- The motion radial scene still uses a table-based angle approximation; its
  newly corrected output should be visually auditioned and timed on hardware.
- The three control APIs intentionally remain pack-specific. A future firmware
  adapter must map their phase ranges, strength semantics, and motion modes.

## Validation boundary

The subagents report passing host oracles and warning-free classic ESP32
Xtensa compile checks for their respective packs. The motion C++/Python
pixel-comparison and `python -S` portability checks also pass. Object sizes are
unlinked translation-unit sizes and operation counts are source estimates.

No optical-illusion pack was flashed or measured on the CYD during this review.
Do not assign these kernels a physical FPS class until the integration image
is measured at the actual CPU/LCD clocks and its native RGB565 output is
visually checked on the panel.
