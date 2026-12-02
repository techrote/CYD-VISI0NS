# Retro HQ candidate 002 physical qualification — 2026-12-02

## Summary

The packaged O3 image installed and booted on the mission CYD. All 212 scene
self-tests passed. Seven HQ32 LCD GRAM readbacks match their native host
previews pixel-for-pixel at RGB565. The renderer groups do **not** all meet
their target yet:

- HQ32 stream/16/PIPE1: **13/24** at ≤31,250 µs p95. The repeated run has the
  same 11 misses; paired per-scene p95 differs by at most 12 µs.
- HQ30 stream/16/PIPE1: **17/24** at ≤33,333 µs p95.
- HQ16 stream/16/PIPE1: **22/24** at ≤62,500 µs p95.

Changing transport matters, but it does not cure compute-heavy kernels. The
legacy path passed 0/24 HQ32 scenes, 9/24 HQ30 scenes and 17/24 HQ16 scenes.
No clocks or visual-quality settings were changed.

## Hardware and firmware identity

- Mission board MAC: `b8:bb:11:82:b2:24`; guarded COM28 flash wrote and verified
  only the application image at `0x10000`.
- MCU: ESP32-D0WD-V3 rev3.1, dual LX6, 240 MHz; 4 MiB flash; no PSRAM.
- LCD: ILI9341, native 320×240 RGB565; SPI write clock 40 MHz.
- O3 image: 589,296 bytes, SHA-256
  `3d59cc11cb550a4f452d018133c9a82ef4b025bdd0becde8219d19368eb56300`.
- Runtime source digest:
  `0937e48fe7d667d605693f73137ff87b68ddb36bc99933cb61e3bb4105f6ed0b`.
- Static RAM from the build manifest: 40,928 bytes; application partition
  occupancy 18.733%.

`SELFTEST_RESULT,PASS,scenes=212,heap_ok=1`. The initial heap report was
`free=236296`, `largest=110580`, `min_free=160836`; a contiguous 65,536-byte
internal DMA allocation probe passed. Streaming benchmarks reported
`free=236244`, `largest=110580`, `min_free=160784`, `integrity=1`. Legacy
benchmarks reported `free=235284`, `largest=110580`, `min_free=160784`,
`integrity=1`.

## HQ32 transport and tile-size comparison

Pass means the scene's p95 completed-frame interval is at or below 31,250 µs.
Each scene is measured with 40 frames × 3 repetitions, plus warm-up. These
physical frame-service measurements include rendering, DMA completion and
cooperative yield; they are not optical panel scanout measurements.

| Transfer | Rows | PIPE | 32 fps pass | Worst p95 | Misses |
| --- | ---: | ---: | ---: | ---: | --- |
| Stream | 16 | 1 | 13/24 | 49,828 µs | 188, 190, 194, 195, 197, 203, 204, 208–211 |
| Stream, repeat | 16 | 1 | 13/24 | 49,835 µs | Same 11 scenes |
| Stream | 8 | 1 | 13/24 | 49,962 µs | Same 11 scenes |
| Stream | 4 | 1 | 11/24 | 50,184 µs | Above, plus 200 and 206 |
| Legacy | 4 | 0 | 0/24 | 61,969 µs | All 24 scenes |

`XFER stream`, `ROWS 16`, `PIPE 1` remains the fastest tested configuration.
Reducing the row count adds overhead and does not rescue the heavy scenes.
Against the same 16-row stream path, the exact repeated p95s show timing
stability: maximum paired delta is only 12 µs. The repeated fail set is
therefore deterministic, not measurement noise.

Stream/16/PIPE1 misses, with first-run p95 interval:

| Scene | p95 interval |
| --- | ---: |
| `hq32-sunflower-spiral` | 43,657 µs |
| `hq32-lens-ripple-grid` | 43,152 µs |
| `hq32-neon-ring-tunnel` | 40,843 µs |
| `hq32-star-pulse` | 41,189 µs |
| `hq32-mandala` | 49,828 µs |
| `hq32-wave-layers` | 36,917 µs |
| `hq32-polar-checker` | 39,890 µs |
| `hq32-gravity-lens` | 48,459 µs |
| `hq32-radar-sweep` | 41,408 µs |
| `hq32-silk-ribbons` | 33,453 µs |
| `hq32-swirl-stripes` | 40,230 µs |

## HQ30 and HQ16 comparison

| Group and transfer | Pass | Worst p95 | Misses |
| --- | ---: | ---: | --- |
| HQ30 stream/16/PIPE1 | 17/24 | 44,102 µs | 141, 143–145, 156, 157, 163 |
| HQ30 legacy/4/PIPE0 | 9/24 | 57,269 µs | 141, 143–145, 150, 153–161, 163 |
| HQ16 stream/16/PIPE1 | 22/24 | 69,757 µs | 168, 183 |
| HQ16 legacy/4/PIPE0 | 17/24 | 84,285 µs | 166–168, 172, 183, 186, 187 |

