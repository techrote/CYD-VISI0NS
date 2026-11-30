# OILSLICK-001 — semantic-bitplane iridescence

Draft/HOLD experiment derived from PHYSICAL-ENVELOPE-001.

## Intent
Approximate the dark, sparse iridescent character of CyberSand oil using a cheap local base field plus 1/2/4 packed 1bpp modifier planes. This is deliberately not a claim of physically correct thin-film interference.

## Pipeline
1. Generate a low-luminance blue/black warped RGB565 substrate.
2. Generate sparse independently phased packed masks (9,600 bytes each).
3. Apply ordered cyan/green lift, channel permutation, highlight inversion and attenuation.
4. Present through the existing tiled LCD path once integrated into the command harness.

The four-plane structural state is 38,400 bytes. The experiment keeps generation and application separable so physical runs can report their costs independently.

## Qualification boundary
Current checkpoint supplies deterministic kernels, firmware compilation inclusion and a native smoke checker. It does not yet claim physical CYD appearance, FPS, CyberSand shader equivalence, or owner visual acceptance.

Native check example:
`g++ -std=c++17 -O2 src/oil_kernels.cpp tools/oil_check.cpp -o oil_check && ./oil_check`

Next checkpoint: expose OILCHECK/OILFRAMES/OILSTRESS and OIL demo commands in the physical lab, then record GRAM readback and timing at 1/2/4 planes.
