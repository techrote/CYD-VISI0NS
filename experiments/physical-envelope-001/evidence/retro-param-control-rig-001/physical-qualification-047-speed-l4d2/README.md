# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `18` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=0, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 0 | 1 | phase=0, speed=0, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 0 | 2 | phase=0, speed=0, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,753/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 0 | 3 | phase=0, speed=0, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,748 | 109,753/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 0 | 4 | phase=0, speed=0, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,748 | 109,753/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 1 | 0 | phase=0, speed=2, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 1 | 1 | phase=0, speed=2, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 1 | 2 | phase=0, speed=2, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 1 | 3 | phase=0, speed=2, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 1 | 4 | phase=0, speed=2, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,748/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,753/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,753/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 3 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 4 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,748 | 109,753/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 0 | phase=0, speed=6, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 1 | phase=0, speed=6, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 2 | phase=0, speed=6, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,753/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 3 | phase=0, speed=6, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,748 | 109,753/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 4 | phase=0, speed=6, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,748 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,753/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 3 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,748/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 4 | phase=0, speed=8, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |

Snapshots: 5 LCD GRAM readbacks. Raw samples: 3000. Raw serial SHA-256: `4a9b25a95d234259b4e76757bf8b94b9d36b839a210546dd04da45d38d425a0d`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-0-speed-0-hue-128-scale_q8-512-layers-4-blend-1-detail-2.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-0-speed-2-hue-128-scale_q8-512-layers-4-blend-1-detail-2.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-0-speed-4-hue-128-scale_q8-512-layers-4-blend-1-detail-2.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-0-speed-6-hue-128-scale_q8-512-layers-4-blend-1-detail-2.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0004-phase-0-speed-8-hue-128-scale_q8-512-layers-4-blend-1-detail-2.png)