For HQ32, stream mode makes 13 scenes DMA-bound near the 30.72 ms wire floor.
The remaining scenes take 33.45–49.83 ms even with the optimized transport.
These are renderer compute costs in this build. The large stream-to-legacy
gap on the same scene demonstrates that both transport and kernel work matter.

## LCD GRAM screenshots

Each capture covers all 320×240 = 76,800 pixels. The seven decoded LCD GRAM
readbacks compare exactly to the individual native-size host preview rendered
from the packaged source. The host previews also match their embedded
tick-17 FNV-32 references. These are controller readbacks, not camera photos.

| Scene | RGB565 result | FNV-32 | PNG |
| --- | --- | --- | --- |
| `hq32-sunflower-spiral` | exact match | `8aeee5c6` | [PNG](lcd-snapshots-hq32-001/hq32-sunflower-spiral.png) |
| `hq32-lens-ripple-grid` | exact match | `58c071cc` | [PNG](lcd-snapshots-hq32-001/hq32-lens-ripple-grid.png) |
| `hq32-mandala` | exact match | `f8c19680` | [PNG](lcd-snapshots-hq32-001/hq32-mandala.png) |
| `hq32-lake-reflection` | exact match | `21f1b1db` | [PNG](lcd-snapshots-hq32-001/hq32-lake-reflection.png) |
| `hq32-desert-dunes` | exact match | `42d1cdce` | [PNG](lcd-snapshots-hq32-001/hq32-desert-dunes.png) |
| `hq32-gravity-lens` | exact match | `f43ea996` | [PNG](lcd-snapshots-hq32-001/hq32-gravity-lens.png) |
| `hq32-radar-sweep` | exact match | `12fd409d` | [PNG](lcd-snapshots-hq32-001/hq32-radar-sweep.png) |

The raw snapshot, LCD rows, capture receipt, and serial RX hash are in
`physical-snapshots-hq32-stream-001/`. Decoded RGB565, PNGs and per-image JSON
provenance are in `lcd-snapshots-hq32-001/`. Re-run the pixel comparison with:

```powershell
python tools/compare_lcd_snapshots.py `
  evidence/retro-hq-candidate-002/physical-snapshots-hq32-stream-001 `
  --references evidence/retro-hq-candidate-002/previews `
  --output evidence/retro-hq-candidate-002/lcd-snapshots-hq32-001
```

## Raw measurement evidence

| Capture | Serial RX SHA-256 |
| --- | --- |
| ID / SELFTEST / MEM / LIST | `cf1eeb1a9f3d84b87d92f80436780b26616b8d49ebdcc2f994294441a8fc1485` |
| HQ32 stream/16/PIPE1 | `87e520a3f18f3c5f77e0b85f46755b83af5c448cb44d4b6f6ddb3e18d0793827` |
| HQ32 repeated stream/16/PIPE1 | `d649ad28b97cc1e69757ea32abdf951f7bcc2f684529419dd8317a8f25070b1c` |
| HQ32 stream/8/PIPE1 | `1e733f320d07126afb3645e14e62c03be4a450ae8b0cbcbae945d716d4272b0c` |
| HQ32 stream/4/PIPE1 | `e7f744bb8c463e8b525e31dcf4e559173e3bcdaf0d703fb82d3389b3d6af0e53` |
| HQ32 legacy/4/PIPE0 | `62605b1b324af554137ac84e4c0ead8a2b11dc7e53d41d376b56e07f1ee4317e` |
| HQ30/HQ16 stream/16/PIPE1 | `fef558f3e9ce63e308f8d8b12480cf39f1b8a051c7ab085c7575bdb5e0fce009` |
| HQ30/HQ16 legacy/4/PIPE0 | `3fa2ea160d630c56b4c5b43aefeced834d9e31afdb5932b0a4c0e0495df10ec9` |
| Seven HQ32 GRAM snapshots | `06bf378abe0d0cfd3d774967190a41dc1d668d8d502c85546a27c170987bc741` |

Each raw capture directory includes the command list, image SHA, runtime board
identity, source digest, timestamp and RX SHA receipt. Per-scene CSV/JSON
reports are in the matching `report-*` directories.

## Follow-up work

1. Preserve all default reference hashes while optimizing the 11 slow HQ32
   kernels and the nine HQ30/HQ16 misses. Start with phase/table reuse,
   hoisting row-invariant work, and bounded per-frame caches; prove exact output
   through the host checker before a physical A/B.
2. Keep the stream/16/PIPE1 path and 240/40 MHz clocks fixed while comparing
   kernels. Do not mix renderer changes with transport changes.
3. Keep any quality or detail reductions opt-in and measure them as separate
   variants. Do not silently lower the default image quality.
4. Add the separate externally controlled `PFX` parameter lab for phase/speed,
   hue, spatial scale, layers, blend and detail. Include parameter tuple,
   frame hash, p50/p95, heap and raw serial evidence; no overlay or scaling.
