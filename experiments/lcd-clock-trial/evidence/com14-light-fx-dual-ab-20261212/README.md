# COM14: 40/80 MHz, serial versus dual-core lightweight FX

**Physical measurement of the resident renderer, not the historical Retro renderer.**
The 933,328-byte clean app at [31d39fd](https://github.com/techrote/CYD-VISI0NS/commit/31d39fdc0f3d1c61e686e21576e0639e90e7f2df) remained in place. Its SHA-256 is `409ae28e704b488b1fdad515b79bf4917b352a676b899d7af4c543688b7d5865`. Following owner preparation in ROM mode, the known board identity was checked before a no-flash reset back to the existing application. No flash, partition table, NVS, or boot selection was written by the test harness. Running/selected slot and initial runtime settings were verified restored: Gate preset 0, 40 MHz, 8-row window, 30 FPS cap, HUD on, serial render/compute. Animation tick was not restored.

## Exact historical effects are not linked into the resident app

[Retro Catalog Candidate #18](../../../physical-envelope-001/evidence/retro-catalog-candidate-002/TRANSPORT-QUALIFICATION-001.md) measured all 36 Retro32 effects at or above 32 FPS p95-equivalent, with the worst p95 interval 30.774 ms (32.49 FPS), at 40 MHz, stream/16/PIPE1. Its cross-frame DMA pipeline overlaps the next frame's first tile with the previous frame's last transfer; the resident renderer does not use that exact path. These were the candidate names verified against the prior per-FX logs and then attempted over live resident serial:

| Historical FX | Prior p95 | COM14 resident selection |
| --- | ---: | --- |
| Retro #133 `retro32-shattered-halo` | 30.773 ms | Unknown scene |
| Retro #135 `retro32-redshift` | 30.774 ms | Unknown scene |
| Retro #017 `aurora-sweep` | 30.774 ms | Unknown scene |
| HQ #191 `hq32-neon-hexagons` | 30.769 ms | Unknown scene |

The first three results refer to the original Retro catalog image. The fourth is a separate [Retro HQ candidate](../../../physical-envelope-001/evidence/retro-hq-candidate-002/PHYSICAL-QUALIFICATION-001.md). **Their 80 MHz measurements are not run.** The historical #18 source snapshot and O3 image are preserved in the same repository, with SHA-256 `d6c37e81c0a0f9366bf5825d2dad8bec467aed72b650a7812f89fc86f0b3c864` and `9b9bfb77c28b168262cbb149680138cb45eeecaada358bb8e5ecd84d560ead6c` respectively. Do not install the legacy raw app as an OTA comparator; a new app needs the existing 0x140000 slot contract, the 40 MHz boot/readback-gated trial, and a return path to the resident image.

## Resident proxy result

Full-screen patterned GRAM validation at fixed 4 MHz read passed 7/7 frames (537,600 exact RGB565 checks): three 40 MHz, three 80 MHz, then 40 MHz. Median pattern generation/write/drain time was **38.398 ms at 40 MHz vs 23.004 ms at 80 MHz**. It is not wire-only time or optical refresh.

Five stock preset-0 effects were screened at 40 MHz with serial rows. The three fastest were compared at 40→80→40 MHz for both serial and dual-core row rendering. Stream transport, 16-row strips, no frame cap/damage/HUD and serial simulation were fixed. Each of 18 comparison cohorts used 30 warm-up plus 64 captured full frames; five 24-frame scout cohorts bring this report to **1,272 timed frames**. All compared cohorts for a scene had matching state/frame hashes, 76,800 generated and sent pixels in 15 submissions per frame, no intervening UART commands and no additional telemetry drops. The saved forensic witness preserves each interval, not just medians.

| Resident proxy | Row renderer | 40 MHz FPS | 80 MHz FPS | 40 MHz return FPS | 80 MHz p95 | 80 MHz max |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| kaleido | serial rows | 28.57 | 50.01 | 28.57 | 20.080 ms | 20.080 ms |
| kaleido | dual-core rows | 28.57 | 50.01 | 28.57 | 20.083 ms | 20.083 ms |
| organism | serial rows | 22.73 | 23.26 | 22.73 | 43.074 ms | 43.096 ms |
| organism | dual-core rows | 25.64 | 37.04 | 25.65 | 27.021 ms | 27.039 ms |
| glyphfall | serial rows | 20.41 | 20.83 | 20.41 | 48.030 ms | 48.047 ms |
| glyphfall | dual-core rows | 27.78 | 34.48 | 27.78 | 29.043 ms | 29.084 ms |

Kaleido gains about **75%** with either core configuration, consistent with bus limitation. Organism and Glyphfall gain strongly at 80 MHz only once dual-core rendering frees enough raster capacity; their serial results improve by about 2%. Dual-core refers to **row rendering**, not simulation or an emulated single-core ESP32. These results do not generalize to all boards or establish optical refresh, long-run stability, or independent visual acceptance. The trial remains opt-in, exact-GRAM-gated, and temporary.

[Machine-readable results and interval witnesses](results.json).
