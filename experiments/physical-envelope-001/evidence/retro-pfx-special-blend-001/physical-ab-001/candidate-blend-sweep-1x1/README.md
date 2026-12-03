# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e`  
Source provenance: `PROVENANCE,source_digest=ff769721be5a7bd2e5c350f3f1cccd66e38586874116269ab1afd4cae7dcf2d8,sketch_md5=6cf85b1ae2b8f9fe61adf98b03f7ccff,build=Dec  2 2026 21:15:50`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `16` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=0, detail=1 | 35,258/35,266 | 35,264/35,272 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=0, detail=1 | 35,258/35,266 | 35,264/35,272 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=0, detail=1 | 35,258/35,266 | 35,264/35,272 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 0 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=0, detail=1 | 35,258/35,266 | 35,264/35,272 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 0 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=0, detail=1 | 35,258/35,266 | 35,264/35,272 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 1 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 36,235/36,242 | 36,241/36,249 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 1 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 36,235/36,243 | 36,241/36,249 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 1 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 36,235/36,243 | 36,241/36,249 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 1 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 36,234/36,242 | 36,241/36,249 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 1 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 36,235/36,243 | 36,241/36,249 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 2 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=2, detail=1 | 33,979/33,982 | 33,986/33,988 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 2 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=2, detail=1 | 33,979/33,982 | 33,985/33,988 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 2 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=2, detail=1 | 33,979/33,982 | 33,986/33,988 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 2 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=2, detail=1 | 33,979/33,981 | 33,985/33,988 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 2 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=2, detail=1 | 33,979/33,982 | 33,985/33,988 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 3 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,976 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 3 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,975 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 3 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,976 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 3 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,976 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 3 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 33,968/33,969 | 33,975/33,976 | 236,236/110,580/226,328 (integrity=1) | PASS |

Snapshots: 8 LCD GRAM readbacks. Raw samples: 2400. Raw serial SHA-256: `2a273a31f1f93f9c1e263f6a9230e2e40b8eca4ea242ae59b1df288a6af18069`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-0-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-0-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-1-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-1-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-2-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-2-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-3-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-3-detail-1.png)
