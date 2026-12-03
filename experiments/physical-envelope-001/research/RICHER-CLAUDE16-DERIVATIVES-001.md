# Claude HQ16 Derivatives 001

Two original native-resolution scenes extend Claude's HQ16 pack while keeping
its integer RGB565 renderer and deterministic `(x, y, tick)` model. The
prospective gallery IDs are 110 and 111; the shared scene registry has not been
changed by this contribution.

| Local | Proposed ID | Name | Source inspiration | Added visual layer |
|---:|---:|---|---|---|
| 0 | 110 | `ringed-world` | `planet-earth` | Three shimmering, tilted orbital bands, with the far side occluded by the globe and a small moon travelling around the ring plane. |
| 1 | 111 | `supercell-strike` | `cloud-flight` | A rotating cyan storm eye and a branching, phase-shifting lightning leader over the drifting cloud field. |

Both functions first render the source HQ16 scene, then composite their
derivative details into the same native RGB565 tile. They use no text, scaling,
heap allocations, frame history or random state. Geometry is evaluated from
absolute screen coordinates so full-frame and tiled renders should be
equivalent. Animation time follows the HQ16 20-bit tick wrap.

## Performance considerations

The ringed world adds a few fixed-point ring-field terms, a sine-table lookup,
palette selection and one small moving-object test per pixel. The supercell
adds a rotating-eye field and three lightning-path distance checks over the
cloud source. Both may cost more than their source scenes, especially the
per-pixel sine/table paths. No ESP32 timing result is claimed here. Measure
each scene with the physical `SMOOTH <id> 600 <tick>` service capture before
assigning a final target FPS. The moon path and lightning geometry are
deterministic, so captured frames can be compared across firmware builds.

## Qualification state

The integrated 114-scene native lineup run exercised both derivatives at ticks
17 and 120 and verified full-frame output against their gallery dispatch,
4/8/16-row tile equality, unique names, target labels and animation. The
standalone `tools/richer_claude16_check.cpp` also checks an offset tile and the
20-bit tick wrap, but it has not been run. O2/O3 image builds pass. Physical FPS,
LCD appearance and touch navigation remain unqualified until candidate 004 is
installed.
