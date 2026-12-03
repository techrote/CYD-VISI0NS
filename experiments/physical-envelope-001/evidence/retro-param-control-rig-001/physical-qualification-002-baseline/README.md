# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `24` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=2, hue=0, scale_q8=256, layers=3, blend=1, detail=2 | 89,436/89,444 | 89,443/89,450 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 0 | 1 | phase=0, speed=2, hue=0, scale_q8=256, layers=3, blend=1, detail=2 | 89,436/89,444 | 89,443/89,450 | 236,236/110,580/226,380 (integrity=1) | MISS |
| 0 | 2 | phase=0, speed=2, hue=0, scale_q8=256, layers=3, blend=1, detail=2 | 89,436/89,444 | 89,443/89,450 | 236,236/110,580/226,380 (integrity=1) | MISS |

Snapshots: 1 LCD GRAM readbacks. Raw samples: 360. Raw serial SHA-256: `d579dc5c9fe13d023962028f3960c81cf783a84641bc924ffad3fe16dfb14ead`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-2-hue-0-scale_q8-256-layers-3-blend-1-detail-2.png)
