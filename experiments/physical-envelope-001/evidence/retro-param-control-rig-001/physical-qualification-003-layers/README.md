# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `24` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=2, hue=0, scale_q8=256, layers=1, blend=1, detail=2 | 48,486/48,493 | 48,493/48,500 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 1 | phase=0, speed=2, hue=0, scale_q8=256, layers=1, blend=1, detail=2 | 48,486/48,494 | 48,492/48,500 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 2 | phase=0, speed=2, hue=0, scale_q8=256, layers=1, blend=1, detail=2 | 48,486/48,493 | 48,492/48,499 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 1 | 0 | phase=0, speed=2, hue=0, scale_q8=256, layers=3, blend=1, detail=2 | 89,436/89,444 | 89,443/89,450 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 1 | 1 | phase=0, speed=2, hue=0, scale_q8=256, layers=3, blend=1, detail=2 | 89,436/89,444 | 89,443/89,450 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 1 | 2 | phase=0, speed=2, hue=0, scale_q8=256, layers=3, blend=1, detail=2 | 89,436/89,444 | 89,443/89,450 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 2 | 0 | phase=0, speed=2, hue=0, scale_q8=256, layers=5, blend=1, detail=2 | 130,056/130,062 | 130,062/130,068 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 2 | 1 | phase=0, speed=2, hue=0, scale_q8=256, layers=5, blend=1, detail=2 | 130,055/130,062 | 130,062/130,069 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 2 | 2 | phase=0, speed=2, hue=0, scale_q8=256, layers=5, blend=1, detail=2 | 130,055/130,061 | 130,062/130,068 | 236,236/110,580/226,328 (integrity=1) | MISS |

Snapshots: 0 LCD GRAM readbacks. Raw samples: 1080. Raw serial SHA-256: `3d5e3a5c15f0cf6062cc6418a24ab222fd89afbee4b96b87425d2ec3a1837d03`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.
