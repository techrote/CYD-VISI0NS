# COM14 · dual-core stream, 40 → 80 → 40 MHz

Scheduled 2026-12-12 01:47 UTC; physical ESP32-2432S028R, approved and previously verified resident app `31d39fdc0f3d1c61e686e21576e0639e90e7f2df`, app SHA-256 `409ae28e704b488b1fdad515b79bf4917b352a676b899d7af4c543688b7d5865`. Serial status reconfirmed source and display/touch readiness. No reset or flash.

Exact per-board gate: `lcd probe` read all 76,800 pixels in each of three 40 and three 80 MHz patterns and a return-to-40 pattern without mismatch. Read clock 4 MHz; median pattern write elapsed 38.418 → 23.014 ms. The 80 MHz comparison stayed within its device-managed lease.

**Controls:** `cap 0`, `damage 0`, `transport stream`, `pipeline 8`, `parallel 1`, `compute 1`, `hud 0`; `scene gate` or `scene plasma`, `preset 0`; `lcd 40/80/40` and `bench 96` at each clock. Firmware warmup 30; one fixed simulation step per present. Each window covered 96 accepted samples, roughly 3.5–4.0 seconds for the sampled frames. All six windows had matching per-effect benchmark controls, state/frame hashes and 7,372,800 transmitted pixels per window. No external commands during benchmark windows.

| Effect | MHz | Presents/s | Interval median / p95 ms | Raster median ms | DMA wait median ms |
|---|---:|---:|---:|---:|---:|
| gate | 40 | 24.391 | 40.998 / 41.124 | 34.548 | 1.157 |
| gate | 80 | 24.997 | 40.005 / 40.044 | 34.546 | 0.643 |
| gate | 40 | 24.395 | 40.992 / 41.115 | 34.550 | 1.157 |
| plasma | 40 | 26.398 | 37.882 / 38.134 | 30.366 | 1.141 |
| plasma | 80 | 27.002 | 37.034 / 37.137 | 30.365 | 0.625 |
| plasma | 40 | 26.348 | 37.953 / 38.125 | 30.367 | 1.137 |

**Finding.** Relative to mean of the two 40 MHz controls, 80 MHz gains 2.48% Gate and 2.39% Plasma. Raster stays at 34.5 and 30.4 ms respectively while measured DMA wait falls by about 0.51 ms. Against the [prior serial/window run](README.md) at 40 MHz, the combined dual-core/stream configuration improves from roughly 13.5 to 24.4 presents/s for Gate, and 15.0 to 26.4 for Plasma. The hashes match that earlier run, but the combined change does **not** isolate the contribution of streaming vs raster-worker vs compute-worker flags. CPU raster time dominates these two effects even at 80 MHz.

**Restoration and limits.** Re-read original Gate/preset 0, HUD on, serial/window, 30 cap, 40 MHz and unchanged other exposed configuration. Input drop counter remained zero; lifetime telemetry drops moved from 2 to 3 across the full run, with all six sampled windows intact. No optical stability, finger-to-display latency, multi-panel qualification or persistent-default change. For a more discriminating LCD test, use a verified lower-raster-cost effect and match the rendering controls; separately isolate the parallel raster and streaming flags rather than claiming which accounts for the combined speedup.

<details>
<summary>Sanitized metrics and settings</summary>

