# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `52d133b5deeecc62055486b33f9717d7befe1a171006ce2b39035083c06ae7cd`  
Source provenance: `PROVENANCE,source_digest=13086e686ac757f927293992b79af8108ca2d2420d5106fc38d6c37f96c09bde,sketch_md5=6bfe330fb9c0a2c554098adf68596444,build=Dec  2 2026 20:04:20`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `18` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 145,537/145,539 | 145,543/145,545 | 222,796/110,580/212,888 (integrity=1) | MISS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 145,537/145,539 | 145,543/145,545 | 222,796/110,580/212,888 (integrity=1) | MISS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 145,537/145,539 | 145,544/145,545 | 222,796/110,580/212,888 (integrity=1) | MISS |
| 0 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 145,537/145,539 | 145,543/145,545 | 222,796/110,580/212,888 (integrity=1) | MISS |
| 0 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 145,537/145,539 | 145,544/145,546 | 222,796/110,580/212,888 (integrity=1) | MISS |

Snapshots: 2 LCD GRAM readbacks. Raw samples: 600. Raw serial SHA-256: `4a11b1f20db49fa4b806003d5b6a176f03b946fa005d1fb520c5134052a3f6b9`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-4-blend-1-detail-2-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-4-blend-1-detail-2.png)
