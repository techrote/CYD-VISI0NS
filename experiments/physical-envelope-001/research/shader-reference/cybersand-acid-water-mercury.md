# CyberSand-inspired acid, water, and mercury

**Retrieval tags:** acid shader, water caustics, mercury shader, RGB565,
procedural liquid, fixed-point noise, bubbles, reflection bands.

## Provenance and scope

The visual references are CyberSand's `godot/shaders/material_palette.gdshader`
appearance branches for Water (`flair == 29`), Acid/Sludge (`flair == 39`),
and Mercury (`flair == 40`). In the pinned local CyberSand snapshot
`EXPLORE-001-5ae183cf`, the corresponding flair/material mapping is in
`godot/scripts/material_appearance_lut.gd`. Source commit and shader digest
are recorded by the oil card: commit
`5ae183cf2bce98fe667801a7b609a586bfc274be`, SHA-256
`f686ca416b5b011751ddd5d38a24824742d01cb8d489b46710ee1f1fbb2a09c1`.
The current upstream `main` URL is mutable; the snapshot identifiers above
refer to the reviewed local source.

CyberSand's `LICENSE_STATUS.md` says no public license has been selected for
its original work. These CYD scenes are owner-directed, independent
interpretations of the appearance ideas. They do not copy the shader code and
do not change the donor repository. They are standalone opaque RGB565 images:
the surrounding material colour, alpha composition, world simulation,
collision-driven conditions, and scene lighting are not reproduced.

## Source appearance cues

- **Water** combines a slowly warped field with narrow curved contour accents,
  two moving noise sheets whose values approach each other to form caustic
  ridges, sparse travelling glints, and small moving bubble highlights.
- **Acid** uses a slower rolling field, sharp green traces, toxic yellow-green
  accents, rising bubbles, and sparse fizz. CyberSand selects different rates
  and tints for acid and sludge material IDs.
- **Mercury** uses a broad swirl and a faster detail swirl as a synthetic
  environment reflection; contours and sparse pin highlights break the
  reflected bands.

The local source branches are around lines 1356, 1551, and 1581 in the pinned
shader. They call shared `value_noise`, `swirl_field`, `field_contours`,
`lattice_particle`, and `cheap_hash` helpers. The conceptual cues above are
portable; exact donor noise values and scene composition are not the target of
this port.

## CYD implementation

`src/material_fluids.cpp` implements three deterministic full-screen scenes:

| ID | Name | Visual model |
| --- | --- | --- |
| 0 | `acid` | Rolling emerald/olive body, brighter contour filaments, staggered slowly rising lime bubbles, sparse fizz. |
| 1 | `water` | Deep blue/cyan field with two drifting sheets, interference caustics, a depth shade, and sparse phase-gated specular pixels. |
| 2 | `mercury` | Broad warped reflected bands with a finer secondary reflection, black troughs, silver/cool-white ridges, and sparse pin glints. |

Both scalar fields are evaluated on an 81×61 grid at four-pixel spacing and
expanded at output time. Noise is a new integer-hash, fixed-point value-noise
and domain-warp realization; it is not bitwise equivalent to CyberSand's
floating-point hash. Final colour is constructed directly in RGB565. The
implementation has no heap allocation or full RGB framebuffer. Mutable state
is 19,772 bytes: two 81×61 `uint16_t` fields plus frame/effect cache keys. The
cached grids make this a **single-owner** kernel: preparation and rendering
must not overlap between threads. Strip and crop coordinates are absolute and
produce the same pixels as a full frame.

`tick` is a nominal 30 Hz presentation counter. Use elapsed time to select the
tick for live animation; deterministic capture can supply a fixed tick. The
warped field coordinates use a 20-bit phase, while small bubble/sparkle phases
also derive from the supplied 32-bit tick.

## Reproduce and verify

From the lab root on WSL Ubuntu 24.04:

```sh
g++ -std=c++11 -O2 -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  src/material_fluids.cpp tools/material_fluids_check.cpp \
  -o /tmp/material_fluids_check
/tmp/material_fluids_check
```

The check freezes full-frame FNV-1a hashes for acid at tick 17, water at tick
83, and mercury at tick 211; verifies replay, meaningful temporal change,
13-row strip assembly, a 119×87 crop, invalid-call guards, names, and the
bounded state size. The test output reports exact hashes. The check accepts an
optional output prefix and writes P6 PPM visual references for those three
frames: `material_fluids_check <prefix>`.

The optional PPM outputs are **host previews**, not CYD screenshots or
physical qualification. Target build and panel review belong to the parent
material-lab integration campaign. The implementation does not model
refraction, actual surface normals, particle advection, thermodynamics, or
fluid dynamics.
