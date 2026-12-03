# Performance findings and their scope

The classic ESP32 CYD can sustain useful native-resolution graphical work near
the display bus limit when preparation and rasterization overlap the LCD
transfer. Added visual complexity still has to fit that budget; target labels
are not guarantees. This document links comparative results to their exact
firmware and retains misses as useful evidence.

## Display and memory budgets

| Resource | Budget / observation |
|---|---:|
| Native 320×240 RGB565 frame | 153,600 bytes |
| Ideal payload time at 40 MHz SPI | 30.720 ms |
| Required payload at 30 fps | 4,608,000 bytes/s |
| Ideal 40 MHz SPI payload capacity | 5,000,000 bytes/s |
| Two 320×16 RGB565 DMA strips | 20,480 bytes |
| Exact polar-table SRAM copy | 76,800 bytes |
| Candidate 004 compiled static RAM | 53,576 bytes |
| Candidate 004 observed free internal heap | 145,776 bytes |
| Candidate 004 largest observed free block | 110,580 bytes |
| Candidate 004 linked program flash | 601,105 / 3,145,728 bytes |
| Candidate 004 application file | 601,472 bytes |

Byte count, linked flash usage, static RAM, live heap and largest free block
are distinct quantities. Smaller packed fields can reduce computation or
intermediate storage, but final fullscreen RGB565 still sends 153,600 bytes.
Theoretical payload time excludes commands, software overhead and scheduling.

