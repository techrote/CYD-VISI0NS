# RICHER-CLAUDE32-DERIVATIVES-001

Two original native-resolution derivatives of the retained HQ32 renderer.
The gallery integration reserves IDs 112–113.

| Local / intended ID | Name | HQ32 inspiration | New visual |
|---:|---|---|---|
| 0 / 112 | `lensing-crown` | Gravity Lens, scene 20 | A dark capture disk surrounded by a phase-warped photon ring, outer accretion veil, sparse distant stars and narrow pulsing polar jets. |
| 1 / 113 | `silkstorm-vortex` | Silk Ribbons and Swirl Stripes, scenes 22–23 | Two counter-winding spectral shears form bright narrow ribbon crests around a breathing opalescent core. |

Both use integer sine, palette and polar tables from `hq_kit.h`, write native
RGB565, allocate no memory, and evaluate each pixel from its absolute screen
coordinates and tick. Their per-frame work is bounded by the existing HQ32
palette path and a small fixed count of table lookups. The new effects have not
yet been physically timed; their 32 fps assignment is a gallery target, not an
established timing result. The integrated 114-scene native run checked both at
ticks 17 and 120, verified animation, gallery dispatch, and 4/8/16-row tile
equality. Physical FPS, LCD appearance and touch navigation remain unqualified
until candidate 004 is installed.
