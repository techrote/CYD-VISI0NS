# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 0}`

Target: `26` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=2, hue=0, scale_q8=256, layers=1, blend=1, detail=1 | 40,548/40,555 | 40,554/40,561 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 1 | phase=0, speed=2, hue=0, scale_q8=256, layers=1, blend=1, detail=1 | 40,551/40,555 | 40,557/40,561 | 236,236/110,580/226,328 (integrity=1) | MISS |
| 0 | 2 | phase=0, speed=2, hue=0, scale_q8=256, layers=1, blend=1, detail=1 | 40,547/40,554 | 40,554/40,561 | 236,236/110,580/226,328 (integrity=1) | MISS |

Snapshots: 0 LCD GRAM readbacks. Raw samples: 360. Raw serial SHA-256: `a33eb10e2b88550152cab1db87d28c72b8a1f9848bfe43fc92d3c1b466abb341`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.
