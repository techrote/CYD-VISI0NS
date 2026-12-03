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
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,764 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 0 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,758/30,763 | 30,765/30,770 | 235,404/110,580/225,548 (integrity=1) | PASS |
| 1 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=2 | 41,057/41,064 | 41,064/41,071 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 1 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=2 | 41,057/41,064 | 41,064/41,071 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 1 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=2 | 41,057/41,065 | 41,064/41,071 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 1 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=2 | 41,057/41,065 | 41,064/41,071 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 1 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=2 | 41,057/41,065 | 41,064/41,071 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 2 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=3 | 47,518/47,520 | 47,524/47,527 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 2 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=3 | 47,518/47,520 | 47,524/47,527 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 2 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=3 | 47,518/47,520 | 47,524/47,527 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 2 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=3 | 47,518/47,520 | 47,524/47,527 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 2 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=3 | 47,518/47,520 | 47,524/47,527 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 3 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=4 | 54,611/54,613 | 54,618/54,620 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 3 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=4 | 54,611/54,613 | 54,617/54,620 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 3 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=4 | 54,611/54,613 | 54,618/54,620 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 3 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=4 | 54,611/54,613 | 54,617/54,620 | 235,404/110,580/225,548 (integrity=1) | MISS |
| 3 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=4 | 54,611/54,613 | 54,617/54,620 | 235,404/110,580/225,548 (integrity=1) | MISS |

Snapshots: 4 LCD GRAM readbacks. Raw samples: 2400. Raw serial SHA-256: `7889945326c8fc99b2dfb71f2fd03d77771ba5a5466938c78136095da21b137c`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-3-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-3-detail-2.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-3-detail-3.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-0-speed-8-hue-128-scale_q8-512-layers-1-blend-3-detail-4.png)
