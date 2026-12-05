# Atlas Expansion 001 — nine native worlds
Draft/HOLD successor of accepted main `8a5cab55e814993361ba0aa3724746eacaa110a4` (tree a62b742774930d1bab8452b8bf31e7031a1d53cd, identical to qualified PR #27 head 67c1aa1503be06db2ad32af1e926a64a63bef644).

Three append-only scene families: Celestial Atlas (Aurora Fjords, Cinder Caldera, Pale Ring Basin); Alien Biomes (Coral Labyrinth, Titan Garden, Electric Badlands); Voyager Atlas (Terraced Eden, Megalith Causeway, Shardfall Pass). These are new executable 320x240 heightfield specimens, not images or replacements for previous scenes. Terrain themes, material colors, fog, animated illumination, rippling color highlights, aurora/planet/haze sky treatments, deterministic periodic paths and horizon control are native C++.

Memory: 16384 height bytes + 8192 packed material bytes + 76800 indexed frame bytes = 101376. The scene object has a bounded 512-byte RGB565 color table and 320-byte sky wave table; compile-time size limit <1024 bytes. No extra arena, full RGB565 framebuffer, PSRAM or per-frame allocation. The palette UI tints energy materials rather than globally remapping the material-specific palette. Terrain is static; water/lava animation is shading, not fluid simulation. The 128-cell map is periodic; Terraced Eden and Shardfall Pass descend over 96 cells and recover over 32, no teleport.

Projection: integer depth stepping, exact visibility rejection and reciprocal correction, conservative maximum-height termination, independent columns under the existing synchronous worker. Existing scene sources and LCD settings unchanged. No measured physical speed claims.

Qualification: native CTest covers 9x4096 route steps, 192 full RGB565 serial/parallel comparisons per preset, clearance, seam, fixed seed and extreme controls, horizon view-only change, guard and short-arena refusal. Existing portfolio tests cover every scene and spans. Dedicated native gallery extends the existing voxel lab with nine PNGs, nine WebP sequences, 96 matched host windows and source receipts. The owner-only atlas plan contains 18 windows (two repeats, 16 rows, stream, parallel projection/spans), default 96 samples and no clock changes. The evaluator's full portfolio now matches the actual 35-scene registry, including the ten earlier mainline additions that were missing from its old list.

All newly implemented gates are pending actual execution. No hardware, serial, flash, merge, Ready promotion, physical 24 FPS or owner acceptance claim. Keep Draft/HOLD.


## Native visual refinement and exact raster experiment

The initial source `a28bab9b68bc1823bc50bd18f496bea50f51acac` passed hosted Linux correctness/sanitizers, Windows, classic ESP32 reconstruction and gallery jobs in [47476125209](https://github.com/techrote/CYD-VISI0NS/actions/runs/47476125209). The initial 9-preset actual native gallery was visually inspected: overly repetitive corridor compositions, flat ring geometry, stark colour transitions and excessive foreground ice walls. This revision broadens volcanic terrain with variable-offset cones and natural lava seams, opens the electrical mesa landscape, varies garden crowns and monuments, softens fjord relief, adds irregular impact craters, and widens Shardfall while preserving downhill progression. Colour ramps blend through a fogged shadow into highlights; water has crossing world-anchored ripple shading. Sky treatments now include a shaded planetary disk, inclined elliptical ring with disk occlusion, a second aurora band, sparse stars and atmospheric haze.

The existing source archive was recovered from the exact initial Windows evaluator and independently hashed against its package manifest: SHA-256 ad513fb492a6b155ded452b276af6449b2e09cfe3443b25cffaa295a592b7fa3. The local extracted buildable source subset was compiled with GCC 14.2 Release; it is not a clean source-identity package. Published atlas_voxel.cpp blob d84cd225a22ddcb96a7734ab8558be5d6c241d0c matches the final local tested bytes.

A first exact experiment hoisted material-specific patterned spans and added a per-span energy cache. All 10,368 matched frame hashes were equal but timings were mixed; discarded. Selected exact alternative dispatches to a compile-time theme-specific renderSpan implementation once per span, avoiding runtime world branches inside the pixel loop. All 10,368 matched frame hashes equal again versus the same visually refined unspecialized reference. Three alternating repetitions per preset, 30 warmup, 384 measured frames, serial native Release. Median of three p50 raster durations (microseconds, reference -> specialized):
| Scene | Raster before | Raster after | Update before | Update after |
|---|---:|---:|---:|---:|
| Aurora Fjords | 176 | 146 | 463 | 467 |
| Cinder Caldera | 131 | 113 | 301 | 319 |
| Pale Ring Basin | 143 | 105 | 357 | 361 |
| Coral Labyrinth | 135 | 105 | 452 | 458 |
| Titan Garden | 145 | 131 | 366 | 375 |
| Electric Badlands | 196 | 162 | 441 | 456 |
| Terraced Eden | 113 | 108 | 373 | 376 |
| Megalith Causeway | 123 | 85 | 342 | 351 |
| Shardfall Pass | 157 | 152 | 382 | 386 |

Raster medians improve 3.2–30.9%; update medians are slightly slower (0.8–6.0%), so no universal overall speedup is claimed. Host-only measurements, no LCD transfer. The full scene arena and state object remain unchanged. Specialization increases host executable file size by 4224 bytes; target flash must be remeasured. No target default, worker, or display changes. The final route executable passed nine cohorts / 36864 steps / 1728 exact parallel frame comparisons; minimum terrain clearance by preset 29/44/35/25/39/42/24/37/27, one seam and 64 distinct sampled frames each. Eden 36 descent and 30 ascent steps; Shardfall 64/54. The refined native contact sheet was inspected at the default 240-step camera position. Actual physical board cadence and owner visual acceptance NOT RUN. Exact-head hosted requalification required. Draft/HOLD.
