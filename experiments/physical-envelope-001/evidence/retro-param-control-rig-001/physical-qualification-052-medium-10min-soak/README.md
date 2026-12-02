# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `18` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,139/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 5 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 6 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 7 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 8 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 9 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 10 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 11 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 12 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,139/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 13 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 14 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 15 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 16 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 17 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,139/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 18 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 19 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |

Snapshots: 2 LCD GRAM readbacks. Raw samples: 2400. Raw serial SHA-256: `acfec6dcd8363b45bca3eeefdac258eaa32012e5700576686c956025e4d5a7f0`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-2-blend-1-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-2-blend-1-detail-1.png)
