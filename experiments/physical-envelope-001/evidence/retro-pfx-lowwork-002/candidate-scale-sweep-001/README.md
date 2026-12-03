# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `9cf57d3dd401e3621ee680fe119effbe59d5312d37f1d71f7fd7a71f0d35fefe`  
Source provenance: `PROVENANCE,source_digest=a5aaa771c4d3d73d1922ce9bb765d87a6a76baae639f713dd10893c0b33e0ef3,sketch_md5=b9d170cf7fecf17751fcf267e22e40e2,build=Dec  3 2026 02:31:09`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `30` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=64, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=64, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=64, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 1 | 0 | phase=0, speed=8, hue=128, scale_q8=304, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 1 | 1 | phase=0, speed=8, hue=128, scale_q8=304, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 1 | 2 | phase=0, speed=8, hue=128, scale_q8=304, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 2 | 0 | phase=0, speed=8, hue=128, scale_q8=544, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 2 | 1 | phase=0, speed=8, hue=128, scale_q8=544, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,771 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 2 | 2 | phase=0, speed=8, hue=128, scale_q8=544, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 3 | 0 | phase=0, speed=8, hue=128, scale_q8=784, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 3 | 1 | phase=0, speed=8, hue=128, scale_q8=784, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 3 | 2 | phase=0, speed=8, hue=128, scale_q8=784, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 4 | 0 | phase=0, speed=8, hue=128, scale_q8=1024, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 4 | 1 | phase=0, speed=8, hue=128, scale_q8=1024, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 4 | 2 | phase=0, speed=8, hue=128, scale_q8=1024, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |

Snapshots: 5 LCD GRAM readbacks. Raw samples: 1800. Raw serial SHA-256: `e4b0aaa2efa935a3558b7e29d041bc7e325f865f314cff40932c6f7efb1c7a78`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-64-layers-1-blend-3-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-0-speed-8-hue-128-scale_q8-304-layers-1-blend-3-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-0-speed-8-hue-128-scale_q8-544-layers-1-blend-3-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-0-speed-8-hue-128-scale_q8-784-layers-1-blend-3-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0004-phase-0-speed-8-hue-128-scale_q8-1024-layers-1-blend-3-detail-1.png)
