# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'legacy', 'rows': 4, 'pipe': 0}`

Target: `16` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 325,287/325,459 | 325,294/325,466 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 0 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 325,292/325,464 | 325,299/325,470 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 0 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 325,293/325,456 | 325,300/325,468 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 0 | 3 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 325,291/325,470 | 325,297/325,477 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 0 | 4 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 325,294/325,463 | 325,299/325,469 | 235,276/110,580/160,776 (integrity=1) | MISS |

Snapshots: 0 LCD GRAM readbacks. Raw samples: 600. Raw serial SHA-256: `5b4d67b7cd2360d803fbfcb92a73d883fadecca2eb8e0ea295d14cdff1eeb0a1`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.
