# Optics exact and approximate optimization experiments

This directory contains isolated alternatives for the two optics renderers.
Production optics/shader_textures.cpp and .h are unchanged. No variant was
flashed or measured on the CYD.

The exact comparison uses the independent Python RGB565 oracle at native
320x240 coordinates. Expected fixture buffers are generated under build/host/fixtures before each run; the small hash manifest and CSV are retained.

## Exact-output comparison

| Candidate | Exact output | Xtensa O2 loadable sections | Xtensa O3 loadable sections | Result |
|---|---:|---:|---:|---|
| Quarter-wave baseline | reference | 3,760 B | 3,808 B | Current source |
| Full signed sine LUT | yes | 2,794 B | 2,786 B | Best exact candidate; adds 192 B .rodata, removes much more .text |
| Exact rounded /255 | yes | 3,746 B | 3,862 B | 14 B smaller at O2; 54 B larger at O3 |
| Narrow temporal phase product | yes | 3,770 B | 3,818 B | 10 B larger at both levels |
| Full sine + exact /255 | yes | 2,826 B | 2,936 B | Larger than full sine alone |
| Full sine + narrow phase | yes | 2,798 B | 2,790 B | Adds 4 B over full sine alone |

The host check passed 584 oracle fixtures against six exact C++ renderers
(3,504 full-buffer comparisons). It covers both effects, ordinary full frames,
identical-control freeze pairs, speed 8/9/255 clamp controls, complete phase
wraps, amount-zero dark-base frames, hue endpoints 0 and 255, every single-row
ROI, and additional strip boundaries. Every RGB565 pixel is compared. See
build/host/host-comparison.json and build/host/fixtures/fixture-manifest.json.

The rounded division identity is exhaustively checked over every input
0..65152, the HSV numerator range:
floor(n/255) == (n + 1 + (n >> 8)) >> 8.
Xtensa section sizes do not support adopting it: it saves only 14 text bytes
at O2 and adds 54 bytes at O3. Narrowing the phase product modulo 1024 is also
exact, but adds 10 bytes of text at both levels. The phase is computed once per
frame, so neither arithmetic change looks useful.

“Loadable sections” is .literal + .text + .data + .rodata + .xt.lit + .bss
from standalone Xtensa objects. This is not a linked application-size
prediction. Object sizes include non-loadable metadata. Per-object hashes,
sections, compiler version, and warnings are in
build/xtensa/xtensa-build-manifest.json. All baseline and candidate sources
compiled warning-clean at Xtensa O2 and O3.

## Optional visual tradeoffs

The full signed sine table is byte-identical to production and is the clear
first target for physical comparison. It expands the constant wave table from
64 to 256 bytes, replacing quadrant/mirror selection with one indexed load.
The change to the real hardware frame time remains unknown.

Three optional kernels alter the image while removing one or two sine lookups
per pixel. They are candidates for human review, not accepted replacements:

| Effect | Candidate | Native-size sampled comparison | Host O2 relative speed | Host O3 relative speed | Assessment |
|---|---|---|---:|---:|---|
| Liquid Crystal | Pruned warp | Mean RGB-channel delta 45–46; broad smooth diagonal bands replace much of the rounded macrotexture | 1.27x | 1.43x | Fast, but appearance is materially simpler |
| Thin-Film Moire | Pruned ripple | Mean delta 17–19; layered diagonal interference and macro hue remain recognizable | 1.15x | 1.15x | Closest visual alternative; modest host gain |
| Thin-Film Moire | Turbulence reused as bend+ripple (5 sine calls) | Mean delta 46–57; flowing wave field, with less fine interference | 1.19x | 1.19x | Stronger optional reinterpretation; human review needed |
| Liquid Crystal | Reused macro | Mean delta 49–52; independent macro envelope is lost | 0.97x | 1.06x | Not recommended |
| Thin-Film Moire | Reused macro | Mean delta 45–51; chromatic layout changes strongly | 0.98x | 1.04x | Not recommended |

Visual stats are diagnostics, not perceptual scores. RGB-channel differences do
not determine whether a human finds an image acceptable. All candidates changed across the wide phase samples. Adjacent-frame change
fraction and mean color deltas are recorded separately below; these do not verify
perceptual smoothness at display rate.

Native 320x240 reference and candidate PNGs, raw RGB565 frame dumps, hashes,
temporal change fractions, and per-frame differences are under
build/approx/. The previews contain no overlays and are not scaled. Adjacent
frames 0→1→2→3→4 at speed 4 change 97% of pixels in the five-sine
Thin-Film variant (mean channel step about 22), versus 98% and about 29
for the reference; this indicates animated phase progression, not a
perceptual smoothness verdict. Human acceptance is NOT_REVIEWED.

## Host timing only

The reproducible host-only full-frame measurements are in
build/host-bench/host-timing-report.json with raw nine-batch CSVs. Selected
medians, in microseconds per 320x240 frame:

| Effect | Kernel | Host O2 | Host O3 |
|---|---|---:|---:|
| Liquid Crystal | Baseline | 1,579.9 | 1,555.4 |
| Liquid Crystal | Full sine | 887.6 | 930.3 |
| Liquid Crystal | Pruned warp | 1,246.6 | 1,084.2 |
| Thin-Film Moire | Baseline | 2,446.7 | 2,442.2 |
| Thin-Film Moire | Full sine | 1,384.8 | 1,381.9 |
| Thin-Film Moire | Pruned ripple | 2,135.3 | 2,129.6 |
| Thin-Film Moire | Five-sine turbulence reuse | 2,055.9 | 2,044.9 |

These times describe this desktop host and clang build only. They are not
ESP32 cycle counts, FPS estimates, or evidence of device performance.
The exact div255 and phase variants showed only about 1.0–1.05x relative host
changes, consistent with deferring them.

## Ranking and integration

1. Test full sine LUT first for both effects. It is byte-exact, warning-clean,
   and has the strongest host timing and Xtensa object-section results. The
   192-byte table increase is already included in the section totals.
2. For Thin-Film Moire, audition pruned ripple only if a separately selectable
   quality tradeoff is acceptable. Its host gain is modest and still requires
   CYD timing and visual review.
3. Keep Liquid Crystal on the exact renderer unless the visually simpler
   pruned-warp preview is explicitly preferred.
4. Do not integrate exact div255, phase narrowing, or either macro-reuse
   variant based on current evidence.

For a candidate firmware, compile only the selected generated source and call
its matching renderRows function using the existing Effect, Controls, native
row buffer, and frame. candidate_api.h contains declarations. For an exact
test, link generated/variant_full_sine.cpp and call
optics_full_sine::renderRows(...). For the stronger Thin-Film audition, link
generated/variant_thinfilm_turbulence_reuse.cpp and call
optics_thinfilm_turbulence_reuse::renderRows(...). The closer but slower
alternative is generated/variant_pruned_warp_ripple.cpp via
optics_pruned_warp_ripple::renderRows(...). Leave the production
shader_textures::renderRows available as the quality reference and keep the
candidate selectable at build time. These sources do not provide display
transport or UI. No firmware main.cpp or production renderer change is part
of this experiment.

## Reproduction

Run from this directory:

python .\generate_variants.py
python .\run_exact_ab.py
python .\target_build.py
python .\analyze_approximation.py
python .\run_host_bench.py

The exact host and Xtensa checks do not need Pillow. Pillow is imported only
to write optional native-size PNG previews. Generator, source, object, fixture,
binary-frame, and preview hashes are recorded in manifests.
