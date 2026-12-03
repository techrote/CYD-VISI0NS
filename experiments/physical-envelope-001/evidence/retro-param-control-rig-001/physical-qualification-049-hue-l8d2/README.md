# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `18` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=16384, speed=4, hue=0, scale_q8=512, layers=8, blend=1, detail=2 | 190,987/190,987 | 190,993/190,994 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 0 | 1 | phase=16384, speed=4, hue=0, scale_q8=512, layers=8, blend=1, detail=2 | 190,987/190,987 | 190,993/190,994 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 0 | 2 | phase=16384, speed=4, hue=0, scale_q8=512, layers=8, blend=1, detail=2 | 190,987/190,988 | 190,993/190,994 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 1 | 0 | phase=16384, speed=4, hue=127, scale_q8=512, layers=8, blend=1, detail=2 | 190,987/190,987 | 190,993/190,994 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 1 | 1 | phase=16384, speed=4, hue=127, scale_q8=512, layers=8, blend=1, detail=2 | 190,987/190,987 | 190,993/190,994 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 1 | 2 | phase=16384, speed=4, hue=127, scale_q8=512, layers=8, blend=1, detail=2 | 190,987/190,987 | 190,993/190,994 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 0 | phase=16384, speed=4, hue=254, scale_q8=512, layers=8, blend=1, detail=2 | 190,987/190,987 | 190,993/190,994 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 1 | phase=16384, speed=4, hue=254, scale_q8=512, layers=8, blend=1, detail=2 | 190,987/190,988 | 190,993/190,994 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 2 | phase=16384, speed=4, hue=254, scale_q8=512, layers=8, blend=1, detail=2 | 190,987/190,988 | 190,993/190,994 | 235,276/110,580/160,776 (integrity=1) | MISS |

Snapshots: 3 LCD GRAM readbacks. Raw samples: 1080. Raw serial SHA-256: `6253e858fd300699840e86602971b9adfe7acf4efb77f2ae61a4694fdf28463d`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-16384-speed-4-hue-0-scale_q8-512-layers-8-blend-1-detail-2.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-16384-speed-4-hue-127-scale_q8-512-layers-8-blend-1-detail-2.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-16384-speed-4-hue-254-scale_q8-512-layers-8-blend-1-detail-2.png)
