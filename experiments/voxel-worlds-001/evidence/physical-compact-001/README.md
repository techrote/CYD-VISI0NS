# Physical compact candidate 001

**Board:** mission CYD, ESP32-2432S028R-ILI9341, MAC `b8:bb:11:82:b2:24`  
**Firmware source:** `e1150cc5a69726940270dec814eeae37997abc28`  
**Application image:** `../firmware-o2.bin`, SHA-256
`0c537061ec17cec1b097e3dad4ec02117a540c6e926099658ed95096cd888f86`  
**Operating point:** CPU 240 MHz, LCD SPI 40 MHz, native 320×240, O2  
**Status:** boot, memory allocation, and per-world baseline passed; measured FPS
did not meet 24 FPS. A later candidate changes camera movement and adds
dual-core projection; its physical qualification is pending.

## Installation and startup

The compact application was written at `0x10000` only after checking the board
MAC and matching the installed partition table. The app bytes were verified
after write. Bootloader, partition table, and eFuses were not written. COM16 and
COM27 were left untouched. A private 4 MiB readback backup is retained outside
the repository and is deliberately not included here.

The first compact startup reported `ready=true` and allocated the full 101,376 B
scene Arena. Scene selection then used the same full allocation with no failure.
Recorded allocator state was:

| Measurement | Bytes |
|---|---:|
| Free internal heap | 134,348 |
| Minimum free heap | 128,868 |
| Largest free block | 86,004 |
| Display DMA strips | 10,240 each |
| Scene Arena capacity | 101,376 |
| Touch controller | ready |

Raw startup/status, scene-selection, failed pre-compaction attempt, and
partition-table readback evidence are stored beside this file. The private
full-flash backup is not in the repository.

## Uncapped physical baseline

Each world ran 30 warm-up frames followed by 96 measured frames with HUD off,
40 MHz LCD SPI, 8-row window presentation, no frame cap, and serial rendering.
The raw per-frame records are in `preset-{0,1,2}-bench.json`; the raw UART
transcript is `voxel-benchmarks.raw.log`. There were no telemetry drops. The
native software RGB565 oracle exactly matched each 126-step software frame and
state hash; this is not an LCD GRAM readback.

| World | Median frame | P95 frame | Median FPS | Simulation | Raster | Present | Wait |
|---|---:|---:|---:|---:|---:|---:|---:|
| Cloudsea Archipelago | 57.988 ms | 58.050 ms | 17.24 | 17.413 ms | 25.111 ms | 38.745 ms | 9.551 ms |
| The Amber Rift | 68.001 ms | 68.099 ms | 14.71 | 32.128 ms | 8.936 ms | 34.237 ms | 21.417 ms |
| Lumenopolis | 54.995 ms | 55.342 ms | 18.18 | 19.135 ms | 8.773 ms | 34.191 ms | 21.530 ms |

These are full displayed-frame rates, not kernel-only speeds. The approximately
30.72 ms 16-bit full-screen wire-time floor at 40 MHz makes LCD presentation a
large share of the current frame interval. Candidate 001 did not meet the
24-FPS target in any world.

## Reproducibility

- `preset-{0,1,2}-bench.json` — exact settings, summaries and 96 samples each.
- `parallel-preset-{0,1,2}-bench.json` — matched trial using parallel row
  presentation; only Cloudsea improved materially (about 17.24 to 18.52 FPS).
- `host-oracle-126.json` — deterministic host rendering oracle for the three
  physical serial baselines.
- `voxel-benchmarks.raw.log` and `voxel-parallel-bench.raw.log` — raw UART logs.
- `compact-boot-status.raw.log` and `scene-selection.raw.log` — boot/resource
  and world-selection records.
- `partition-table-readback.bin` — 4 KiB readback; the packaged partition table
  matched its first 3 KiB.
- `precompact-failure-status.raw.log` — documents the earlier 125,952 B Arena
  failure (largest block 110,580 B) that led to nibble-packed materials and
  derived lighting.

