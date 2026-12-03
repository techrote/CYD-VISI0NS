# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `24` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=0, detail=1 | 40,763/40,765 | 40,769/40,772 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 1 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=0, detail=1 | 40,763/40,765 | 40,769/40,772 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 2 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=0, detail=1 | 40,763/40,765 | 40,769/40,772 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 3 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=0, detail=1 | 40,763/40,765 | 40,769/40,772 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 4 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=0, detail=1 | 40,763/40,765 | 40,769/40,772 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 1 | 0 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=1, detail=1 | 38,490/38,498 | 38,497/38,504 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 1 | 1 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=1, detail=1 | 38,490/38,498 | 38,496/38,504 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 1 | 2 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=1, detail=1 | 38,491/38,497 | 38,497/38,503 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 1 | 3 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=1, detail=1 | 38,490/38,497 | 38,497/38,503 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 1 | 4 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=1, detail=1 | 38,491/38,497 | 38,497/38,503 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 2 | 0 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=2, detail=1 | 40,109/40,115 | 40,115/40,121 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 2 | 1 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=2, detail=1 | 40,109/40,116 | 40,115/40,122 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 2 | 2 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=2, detail=1 | 40,109/40,115 | 40,115/40,122 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 2 | 3 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=2, detail=1 | 40,109/40,115 | 40,115/40,122 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 2 | 4 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=2, detail=1 | 40,109/40,115 | 40,115/40,122 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 3 | 0 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=3, detail=1 | 38,490/38,498 | 38,496/38,504 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 3 | 1 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=3, detail=1 | 38,491/38,497 | 38,497/38,503 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 3 | 2 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=3, detail=1 | 38,491/38,497 | 38,497/38,504 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 3 | 3 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=3, detail=1 | 38,490/38,497 | 38,496/38,504 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 3 | 4 | phase=16384, speed=4, hue=160, scale_q8=512, layers=1, blend=3, detail=1 | 38,489/38,497 | 38,496/38,505 | 235,276/110,580/160,776 (integrity=1) | PASS |

Snapshots: 4 LCD GRAM readbacks. Raw samples: 2400. Raw serial SHA-256: `b9ffe338c33f076db7300fd9d194c2934140dde04109a413f2a686d13ed79b5f`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.

## LCD GRAM readbacks

![PFX parameter snapshot at tick 17](snapshots/cfg-0000-phase-16384-speed-4-hue-160-scale_q8-512-layers-1-blend-0-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0001-phase-16384-speed-4-hue-160-scale_q8-512-layers-1-blend-1-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0002-phase-16384-speed-4-hue-160-scale_q8-512-layers-1-blend-2-detail-1.png)
![PFX parameter snapshot at tick 17](snapshots/cfg-0003-phase-16384-speed-4-hue-160-scale_q8-512-layers-1-blend-3-detail-1.png)
