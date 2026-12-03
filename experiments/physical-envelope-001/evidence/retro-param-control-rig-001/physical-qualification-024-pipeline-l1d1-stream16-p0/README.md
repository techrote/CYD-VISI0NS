# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 0}`

Target: `24` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 40,547/40,555 | 40,554/40,561 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 40,547/40,555 | 40,554/40,561 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 40,548/40,555 | 40,554/40,561 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 3 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 40,547/40,555 | 40,554/40,561 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 4 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 40,547/40,554 | 40,554/40,561 | 235,276/110,580/160,776 (integrity=1) | PASS |

Snapshots: 0 LCD GRAM readbacks. Raw samples: 600. Raw serial SHA-256: `efeb6bc7fa821c614f38f5dc55fa6473004c16ebad0db399c490b031e72c0266`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.
