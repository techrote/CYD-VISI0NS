# CyberSand organic and surface finishes — eight CYD studies

**Retrieval tags:** CyberSand foam, powder, ice, wet stone, wet asphalt, rust,
plant, fungus, mite, mycelium, RGB565, classic ESP32, procedural material.

## Donor provenance and limits

These scenes interpret the appearance branches in CyberSand's
`godot/shaders/material_palette.gdshader`: Foam flair 36, Powder 33, Ice 38,
Wet Asphalt/Cobblestone 45, Rust 17, Plant 47, Fungus 48, and Mite 49. The
read-only source snapshot is commit
`5ae183cf2bce98fe667801a7b609a586bfc274be`; shader SHA-256
`f686ca416b5b011751ddd5d38a24824742d01cb8d489b46710ee1f1fbb2a09c1`.
The source repository's `LICENSE_STATUS.md` says no public license has been
selected. This local, owner-directed work implements new equations and scene
geometry; it copies no shader source and makes no donor changes.

The donor shader shades one material in a surrounding simulated cellular
world, with input colour, lifetime/condition, material identity and later
lighting. This specimen instead creates complete opaque 320x240 RGB565 scenes.
It does not reproduce cell life, transparent compositing, sand/material
conditions, collision state, illumination, or physical chemistry. Its hash
and procedural colour fields are deterministic approximations for a 30 Hz
presentation tick.

## Scene models

All eight effects use a two-channel, cubic-smoothed integer value-noise field
on an 81x61 grid (4-pixel spacing). Two differently oriented and time-shifted
FBM layers are warped in fixed point, then bilinearly expanded. That common
substrate is only a light/shading source; each material has separate geometry
and palette:

| ID | Name | CYD interpretation |
|---:|---|---|
| 0 | `foam` | Jittered bubble cells drift upward. Their rims, offset nested bubbles and upper-left glints turn the field into a wet cluster of bubbles. |
| 1 | `powder` | Brown/granular clusters use coarse-cell variation, overlapping facet bands, pitted grains and sparse travelling glints. |
| 2 | `ice` | Staggered 32x28 crystal plates split into blue facets. Edges and interior cracks catch cyan light; narrow phase-shifted sweeps produce occasional white glints. |
| 3 | `wet-stone` | Offset rows of dark cobbles have mortar joints, field-driven wet shading and short slanted rain reflections pooled on stone faces. |
| 4 | `rust` | Broad orange oxide islands cross a dark substrate. Near-contours form plate boundaries, darker pitting, variable downward streaks and diagonal micro-cracks break the surface. |
| 5 | `plant` | Three gently swaying vertical vines carry alternating large and small tapered leaves, midribs, stem nodes and occasional motes. |
| 6 | `fungus` | Three pale cap-and-stem bodies rise from a muted violet/brown substrate; a fine mycelial web and timed magenta pulse carry low-light detail. |
| 7 | `mite` | One central segmented arthropod has a moving interference palette over its chitin, a dark dorsal stripe, six bent legs, paired antennae and two bright eyes. |

The code is in `src/material_nature.{h,cpp}`. Effect IDs above are stable for
this specimen. Native full-frame FNV-1a hashes use low then high bytes of
RGB565LE and are pinned at one representative tick per effect:

| Name | Tick | FNV-1a |
|---|---:|---:|
| foam | 17 | `7eb39b29` |
| powder | 43 | `0398887c` |
| ice | 61 | `d65eb5aa` |
| wet-stone | 83 | `db585f62` |
| rust | 127 | `34d2c15b` |
| plant | 211 | `a235c18f` |
| fungus | 257 | `d71f2752` |
| mite | 293 | `75f7b754` |

The two 81x61 byte fields plus cache metadata reserve 9,888 bytes, all static.
There is no full-frame framebuffer or heap allocation inside the kernel.
`prepareNatureFx` and render calls share one mutable cache and therefore have
one owner. Rendering accepts absolute-coordinate crops or strips and must
match a full-frame render at the same tick. Presentation phases are reduced to
bounded unsigned modular values before arithmetic; native tests exercise
maximum unsigned tick handling without signed overflow.

## Native checks and preview

From `experiments/physical-envelope-001` in WSL Ubuntu 24.04:

```sh
g++ -std=c++11 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined \
  -fno-omit-frame-pointer src/material_nature.cpp tools/material_nature_check.cpp \
  -o /tmp/material_nature_check
/tmp/material_nature_check
```

Run the same command with `-O3` to compare compiler profiles. The check freezes
the hashes above and exercises deterministic replay, a 31-tick motion change,
effect distinction, 7/12/16-row strips, an uneven crop, guards, invalid inputs,
names, and the 32 KiB state ceiling. `material_nature_check <prefix>` writes
eight optional P6 PPM samples to `<prefix>-<effect>.ppm` for visual review.

These are host outputs, not LCD readbacks or physical qualification. Field
quality on the CYD, frame cadence, memory after driver initialization, and
long-run transition stability require the parent material-gallery build and
COM28 campaign.
