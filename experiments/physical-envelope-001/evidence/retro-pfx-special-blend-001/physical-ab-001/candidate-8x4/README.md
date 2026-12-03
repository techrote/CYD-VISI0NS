# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e`  
Source provenance: `PROVENANCE,source_digest=ff769721be5a7bd2e5c350f3f1cccd66e38586874116269ab1afd4cae7dcf2d8,sketch_md5=6cf85b1ae2b8f9fe61adf98b03f7ccff,build=Dec  2 2026 21:15:50`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `16` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 290,593/290,594 | 290,600/290,601 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 290,593/290,594 | 290,600/290,600 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 290,593/290,594 | 290,600/290,601 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 290,593/290,594 | 290,600/290,600 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 290,593/290,594 | 290,600/290,600 | 236,236/110,580/226,328 (integrity=1) | MISS |

Snapshots: 2 LCD GRAM readbacks. Raw samples: 600. Raw serial SHA-256: `0e4930d2ed183ce9b448e07e41407d6dbf748f2c097d941a8c34d08d1505e2da`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-8-blend-1-detail-4-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-8-blend-1-detail-4.png)
