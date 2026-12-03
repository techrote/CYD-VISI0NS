# Optical illusion scene laboratory

This folder contains **18 native 320×240 visual scenes** for
the classic ESP32 CYD. The scenes are standalone RGB565 computation kernels;
they do not include a display driver, application loop, overlays, scaling,
networking, or audio. Each pack has its own host oracle, previews, and classic
ESP32 compile evidence.

**Qualification status:** host oracles and the corrected O2/O3 target builds
pass. The native 320×240 audition firmware has now physically run all 12 scenes
on COM28. The owner reports that the tour looks fine. Three 120-frame fixed
control repeats passed heap integrity for every scene. Eleven scenes delivered
at least 30 fps at the rate implied by frame p95; Radial Sequence delivered
24.67 fps. Per-scene evidence is in
[the qualification report](../evidence/optical-illusion-lab-001/physical-qualification-20261202T233008Z/REPORT.md).

Those physical results apply only to the earlier 12-scene application. The
new 18-scene audition image adds six shader-style textures and is now flashed
and timed on COM28. Two of six shaders exceed 24 fps in the first three-repeat
O3 run; four need more optimization. The 24 fps class was met by all 12 prior
scenes, while 30 fps was met by 11. An exact-output optional
38.4 KB radial phase map passes a 691,200-pixel host comparison; its matched
physical reference/table A/B remains pending. The exact old application was
read back and preserved before preparing the combined image at
`../evidence/optical-illusion-lab-001/firmware-o3-pre-radial-001.bin`.
Source-level work estimates are not FPS measurements.

## Scene index

| Scene | Pack | Mechanism | Renderer entry point |
|---|---|---|---|
| Café Wall | [geometric](geometric/README.md) | Staggered high-contrast tiles create apparent slanted mortar rows; strength can shift the tile phase. | `illusion_geometry::renderRows` |
| Zöllner | [geometric](geometric/README.md) | Alternating oblique hatches distort the apparent direction of parallel guides. | `illusion_geometry::renderRows` |
| Poggendorff | [geometric](geometric/README.md) | A tilted slab occludes two straight diagonals and changes their apparent alignment. | `illusion_geometry::renderRows` |
| Moiré bitplanes | [geometric](geometric/README.md) | Two packed binary gratings create broad interference envelopes; animated phase returns to the base frame at both cycle ends. | `illusion_geometry::renderRows` |
| Luminance drift | [motion](motion/README.md) | A four-level asymmetric luminance ramp drifts slowly to evoke peripheral motion. | `cyd_motion::renderRect` |
| Radial sequence | [motion](motion/README.md) | Ordered luminance bands in angular/radial coordinates create a rotating-snakes-style field. | `cyd_motion::renderRect` |
| Counterphase Moiré | [motion](motion/README.md) | Opposed diagonal carriers move through one another and shift their low-frequency beat envelope. | `cyd_motion::renderRect` |
| Café Wall shear | [motion](motion/README.md) | Antialiased Q4 tile translation makes the staggered mortar field move smoothly. | `cyd_motion::renderRect` |
| Invert mix | [contrast-inversion](contrast-inversion/README.md) | A parameterized grayscale carrier smoothly blends from source luminance through mid-gray to its complement. | `contrast_inversion::renderRow` |
| Scintillating grid | [contrast-inversion](contrast-inversion/README.md) | Stable white junction disks on gray rails and a black field can appear to darken or disappear peripherally. | `contrast_inversion::renderRow` |
| Simultaneous contrast | [contrast-inversion](contrast-inversion/README.md) | Identical gray targets sit directly on dark and light surrounds. | `contrast_inversion::renderRow` |
| Cornsweet edge | [contrast-inversion](contrast-inversion/README.md) | Opposed narrow luminance ramps make broad regions of equal pixel value appear different. | `contrast_inversion::renderRow` |
| Silk Flow | [shader textures](shader-textures/README.md) | Smooth layered ribbon currents with cyclic palette control. | `cyd_shader_flow::renderRect` |
| Braided Currents | [shader textures](shader-textures/README.md) | Interlocking directional streams create a woven interference field. | `cyd_shader_flow::renderRect` |
| Pool Caustics | [shader textures](shader-textures/README.md) | Moving caustic light bands create a luminous water surface. | `shader_caustics::renderRect` |
| Turbulent Marble | [shader textures](shader-textures/README.md) | Warped contour bands form a colored liquid-stone field. | `shader_caustics::renderRect` |
| Liquid Crystal | [shader textures](shader-textures/README.md) | Fine layered color fringes shift through a liquid-crystal interference pattern. | `shader_textures::renderRows` |
| Thin-Film Moiré | [shader textures](shader-textures/README.md) | Crossing low-cost interference bands create a hue-rich film pattern. | `shader_textures::renderRows` |

The two Café Wall variants and two Moiré variants are deliberately separate
implementations, useful for comparing discrete geometry against smoothly
translated geometry and binary-plane beats against counterphase carrier beats.

## Buffer and control notes

The standalone pack APIs avoid dynamic allocation and can render without a full
153,600-byte framebuffer. A single RGB565 row is 640 bytes; eight rows are
5,120 bytes. The preferred entry points render strips or rectangles into
caller-owned memory so the display transfer can consume that memory directly.

The kernel control structures remain pack-specific. The separate audition
firmware adapts them to one serial protocol:

- `geometric::Params` uses `strength` as the selected base. `Augment` moves
  from that base toward full strength; `Cancel` moves toward zero. Its 0–255
  phase returns to the base at both ends of the cycle.
- `contrast_inversion::Controls` uses `strength` as the animation endpoint.
  Its `Static`, `Augment`, and `Cancel` modes share a smoothed 0–511 phase.
  `InvertMix` interprets the effective strength as the exact mix between
  `Y` and `255-Y`.
- `cyd_motion::Controls` uses `strength`, `cancel`, and `speed`; the caller
  supplies a frame counter. `cancel=255` returns the field to neutral gray.

The combined audition adapter is implemented in
[`firmware/src/main.cpp`](firmware/src/main.cpp). It normalizes phase steps for
the three shader families and defines shader cancellation as amplitude scaling,
since some kernels retain a dark or colored base at zero amplitude. The library
APIs themselves remain independent; hold all controls fixed when measuring one.

## Reproduction and next qualification

Each pack README records the exact host-check and preview command, target
compiler details, memory model, hashes, and qualification caveats. Previews are
host-rendered at native dimensions; they are not LCD captures. The combined
audition firmware and its controller are documented in
[firmware/README.md](firmware/README.md); the O2/O3 binaries and source
provenance are packaged under
`experiments/physical-envelope-001/evidence/optical-illusion-lab-001/`.
The O3 image is physically installed and completed three 120-frame cohorts for
the original twelve scenes and the six shader scenes. Results and raw evidence
are summarized in
[`../evidence/optical-illusion-lab-001/SHADER-CAMPAIGN-001.md`](../evidence/optical-illusion-lab-001/SHADER-CAMPAIGN-001.md).
Two shaders exceed 24 fps; four are being optimized with exact-output
approaches. The next hardware pass will compare an optimized candidate,
complete human visual review, and run sustained stability checks. Rates are
frame-service bounds, not FPS percentiles. Remaining issues are recorded in
[REVIEW-001.md](REVIEW-001.md) and
[firmware/FIRMWARE-REVIEW-002.md](firmware/FIRMWARE-REVIEW-002.md).
