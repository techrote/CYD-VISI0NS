# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `16` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=0, detail=1 | 40,763/40,765 | 40,769/40,772 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=0, detail=1 | 40,763/40,765 | 40,769/40,772 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=0, detail=1 | 40,763/40,765 | 40,769/40,772 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 0 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=0, detail=1 | 40,763/40,765 | 40,769/40,772 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 0 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=0, detail=1 | 40,763/40,765 | 40,769/40,772 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 1 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 38,491/38,497 | 38,500/38,503 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 1 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 38,490/38,497 | 38,497/38,504 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 1 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 38,490/38,498 | 38,497/38,504 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 1 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 38,491/38,497 | 38,497/38,503 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 1 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 38,491/38,497 | 38,497/38,503 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 2 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=2, detail=1 | 40,109/40,116 | 40,115/40,122 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 2 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=2, detail=1 | 40,109/40,116 | 40,115/40,123 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 2 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=2, detail=1 | 40,109/40,115 | 40,115/40,123 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 2 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=2, detail=1 | 40,109/40,115 | 40,115/40,122 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 2 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=2, detail=1 | 40,109/40,116 | 40,115/40,123 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 3 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 38,490/38,498 | 38,496/38,504 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 3 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 38,490/38,498 | 38,497/38,504 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 3 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 38,491/38,498 | 38,497/38,504 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 3 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 38,490/38,498 | 38,497/38,504 | 236,236/110,580/226,380 (integrity=1) | PASS |
| 3 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 38,489/38,498 | 38,496/38,504 | 236,236/110,580/226,380 (integrity=1) | PASS |

Snapshots: 8 LCD GRAM readbacks. Raw samples: 2400. Raw serial SHA-256: `44ae1b3c52d51380fc6e47e00057117c6adb6c83f9521d5ee3a3ce0b149f3034`.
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
