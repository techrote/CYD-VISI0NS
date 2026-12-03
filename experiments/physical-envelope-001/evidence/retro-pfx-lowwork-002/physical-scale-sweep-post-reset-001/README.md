# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e`  
Source provenance: `PROVENANCE,source_digest=ff769721be5a7bd2e5c350f3f1cccd66e38586874116269ab1afd4cae7dcf2d8,sketch_md5=6cf85b1ae2b8f9fe61adf98b03f7ccff,build=Dec  2 2026 21:15:50`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `29` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=64, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,975 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=64, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,975 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=64, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,975 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 1 | 0 | phase=0, speed=8, hue=128, scale_q8=304, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,975 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 1 | 1 | phase=0, speed=8, hue=128, scale_q8=304, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,975 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 1 | 2 | phase=0, speed=8, hue=128, scale_q8=304, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,976 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 2 | 0 | phase=0, speed=8, hue=128, scale_q8=544, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,975 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 2 | 1 | phase=0, speed=8, hue=128, scale_q8=544, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,975 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 2 | 2 | phase=0, speed=8, hue=128, scale_q8=544, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,975 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 3 | 0 | phase=0, speed=8, hue=128, scale_q8=784, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,976 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 3 | 1 | phase=0, speed=8, hue=128, scale_q8=784, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,975 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 3 | 2 | phase=0, speed=8, hue=128, scale_q8=784, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,976 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 4 | 0 | phase=0, speed=8, hue=128, scale_q8=1024, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,975 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 4 | 1 | phase=0, speed=8, hue=128, scale_q8=1024, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,975 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 4 | 2 | phase=0, speed=8, hue=128, scale_q8=1024, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,975 | 236,236/110,580/226,328 (integrity=1) | PASS |

Snapshots: 5 LCD GRAM readbacks. Raw samples: 1800. Raw serial SHA-256: `503e7e762de0790a80e7f6f43427958cd305308dccad1b69b0f77a5ad6be2255`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-64-layers-1-blend-3-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-0-speed-8-hue-128-scale_q8-304-layers-1-blend-3-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-0-speed-8-hue-128-scale_q8-544-layers-1-blend-3-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-0-speed-8-hue-128-scale_q8-784-layers-1-blend-3-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0004-phase-0-speed-8-hue-128-scale_q8-1024-layers-1-blend-3-detail-1.png)
