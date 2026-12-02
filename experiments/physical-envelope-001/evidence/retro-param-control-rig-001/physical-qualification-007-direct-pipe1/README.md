# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'direct', 'rows': 16, 'pipe': 1}`

Target: `26` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=2, hue=0, scale_q8=256, layers=1, blend=1, detail=1 | 38,704/38,706 | 38,710/38,712 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 1 | phase=0, speed=2, hue=0, scale_q8=256, layers=1, blend=1, detail=1 | 38,704/38,706 | 38,711/38,712 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 2 | phase=0, speed=2, hue=0, scale_q8=256, layers=1, blend=1, detail=1 | 38,704/38,705 | 38,710/38,712 | 236,236/110,580/226,328 (integrity=1) | MISS |

Snapshots: 0 LCD GRAM readbacks. Raw samples: 360. Raw serial SHA-256: `d83959ba2630a4b41c83b6d90fae5daa62d3cb4d2958d191954b5b279d79217b`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.
