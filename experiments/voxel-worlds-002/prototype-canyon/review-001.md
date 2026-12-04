# Tidelock Chasm port review 001

## Assessment

This is a promising low-camera 2.5D world with a strong silhouette: the close river, stepped dark banks, tall rust walls, narrow twilight opening, and sparse cyan crystals give clear depth and a distinct mood at native 320×240. The compact world representation is especially well matched to the CYD: the port uses exactly the established 101,376-byte Arena (16,384 height bytes + 8,192 packed-material bytes + 76,800 indexed pixels), with no host preview shade map or full-frame RGB565 cache. It also exposes three canyon profiles and the existing row-worker compute path.

The initial port had a confirmed route-generation defect: the Q8 centerline phase was scaled as if its input were whole map rows. That correction is now in the source and has passed the added host route checks; target build/integration and physical qualification remain outstanding.

## Centerline phase bug and correction

`centerlineQ8()` calls `sine()` from `common.h`, whose phase is a 16-bit turn: one revolution is 65,536 units. Its input `y_q8` is Q8 map position, where one row is 256 units and the full 128-row map is 32,768 units. The original expression was `phase = y_q8 * 512`.

During `buildWorld()`, callers pass `y * 256`, so the original multiplier made consecutive rows advance by `256 * 512 = 131,072`, exactly two complete sine turns. Every integer row therefore received the same centerline value. At runtime, the same scale made the route swing through roughly 0.6–1.3 sine turns per frame for the default speed range, too fast for a tangent-following canyon route.

The source now uses `phase = uint32_t(y_q8) * 2u`: `32,768 Q8 units × 2 = 65,536` phase units for exactly one fundamental turn across the 128-row map. The preset harmonics remain at `phase * 2` and `phase * 3`. The updated host check reads the embedded 256-entry sine table, mirrors its interpolation and C++ integer-division behavior, and checks per-row centerline hashes for all three presets. The check confirms the rows vary after the fix. This resolves the discovered alias at source level, but does not qualify animation or camera coherence on the ESP32.

## Strengths and specific refinements

- The host preview communicates the intended low camera and canyon depth without a HUD. Water against dark basalt is an effective focal path, and the height terraces provide legible 2.5D relief.
- The embedded port has a useful performance shape: integer map/ray coordinates, a flash-resident reciprocal table, packed 4-bit materials, fixed-table sine, and optional projection work split over the existing worker. Its Arena fit is exact and documented.
- After correcting the centerline, verify a smooth route at default travel speed and at both parameter extremes. Make the lateral bend visible over the route rather than relying only on the camera yaw; use the broad preset profiles to make the three variants read differently at a glance.
- The current host image still has large uniform wall faces and repeated staircase bands. Add irregular silhouette breaks, a few larger foreground buttresses, and restrained sediment or water features that survive 320×240 RGB565. Prefer deterministic material/height rules within the existing maps over new per-pixel caches.
- The embedded image is intentionally not pixel-identical to the Python preview: it drops the preview's 16 KiB shade map and uses different lighting, palette expansion, and crystal/glint rules. Add an embedded-equation host preview or capture target frames after installation, so visual review represents the actual port.

## Performance risks and qualification path

The port stays within the scene Arena, but that does not establish overall SRAM safety: verify free heap and largest contiguous block after the LCD/DMA buffers, worker, and scene are live. The main projection still visits up to 124 depth samples for each of 320 columns, performs packed-material and height lookups, and may execute a depth division/correction and lighting reads for visible samples. Water ripple sine calls, sky sun blending, and per-pixel star hashing add further work. Keep these as profiling candidates; do not assume the reciprocal table or a successful build makes the scene fast.

Before treating the preview or FPS as representative, integrate/build and install the corrected source on the mission CYD, then qualify all three presets at the established 240 MHz CPU / 40 MHz LCD clock. Record 96-frame p50/p95 interval, sim/raster/present/submit/wait counters, transmitted pixels, free heap, largest block, and stack high-water with serial and worker computation. Compare the actual running screen with an embedded-equation preview and check the route through turns for clipping, discontinuities, or wall intersections. The Python/Pillow preview and GIF are **host-only**: they use floating-point trigonometry, a 16 KiB shade map, and different color/shading rules. The embedded target remains unbuilt/unflashed and physically unqualified; no target FPS, post-startup SRAM margin, or owner visual acceptance is established by those assets.
