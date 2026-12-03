# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `16` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=0, detail=4 | 384,425/384,433 | 384,432/384,439 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=0, detail=4 | 384,425/384,433 | 384,432/384,439 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=0, detail=4 | 384,425/384,433 | 384,432/384,439 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=0, detail=4 | 384,425/384,433 | 384,432/384,439 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=0, detail=4 | 384,425/384,433 | 384,432/384,439 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 1 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 312,209/312,216 | 312,215/312,222 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 1 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 312,209/312,216 | 312,215/312,222 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 1 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 312,209/312,216 | 312,215/312,222 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 1 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 312,209/312,216 | 312,215/312,222 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 1 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 312,209/312,216 | 312,215/312,222 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 2 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=2, detail=4 | 371,534/371,535 | 371,540/371,541 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 2 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=2, detail=4 | 371,534/371,535 | 371,540/371,541 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 2 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=2, detail=4 | 371,534/371,535 | 371,540/371,541 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 2 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=2, detail=4 | 371,534/371,535 | 371,540/371,541 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 2 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=2, detail=4 | 371,534/371,535 | 371,540/371,541 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 3 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=3, detail=4 | 312,208/312,216 | 312,215/312,222 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 3 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=3, detail=4 | 312,209/312,216 | 312,215/312,223 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 3 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=3, detail=4 | 312,209/312,216 | 312,215/312,222 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 3 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=3, detail=4 | 312,209/312,216 | 312,215/312,222 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 3 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=8, blend=3, detail=4 | 312,208/312,216 | 312,215/312,222 | 236,236/110,580/226,328 (integrity=1) | MISS |

Snapshots: 8 LCD GRAM readbacks. Raw samples: 2400. Raw serial SHA-256: `a13d1042b17a255c91e1c5f39136c56df8bfe68d22195bb4ab6cfc313956f05a`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-8-blend-0-detail-4-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-8-blend-0-detail-4.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-0-speed-8-hue-128-scale_q8-512-layers-8-blend-1-detail-4-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-0-speed-8-hue-128-scale_q8-512-layers-8-blend-1-detail-4.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-0-speed-8-hue-128-scale_q8-512-layers-8-blend-2-detail-4-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-0-speed-8-hue-128-scale_q8-512-layers-8-blend-2-detail-4.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-0-speed-8-hue-128-scale_q8-512-layers-8-blend-3-detail-4-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-0-speed-8-hue-128-scale_q8-512-layers-8-blend-3-detail-4.png)