```json
{
  "rows": [
    {
      "scene": "gate",
      "mhz": 40,
      "n": 96,
      "fps": 24.391,
      "stats": {
        "interval_us": {
          "p50": 40998,
          "p95": 41124,
          "max": 41148
        },
        "present_us": {
          "p50": 39576.5,
          "p95": 39659,
          "max": 39678
        },
        "wait_us": {
          "p50": 1156.5,
          "p95": 1166,
          "max": 1175
        },
        "raster_us": {
          "p50": 34548,
          "p95": 34588,
          "max": 34604
        },
        "service_gap_us": {
          "p50": 1374,
          "p95": 1382,
          "max": 1383
        }
      },
      "hashes": {
        "state_hash": "65c2b8381fcb096f",
        "frame_hash": "708ac33c6bbb0810"
      },
      "transmitted_pixels": 7372800,
      "settings": {
        "scene": "gate",
        "preset": 0,
        "model": "default",
        "palette": 0,
        "seed": 1195463749,
        "x": 0.5,
        "y": 0.5,
        "horizon_override_row": -1,
        "hud": false,
        "strip_rows": 8,
        "parallel": true,
        "compute": true,
        "transport": "stream",
        "damage": false,
        "cap_fps": 0
      },
      "telemetry_drops": 2
    },
    {
      "scene": "gate",
      "mhz": 80,
      "n": 96,
      "fps": 24.997,
      "stats": {
        "interval_us": {
          "p50": 40004.5,
          "p95": 40044,
          "max": 41003
        },
        "present_us": {
          "p50": 39046.5,
          "p95": 39096,
          "max": 39106
        },
        "wait_us": {
          "p50": 643,
          "p95": 647,
          "max": 648
        },
        "raster_us": {
          "p50": 34546,
          "p95": 34584,
          "max": 34620
        },
        "service_gap_us": {
          "p50": 1376,
          "p95": 1380,
          "max": 1381
        }
      },
      "hashes": {
        "state_hash": "65c2b8381fcb096f",
        "frame_hash": "708ac33c6bbb0810"
      },
      "transmitted_pixels": 7372800,
      "settings": {
        "scene": "gate",
        "preset": 0,
        "model": "default",
        "palette": 0,
        "seed": 1195463749,
        "x": 0.5,
        "y": 0.5,
        "horizon_override_row": -1,
        "hud": false,
        "strip_rows": 8,
        "parallel": true,
        "compute": true,
        "transport": "stream",
        "damage": false,
        "cap_fps": 0
      },
      "telemetry_drops": 2
    },
    {
      "scene": "gate",
      "mhz": 40,
      "n": 96,
      "fps": 24.395,
      "stats": {
        "interval_us": {
          "p50": 40992,
          "p95": 41115,
          "max": 41152
        },
        "present_us": {
          "p50": 39575,
          "p95": 39663,
          "max": 39678
        },
        "wait_us": {
          "p50": 1157,
          "p95": 1165,
          "max": 1168
        },
        "raster_us": {
          "p50": 34550,
          "p95": 34592,
          "max": 34608
        },
        "service_gap_us": {
          "p50": 1375,
          "p95": 1382,
          "max": 1382
        }
      },
      "hashes": {
        "state_hash": "65c2b8381fcb096f",
        "frame_hash": "708ac33c6bbb0810"
      },
      "transmitted_pixels": 7372800,
      "settings": {
        "scene": "gate",
        "preset": 0,
        "model": "default",
        "palette": 0,
        "seed": 1195463749,
        "x": 0.5,
        "y": 0.5,
        "horizon_override_row": -1,
        "hud": false,
        "strip_rows": 8,
        "parallel": true,
        "compute": true,
        "transport": "stream",
        "damage": false,
        "cap_fps": 0
      },
      "telemetry_drops": 2
    },
    {
      "scene": "plasma",
      "mhz": 40,
      "n": 96,
      "fps": 26.398,
      "stats": {
        "interval_us": {
          "p50": 37881.5,
          "p95": 38134,
          "max": 38181
        },
        "present_us": {
          "p50": 36077,
          "p95": 36184,
          "max": 36213
        },
        "wait_us": {
          "p50": 1141,
          "p95": 1147,
          "max": 1149
        },
        "raster_us": {
          "p50": 30365.5,
          "p95": 30413,
          "max": 30456
        },
        "service_gap_us": {
          "p50": 1265,
          "p95": 1287,
          "max": 1292
        }
      },
      "hashes": {
        "state_hash": "cb88fbbc77581722",
        "frame_hash": "1f2e4fed9c768860"
      },
      "transmitted_pixels": 7372800,
      "settings": {
        "scene": "plasma",
        "preset": 0,
        "model": "default",
        "palette": 0,
        "seed": 1347174739,
        "x": 0.5,
        "y": 0.5,
        "horizon_override_row": -1,
        "hud": false,
        "strip_rows": 8,
        "parallel": true,
        "compute": true,
        "transport": "stream",
        "damage": false,
        "cap_fps": 0
      },
      "telemetry_drops": 3
    },
    {
      "scene": "plasma",
      "mhz": 80,
      "n": 96,
      "fps": 27.002,
      "stats": {
        "interval_us": {
          "p50": 37034,
          "p95": 37137,
          "max": 37187
        },
        "present_us": {
          "p50": 35564.5,
          "p95": 35667,
          "max": 35711
        },
        "wait_us": {
          "p50": 625,
          "p95": 632,
          "max": 633
        },
        "raster_us": {
          "p50": 30365,
          "p95": 30411,
          "max": 30431
        },
        "service_gap_us": {
          "p50": 1267.5,
          "p95": 1285,
          "max": 1288
        }
      },
      "hashes": {
        "state_hash": "cb88fbbc77581722",
        "frame_hash": "1f2e4fed9c768860"
      },
      "transmitted_pixels": 7372800,
      "settings": {
        "scene": "plasma",
        "preset": 0,
        "model": "default",
        "palette": 0,
        "seed": 1347174739,
        "x": 0.5,
        "y": 0.5,
        "horizon_override_row": -1,
        "hud": false,
        "strip_rows": 8,
        "parallel": true,
        "compute": true,
        "transport": "stream",
        "damage": false,
        "cap_fps": 0
      },
      "telemetry_drops": 3
    },
    {
      "scene": "plasma",
      "mhz": 40,
      "n": 96,
      "fps": 26.348,
      "stats": {
        "interval_us": {
          "p50": 37953.5,
          "p95": 38125,
          "max": 38159
        },
        "present_us": {
          "p50": 36084.5,
          "p95": 36197,
          "max": 36203
        },
        "wait_us": {
          "p50": 1137,
          "p95": 1143,
          "max": 1145
        },
        "raster_us": {
          "p50": 30367,
          "p95": 30408,
          "max": 30423
        },
        "service_gap_us": {
          "p50": 1271,
          "p95": 1289,
          "max": 1292
        }
      },
      "hashes": {
        "state_hash": "cb88fbbc77581722",
        "frame_hash": "1f2e4fed9c768860"
      },
      "transmitted_pixels": 7372800,
      "settings": {
        "scene": "plasma",
        "preset": 0,
        "model": "default",
        "palette": 0,
        "seed": 1347174739,
        "x": 0.5,
        "y": 0.5,
        "horizon_override_row": -1,
        "hud": false,
        "strip_rows": 8,
        "parallel": true,
        "compute": true,
        "transport": "stream",
        "damage": false,
        "cap_fps": 0
      },
      "telemetry_drops": 3
    }
  ],
  "initial": {
    "source": "31d39fdc0f3d",
    "scene": "gate",
    "preset": 0,
    "model": "default",
    "palette": 0,
    "x": 0.5,
    "y": 0.5,
    "paused": false,
    "hud": true,
    "transport": "window",
    "cap_fps": 30,
    "strip_rows": 8,
    "parallel": false,
    "compute": false,
    "damage": false,
    "lcd_hz": 40000000,
    "input_drops": 0,
    "telemetry_drops": 2
  },
  "probe": {
    "type": "lcd_gram_probe",
    "pass": true,
    "active_hz": 40000000,
    "read_hz": 4000000,
    "pixels_per_pattern": 76800,
    "reference_errors": [
      0,
      0,
      0
    ],
    "fast_errors": [
      0,
      0,
      0
    ],
    "return_errors": 0,
    "reference_pattern_write_us": [
      38453,
      38418,
      38391
    ],
    "fast_pattern_write_us": [
      23196,
      23011,
      23014
    ],
    "return_pattern_write_us": 38413
  },
  "restored": {
    "source": "31d39fdc0f3d",
    "scene": "gate",
    "preset": 0,
    "model": "default",
    "palette": 0,
    "x": 0.5,
    "y": 0.5,
    "paused": false,
    "hud": true,
    "transport": "window",
    "cap_fps": 30,
    "strip_rows": 8,
    "parallel": false,
    "compute": false,
    "damage": false,
    "lcd_hz": 40000000,
    "input_drops": 0,
    "telemetry_drops": 3
  }
}
```
</details>
