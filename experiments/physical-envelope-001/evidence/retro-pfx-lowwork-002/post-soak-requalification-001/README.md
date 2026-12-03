# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `9cf57d3dd401e3621ee680fe119effbe59d5312d37f1d71f7fd7a71f0d35fefe`  
Source provenance: `PROVENANCE,source_digest=a5aaa771c4d3d73d1922ce9bb765d87a6a76baae639f713dd10893c0b33e0ef3,sketch_md5=b9d170cf7fecf17751fcf267e22e40e2,build=Dec  3 2026 02:31:09`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `30` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 5 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 6 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 7 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 8 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 9 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 10 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 11 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 12 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 13 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 14 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 15 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 16 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 17 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 18 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,771 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 19 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |

Snapshots: 2 LCD GRAM readbacks. Raw samples: 2400. Raw serial SHA-256: `a3d952ac1bbc999a4c646e992ba60d380957b82b3dc6a8ea1c9736133b228679`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-3-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-3-detail-1.png)
