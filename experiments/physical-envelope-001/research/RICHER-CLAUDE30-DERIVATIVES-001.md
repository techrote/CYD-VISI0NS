# Richer Claude HQ30 derivatives 001

Two new scenes expand the preserved HQ30 visual language without changing the
original renderers. Intended gallery IDs are **108–109** (both 30 fps target).

| ID | Scene | Inspiration | Treatment |
|---:|---|---|---|
| 108 | `aurora-throne` | HQ30 `aurora-ribbons`, `silk-plasma` | Three broad, independently moving curtains, braided cross-waves, deep ocean shadows and mint crests. A per-column crest cache is keyed by the full masked tick; the pixel loop uses one lookup-wave and palette blends. The cache object is 964 bytes including its tick key. |
| 109 | `ecliptic-crown` | HQ30 `kaleido-bloom`, `orbit-glints`, `spiral-arms` | A large ten-petal crown with a moving outer halo, nebula/candy/gold colour layering and a restrained tracer glint. It uses the shared polar lookup and integer sine/falloff tables. |

Both render at native 320×240 RGB565, accept arbitrary valid tiles, and use no
heap allocation. The first adds 964 bytes of static crest cache. The second has
no per-frame cache and does a few table-backed field evaluations per pixel.
Neither uses floating point, text overlays, or framebuffer scaling. The agent's
native checker passed eight ticks, 4/8/16-row and offset tiles, invalid-tile
guards, motion, and palette diversity. The integrated 114-scene native run also
checked both derivatives at ticks 17 and 120 and verified gallery dispatch and
4/8/16-row tile equality. Physical frame-rate, LCD appearance, and touch
qualification remain pending installation of candidate 004.
