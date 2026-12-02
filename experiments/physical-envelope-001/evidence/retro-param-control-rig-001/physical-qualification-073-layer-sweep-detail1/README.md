# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `16` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 38,491/38,497 | 38,500/38,503 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 38,490/38,498 | 38,496/38,504 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 38,490/38,498 | 38,496/38,504 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 3 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 38,490/38,497 | 38,496/38,504 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 4 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 38,491/38,497 | 38,497/38,503 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 1 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 1 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,139/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 1 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 1 | 3 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,139/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 1 | 4 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 2 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=1 | 59,459/59,467 | 59,466/59,473 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 2 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=1 | 59,459/59,467 | 59,466/59,473 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 2 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=1 | 59,459/59,467 | 59,466/59,473 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 2 | 3 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=1 | 59,459/59,467 | 59,466/59,473 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 2 | 4 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=1 | 59,459/59,467 | 59,465/59,473 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 3 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=1 | 69,769/69,770 | 69,775/69,777 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=1 | 69,769/69,770 | 69,775/69,777 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=1 | 69,769/69,770 | 69,775/69,776 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 3 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=1 | 69,769/69,770 | 69,775/69,776 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 4 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=1 | 69,769/69,770 | 69,775/69,776 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=1 | 80,084/80,090 | 80,090/80,097 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=1 | 80,084/80,090 | 80,090/80,097 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=1 | 80,083/80,090 | 80,090/80,097 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 3 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=1 | 80,083/80,090 | 80,090/80,097 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 4 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=1 | 80,083/80,091 | 80,090/80,097 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 5 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=1 | 90,396/90,403 | 90,402/90,409 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 5 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=1 | 90,396/90,403 | 90,402/90,410 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 5 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=1 | 90,395/90,403 | 90,402/90,409 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 5 | 3 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=1 | 90,396/90,403 | 90,402/90,409 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 5 | 4 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=1 | 90,396/90,403 | 90,402/90,410 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 6 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=1 | 100,723/100,724 | 100,729/100,731 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 6 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=1 | 100,723/100,724 | 100,729/100,731 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 6 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=1 | 100,723/100,724 | 100,729/100,731 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 6 | 3 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=1 | 100,723/100,724 | 100,729/100,731 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 6 | 4 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=1 | 100,722/100,724 | 100,729/100,730 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 7 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=1 | 111,034/111,035 | 111,040/111,042 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 7 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=1 | 111,034/111,035 | 111,040/111,042 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 7 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=1 | 111,034/111,035 | 111,040/111,041 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 7 | 3 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=1 | 111,034/111,035 | 111,040/111,041 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 7 | 4 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=1 | 111,034/111,035 | 111,040/111,041 | 235,276/110,580/160,776 (integrity=1) | MISS |

Snapshots: 16 LCD GRAM readbacks. Raw samples: 4800. Raw serial SHA-256: `510126bdc42afa45576b12cd7da9e53afaf773682f55d3d9b2a6b31d14773b2b`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-4-hue-128-scale_q8-512-layers-1-blend-1-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-4-hue-128-scale_q8-512-layers-1-blend-1-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-0-speed-4-hue-128-scale_q8-512-layers-2-blend-1-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-0-speed-4-hue-128-scale_q8-512-layers-2-blend-1-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-0-speed-4-hue-128-scale_q8-512-layers-3-blend-1-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-0-speed-4-hue-128-scale_q8-512-layers-3-blend-1-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-0-speed-4-hue-128-scale_q8-512-layers-4-blend-1-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-0-speed-4-hue-128-scale_q8-512-layers-4-blend-1-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0004-phase-0-speed-4-hue-128-scale_q8-512-layers-5-blend-1-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0004-phase-0-speed-4-hue-128-scale_q8-512-layers-5-blend-1-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0005-phase-0-speed-4-hue-128-scale_q8-512-layers-6-blend-1-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0005-phase-0-speed-4-hue-128-scale_q8-512-layers-6-blend-1-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0006-phase-0-speed-4-hue-128-scale_q8-512-layers-7-blend-1-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0006-phase-0-speed-4-hue-128-scale_q8-512-layers-7-blend-1-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0007-phase-0-speed-4-hue-128-scale_q8-512-layers-8-blend-1-detail-1-before.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0007-phase-0-speed-4-hue-128-scale_q8-512-layers-8-blend-1-detail-1.png)
