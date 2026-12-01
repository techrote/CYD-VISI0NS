# CyberSand Smoke and Steam — rising vapour fields

**Retrieval tags:** CyberSand, Smoke, Steam, billowing smoke, vapor plumes,
advected noise, curled rims, soot motes, condensation glints, RGB565,
fixed-point-inspired port.

## Source and provenance

The source model is `godot/shaders/material_palette.gdshader` in the
`techrote/cybersand` repository, `flair == 34` for Smoke and `flair == 35` for
Steam. The reviewed local source snapshot is commit
`5ae183cf2bce98fe667801a7b609a586bfc274be`; its shader SHA-256 is
`f686ca416b5b011751ddd5d38a24824742d01cb8d489b46710ee1f1fbb2a09c1`. The
reviewed GitHub `main` shader blob was
`e6e44669ac248b103623d934497ab2a4756cb113`. The exact formulas below are a
summary for reimplementation; the donor repository remains read-only and no
shader source was copied into this port. Its `LICENSE_STATUS.md` records that
no public license has been selected for the original work.

The donor's finishes modulate a material's incoming RGBA colour and lifetime
condition inside a cellular world. The CYD specimen instead creates a complete
320x240 RGB565 presentation against a dark background. It does not emulate
alpha compositing with the world, cell lifetime, physical fluid advection,
temperature, or volume lighting. The palette, two-plume composition, integer
noise realization, and discrete RGB565 image are CYD interpretations.

## Donor equations

The shader's shared helpers are the arithmetic hash, cubic-smoothed value
noise, three-octave FBM, and a lattice-particle sampler. Its FBM weights are
0.55, 0.30, and 0.15, with unequal octave scales and offsets.

Smoke combines a slowly drifting `pixel/9` billow with a faster `pixel/4`
curl. The billow/curl mix is weighted 0.65/0.35 before a smooth wisp threshold.
The curl also selects a narrow illuminated band. At the shader level the body
darkens/translucently brightens with wisp density, and soot candidates move
upward through a 6-pixel lattice. A lifetime fade reduces the cell near
disappearance.

Steam uses a `pixel.x/6, pixel.y/5` FBM plume. Its horizontal coordinate is
warped by a vertical sine, and the plume rises at a faster phase than Smoke.
A `pixel/2.5` value-noise curl adds finer texture. Thin vapour receives a pale
highlight; sparse 7-pixel lattice particles provide animated condensation
glints. The cellular condition fades young plumes into the world.

## CYD interpretation

`src/material_vapour.cpp` samples two deterministic fields on a 2-pixel grid,
then bilinearly expands them directly into RGB565 tiles. Each grid point uses
two low-frequency warped FBM fields. The implementation uses integer hashed
value noise with cubic interpolation, so it is portable C++11 and produces a
different exact noise realization from Godot's floating-point arithmetic
hash. Time is an explicit nominal-30-Hz tick. Its domain phase wraps after
`2^24` ticks, about 6.47 days at 30 Hz; this bound also keeps octave-coordinate
multiplication defined in signed 32-bit arithmetic.

`DEMO smoke` is a rising, expanding dark plume. A slow asymmetric sway bends
its silhouette; correlated coarse and fine fields form soft billows, darker
cores, narrow cool-lit rims, and sparse drifting soot. `DEMO steam` uses two
slender independently swaying vapor columns, a higher curl frequency, a pale
blue-grey body, bright filament ridges, and rare moving condensation glints.
The pair deliberately has different composition and palette, not only a hue
change.

The cached two-channel field occupies 38,962 bytes; tick and selector add 5
bytes before linker padding. There is no allocation and no RGB framebuffer.
Field preparation and strip rendering belong to the same owner: the cached
field is mutable and concurrent prepare/render calls are unsupported. The
public API accepts any valid in-bounds crop or tile and reproduces the same
pixels as a full frame at the same tick.

## Native checks

From `experiments/physical-envelope-001` in WSL or a compatible C++17 host:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  src/material_vapour.cpp tools/material_vapour_check.cpp \
  -o /tmp/material_vapour_check
/tmp/material_vapour_check
```

The check pins full-frame FNV-1a hashes at ticks 0, 17, 255 and `UINT32_MAX`
for both materials. It also checks deterministic replay, changed output at
tick 60, uneven full-width tile equivalence, edge and interior crops, guard
words, invalid calls, names and the scratch-memory bound. These are host
correctness checks; they do not substitute for a target build or panel review.
