# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `9cf57d3dd401e3621ee680fe119effbe59d5312d37f1d71f7fd7a71f0d35fefe`  
Source provenance: `PROVENANCE,source_digest=a5aaa771c4d3d73d1922ce9bb765d87a6a76baae639f713dd10893c0b33e0ef3,sketch_md5=b9d170cf7fecf17751fcf267e22e40e2,build=Dec  3 2026 02:31:09`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `30` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,772 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 1 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=3, detail=1 | 42,684/42,687 | 42,690/42,693 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 1 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=3, detail=1 | 42,684/42,687 | 42,691/42,693 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 1 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=3, detail=1 | 42,684/42,687 | 42,690/42,693 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 1 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=3, detail=1 | 42,684/42,687 | 42,690/42,693 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 1 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=2, blend=3, detail=1 | 42,684/42,686 | 42,690/42,693 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 2 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=3, blend=3, detail=1 | 52,993/52,994 | 53,000/53,000 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 2 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=3, blend=3, detail=1 | 52,994/52,994 | 53,000/53,001 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 2 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=3, blend=3, detail=1 | 52,993/52,995 | 52,999/53,001 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 2 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=3, blend=3, detail=1 | 52,994/52,995 | 53,000/53,001 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 2 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=3, blend=3, detail=1 | 52,993/52,995 | 52,999/53,001 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 3 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=3, detail=1 | 63,302/63,310 | 63,308/63,316 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 3 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=3, detail=1 | 63,302/63,310 | 63,308/63,316 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 3 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=3, detail=1 | 63,302/63,310 | 63,308/63,316 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 3 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=3, detail=1 | 63,302/63,310 | 63,308/63,316 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 3 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=3, detail=1 | 63,302/63,310 | 63,308/63,316 | 235,404/110,580/225,548 (integrity=1) | MISS |

Snapshots: 4 LCD GRAM readbacks. Raw samples: 2400. Raw serial SHA-256: `43608d8e076cfda75e2fd857758160a38b5d2e5edbf001bad420a080ef3c6990`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-3-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-0-speed-8-hue-128-scale_q8-512-layers-2-blend-3-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-0-speed-8-hue-128-scale_q8-512-layers-3-blend-3-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-0-speed-8-hue-128-scale_q8-512-layers-4-blend-3-detail-1.png)