Sources: [candidate 004 package](../experiments/physical-envelope-001/evidence/richer-effects-004/README.md),
[richer outcomes](../experiments/physical-envelope-001/RICHER-OUTCOMES-001.md)
and [original physical findings](https://github.com/techrote/CYD-VISI0NS/blob/6f365d3208ccd9554582d96dd05c1834fe2a1b2d/experiments/physical-envelope-001/GRAPHICS-FINDINGS.md).

## Why approximately 30.77 ms was achieved

The improved transport prepares tiles in the LCD's byte order while the prior
DMA transfer runs, submits the prepared bytes directly, sets one continuous
display window per frame, and permits the next frame's first tile to overlap
the preceding tail transfer. This avoids the legacy library byte-swap path's
repeated waits and per-tile setup. The row-size comparison retained 16 rows as
a useful default; reducing rows to eight or four did not generally help.
See the [140-scene transport qualification](../experiments/physical-envelope-001/evidence/retro-catalog-candidate-002/TRANSPORT-QUALIFICATION-001.md).

Richer's kernels also prepare small row/column caches once per frame, hoist
invariant work, specialize common two-term PFX shapes and expand final pixels
directly. An exact hot polar-table copy in internal SRAM substantially
improves several workloads. The unchanged image and frame hashes make these
FLASH/SRAM comparisons stronger evidence than a cross-image timing claim:

| Candidate-002 scene | FLASH p95 | SRAM p95 |
|---|---:|---:|
| Aperture Spiral | 48.052 ms | 30.770 ms |
| Chromatic Petals | 47.271 ms | 30.765 ms |
| Cobalt Eddies | 49.158 ms | 31.744 ms |
| Pearl Shell | 53.141 ms | 34.654 ms |
| Claude Sunflower Spiral | 43.524 ms | 30.772 ms |

The allocated table persists in both modes; changing to FLASH does not release
its reservation. Allocation failure safely keeps flash lookup. A fixed-BSS
attempt exceeded the static DRAM linker region by 1,640 bytes, although the
internal heap allocation fits. See [polar placement](../experiments/physical-envelope-001/research/RICHER-POLAR-LUT-001.md).

The fast service result lies close to the payload floor, so reducing CPU work
alone will not raise fullscreen transfer throughput above the bus capacity.
Aim to fit richer composition into the overlap window and measure CPU-only
work separately from the complete displayed-frame path.

## Qualified results across images

| Checkpoint | Recorded result | Scope |
|---|---|---|
| Original physical lab | About 31.25 completed frames/s for original four scenes; four-layer composition 13.063 → 23.985 fps with split-core generation | [Original findings](https://github.com/techrote/CYD-VISI0NS/blob/6f365d3208ccd9554582d96dd05c1834fe2a1b2d/experiments/physical-envelope-001/GRAPHICS-FINDINGS.md); separate image and transport |
| Retro HQ candidate 002 | HQ32 13/24 meet 32 fps p95; HQ30 17/24 meet 30 fps; HQ16 22/24 meet 16 fps | [HQ physical report](../experiments/physical-envelope-001/evidence/retro-hq-candidate-002/PHYSICAL-QUALIFICATION-001.md) |
| Richer candidate 002 | New 35/36 meet 30 fps p95/p99, with zero deadline misses in those 600-frame sequences | [Candidate-002 report](../experiments/physical-envelope-001/evidence/richer-effects-002/PHYSICAL-RESULTS-001.md) |
| Richer candidate 004 | Six derivatives × three 600-frame repeats, 10,800 samples; only Ringed World meets inherited target | [Candidate-004 report](../experiments/physical-envelope-001/evidence/richer-effects-004/PHYSICAL-RESULTS-001.md) |

Results belong to their exact firmware hashes, workload, transport, parameters
and sample windows. The richer SRAM screen of preserved HQ scenes and the
earlier HQ application are different configurations. They must not be merged
into one claimed pass count.

The separate Foundation instrument retains its own numerical, native desktop
and target-build findings in [MISSION-FINDINGS](MISSION-FINDINGS.md). Its
normal 30 fps scheduling cap is a control setting. No achieved physical FPS,
touch latency or sustained target-memory result is claimed for that
application until its own board campaign is recorded. Its state arenas,
simulation resolutions and rendering alternatives belong to that lane's
[architecture](ARCHITECTURE.md) and [display contract](DISPLAY.md), rather than
the richer timing tables here.

Candidate 004 uses O3, stream16/PIPE1, full intended detail and the SRAM polar
table for the derivative campaign:

| Derivative | Target | p95 range | p99 range | Approx. service rate |
|---|---:|---:|---:|---:|
| Aurora Throne | 30 fps | 46.216 ms | 46.222–46.223 ms | 21.6 fps |
| Ecliptic Crown | 30 fps | 75.324–75.325 ms | 75.326 ms | 13.3 fps |
| Ringed World | 16 fps | 62.272–62.278 ms | 62.297–62.304 ms | 16.1 fps |
| Supercell Strike | 16 fps | 85.044–85.046 ms | 85.154–85.159 ms | 11.8 fps |
| Lensing Crown | 32 fps | 76.470–86.284 ms | 76.895–86.889 ms | 11.6–13.1 fps |
| Silkstorm Vortex | 32 fps | 42.751 ms | 42.752–42.754 ms | 23.4 fps |

Per-run percentiles are shown as ranges, rather than concatenating repeats to
manufacture a percentile. Lensing Crown's repeat variation remains unexplained
despite matching frame hash and heap. Stable heap does not rule out cache,
scheduling or pipeline effects.

## Interpreting smoothness and screenshots

`SMOOTH` stores up to 600 contiguous samples in fixed BSS, after eight warmups.
It emits serial data after the timed loop and final DMA drain. The retained
report tools recompute percentiles, missed deadlines and consecutive misses
from raw samples and check receipt identity, firmware and serial hashes.

With PIPE1, the reported service interval can end while the final DMA remains
in flight; the tail drain is recorded separately. It is not an optical panel
scanout timestamp. `KERNBENCH` measures CPU work without LCD transfers. Owner
motion review, optical tearing, touch behavior and longer endurance are
separate qualification dimensions. An LCD GRAM readback confirms controller
memory pixels; a host render confirms native code output.

Optimization priority is to profile preparation/raster/transfer on target,
remove repeated work while keeping the visual model, and compare complete
frame service under the same image and clocks. Quality-reducing modes remain
explicit alternatives. The [bounded follow-up plan](../experiments/physical-envelope-001/research/RICHER-FOLLOWUP-001.md)
and [current physical work](CURRENT-STATE.md) retain the unresolved cases.
