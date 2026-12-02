# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `52d133b5deeecc62055486b33f9717d7befe1a171006ce2b39035083c06ae7cd`  
Source provenance: `PROVENANCE,source_digest=13086e686ac757f927293992b79af8108ca2d2420d5106fc38d6c37f96c09bde,sketch_md5=6bfe330fb9c0a2c554098adf68596444,build=Dec  2 2026 20:04:20`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `24` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 44,304/44,311 | 44,310/44,318 | 222,796/110,580/212,940 (integrity=1) | MISS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 44,304/44,311 | 44,310/44,318 | 222,796/110,580/212,940 (integrity=1) | MISS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 44,304/44,311 | 44,310/44,318 | 222,796/110,580/212,940 (integrity=1) | MISS |
| 0 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 44,304/44,311 | 44,310/44,318 | 222,796/110,580/212,940 (integrity=1) | MISS |
| 0 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 44,304/44,311 | 44,310/44,318 | 222,796/110,580/212,940 (integrity=1) | MISS |

Snapshots: 2 LCD GRAM readbacks. Raw samples: 600. Raw serial SHA-256: `a5bf007e3ad12fbd6c7b0a3245c6a19604cb7495ce2ff71e17474308886080f4`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-1-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-1-detail-1.png)
