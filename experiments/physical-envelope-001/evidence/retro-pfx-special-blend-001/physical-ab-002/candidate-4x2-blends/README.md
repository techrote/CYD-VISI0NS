# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e`  
Source provenance: `PROVENANCE,source_digest=ff769721be5a7bd2e5c350f3f1cccd66e38586874116269ab1afd4cae7dcf2d8,sketch_md5=6cf85b1ae2b8f9fe61adf98b03f7ccff,build=Dec  2 2026 21:15:50`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `16` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=0, detail=2 | 98,125/98,133 | 98,131/98,139 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=0, detail=2 | 98,125/98,132 | 98,131/98,139 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=0, detail=2 | 98,125/98,132 | 98,131/98,139 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 0 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=0, detail=2 | 98,125/98,133 | 98,131/98,139 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 0 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=0, detail=2 | 98,125/98,133 | 98,131/98,139 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 1 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 99,744/99,746 | 99,751/99,755 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 1 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 99,744/99,746 | 99,751/99,755 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 1 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 99,744/99,746 | 99,751/99,755 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 1 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 99,743/99,745 | 99,749/99,752 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 1 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 99,744/99,745 | 99,750/99,752 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 2 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=2, detail=2 | 104,253/104,260 | 104,259/104,267 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 2 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=2, detail=2 | 104,253/104,260 | 104,259/104,267 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 2 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=2, detail=2 | 104,253/104,261 | 104,259/104,266 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 2 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=2, detail=2 | 104,253/104,260 | 104,259/104,267 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 2 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=2, detail=2 | 104,253/104,261 | 104,259/104,266 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 3 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=3, detail=2 | 97,157/97,165 | 97,163/97,171 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 3 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=3, detail=2 | 97,157/97,164 | 97,163/97,171 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 3 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=3, detail=2 | 97,157/97,164 | 97,163/97,171 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 3 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=3, detail=2 | 97,157/97,164 | 97,163/97,171 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 3 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=3, detail=2 | 97,157/97,165 | 97,163/97,171 | 236,236/110,580/226,380 (integrity=1) | MISS |

Snapshots: 8 LCD GRAM readbacks. Raw samples: 2400. Raw serial SHA-256: `eebf104e7fb1202c1ef0aea013358f11dd7ae2beb7da347059d05b3bd45bbf93`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-4-blend-0-detail-2-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-4-blend-0-detail-2.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-0-speed-8-hue-128-scale_q8-512-layers-4-blend-1-detail-2-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-0-speed-8-hue-128-scale_q8-512-layers-4-blend-1-detail-2.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-0-speed-8-hue-128-scale_q8-512-layers-4-blend-2-detail-2-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-0-speed-8-hue-128-scale_q8-512-layers-4-blend-2-detail-2.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-0-speed-8-hue-128-scale_q8-512-layers-4-blend-3-detail-2-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-0-speed-8-hue-128-scale_q8-512-layers-4-blend-3-detail-2.png)
