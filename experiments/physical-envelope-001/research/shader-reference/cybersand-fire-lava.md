# CyberSand Fire and Lava — thermal tongues and basalt seams

**Retrieval tags:** CyberSand fire, flame shader, lava shader, heat ramp,
ascending flame tongues, embers, crust plates, branching molten seams,
RGB565, classic ESP32, integer field.

## Provenance and scope

This reference interprets the Fire (`flair == 30`) and Lava (`flair == 31`)
branches of CyberSand's `godot/shaders/material_palette.gdshader`, with shared
`value_noise`, `fbm3`, `heat_ramp`, and `lattice_particle` helpers. The local
read-only donor snapshot is commit
`5ae183cf2bce98fe667801a7b609a586bfc274be`; its shader SHA-256 is
`f686ca416b5b011751ddd5d38a24824742d01cb8d489b46710ee1f1fbb2a09c1`. Fire and
Lava start near lines 1378 and 1393 in that snapshot. The oil reference card
documents the shared hash and smooth value-noise construction.

CyberSand's `LICENSE_STATUS.md` says that no public license has been selected
for original work. The CYD kernel is an independent, owner-directed
reimplementation of the appearance ideas. No donor shader code is copied into
the firmware; the donor repository remains read-only. Preserve this boundary
in any later redistribution or integration.

The donor shader shades a simulation cell/material with incoming condition,
material identity, transparency and surrounding renderer state. This isolated
fullscreen CYD specimen has no sand simulation or material condition. It
turns the material appearance into a self-contained animated field. It does
not model combustion, heat transfer, lava rheology or physical light.

## Donor model fingerprint

Fire combines upward-moving, horizontally compressed FBM tongues with a
second shear field. The resulting heat feeds a dark-red-to-yellow-white ramp.
Sparse lattice sparks move upward and flicker independently. The important
shape cue is uneven taper and curled tongues, with black negative space between
them; a uniform scrolling stripe field loses that character.

Lava combines a slower plate field and a faster churn field. Narrow contours
near a plate-field isovalue glow as seams. A subset of regions becomes dark,
rough crust, while occasional lattice pops flash pale gold. The `glass`
material variant additionally uses condition and a warmer palette; that
condition-dependent path is absent from the standalone specimen.

The source equations, expressed compactly, are:

```text
fire_tongue = FBM(pixel.x/4, pixel.y/2.6 + 3.4*t)
fire_shear  = N(pixel.x/2 + 0.7*t, pixel.y/5 + 2.1*t)
fire_heat   = clamp(condition*0.78
                    + (fire_tongue-0.5)*0.95
                    + (fire_shear-0.5)*0.25, 0, 1)

lava_plates = FBM(pixel/6.5 + (0.35*t, 0.12*t)*0.15)
lava_seams  = 1 - smoothstep(0, 0.06, abs(lava_plates-0.5))
lava_churn  = FBM(pixel/3.5 - (0.35*t, 0.12*t)*0.4 + 11)
lava_heat   = clamp(0.48 + (lava_churn-0.5)*0.7 + lava_seams*0.45, 0, 1)
lava_crust  = smoothstep(0.56, 0.68, lava_plates) * (1-lava_seams)
```

The donor shader also uses a five-pixel lattice for animated sparks, seven-
pixel cells for lava pops, and a shared heat ramp. Its surrounding palette,
alpha, neighbouring cells, material condition and later lighting passes are
outside this port.

## CYD implementation

`src/material_thermal.cpp` exports two effects through
`src/material_thermal.h`: effect 0 `fire`, effect 1 `lava`. Both directly
produce 320x240 RGB565. The nominal timebase is 30 ticks/second. A deterministic
integer hash, Q8 smooth value noise, three weighted octaves, and a bounded
1000-second phase window keep captures reproducible across host and Xtensa
builds. A two-plane 81x61 scalar grid is prepared once per tick/effect, then
expanded by bilinear scalar interpolation into the caller's output strip.
There is no dynamic allocation and no RGB framebuffer. The reported scalar
grid reservation is 9,882 bytes (2 x 81 x 61); target stack, driver buffers and
application state are separate.

The Fire interpretation adds a low-frequency horizontal bend to the field,
uses its edge to taper the flame from a broad hot base to narrow licks, and
mixes a faster rising detail field into the heat ramp. Sparse stable hashed
embers drift upward without a particle list.

The Lava interpretation gives the plate mask a broad 27-pixel field weighted
72% with 28% finer warped structure. A second field churns at a different
speed. The 128-level plate contour becomes a narrow bright seam; the high
plate regions become rough dark basalt. Deterministic, phase-gated pin glints
stand in for short bubble pops.

Preparation/render calls have one owner and must not overlap. Rendering
auto-prepares after a tick/effect change, so callers may submit arbitrary
strips after one `prepareThermalFx` call. Crop coordinates are absolute and
crop/tile pixels must equal the corresponding full-frame pixels. The two
presets' exact integer realization is intentionally independent from the
donor's floating-point hash and is pinned by native RGB565 frame hashes.

## Native checks and hashes

From `experiments/physical-envelope-001`, with WSL g++:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  src/material_thermal.cpp tools/material_thermal_check.cpp \
  -o /tmp/material_thermal_check
/tmp/material_thermal_check
```

The checker verifies pinned full-frame hashes at ticks 0, 1, 17, 255, 1536
and `0xffffffff`; full frame versus 4/8/12/16-row strips; a 31x13 crop;
deterministic replay after effect/tick changes; animation and effect
distinction; invalid-input guards; and the scalar-grid footprint. The hashes
are FNV-1a over low then high RGB565 bytes:

| Effect | tick 0 | tick 1 | tick 17 | tick 255 | tick 1536 | tick `ffffffff` |
|---|---:|---:|---:|---:|---:|---:|
| Fire | `9ced86a5` | `9f20a91d` | `4d7cb600` | `e81b640b` | `d4790806` | `fc12b8a3` |
| Lava | `3bcbb21c` | `c44c61aa` | `767302ec` | `e96b0c6d` | `302fccd9` | `4033231a` |

The native sanitizer run passes for the current source. This establishes
deterministic host correctness and tile equivalence only. It is not a target
build, LCD capture, frame-rate measurement or visual acceptance result. The
4-pixel reconstruction grid can soften small sparks and angularly quantize
thin curves; board audition should decide whether either effect needs a finer
grid or a separate pixel-scale detail pass.
