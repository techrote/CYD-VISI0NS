# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `24` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,490/38,497 | 38,496/38,505 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,490/38,498 | 38,497/38,504 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,490/38,497 | 38,497/38,504 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 1 | 0 | phase=0, speed=8, hue=128, scale_q8=256, layers=1, blend=1, detail=2 | 48,486/48,493 | 48,493/48,499 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 1 | 1 | phase=0, speed=8, hue=128, scale_q8=256, layers=1, blend=1, detail=2 | 48,486/48,493 | 48,493/48,499 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 1 | 2 | phase=0, speed=8, hue=128, scale_q8=256, layers=1, blend=1, detail=2 | 48,486/48,493 | 48,493/48,500 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 0 | phase=0, speed=8, hue=128, scale_q8=256, layers=1, blend=1, detail=3 | 55,904/55,904 | 55,910/55,911 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 1 | phase=0, speed=8, hue=128, scale_q8=256, layers=1, blend=1, detail=3 | 55,903/55,904 | 55,910/55,911 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 2 | phase=0, speed=8, hue=128, scale_q8=256, layers=1, blend=1, detail=3 | 55,903/55,904 | 55,910/55,911 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 0 | phase=0, speed=8, hue=128, scale_q8=256, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 1 | phase=0, speed=8, hue=128, scale_q8=256, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 2 | phase=0, speed=8, hue=128, scale_q8=256, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 0 | phase=0, speed=8, hue=128, scale_q8=256, layers=2, blend=1, detail=2 | 69,122/69,129 | 69,128/69,136 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 1 | phase=0, speed=8, hue=128, scale_q8=256, layers=2, blend=1, detail=2 | 69,122/69,130 | 69,128/69,136 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 2 | phase=0, speed=8, hue=128, scale_q8=256, layers=2, blend=1, detail=2 | 69,122/69,130 | 69,129/69,136 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 5 | 0 | phase=0, speed=8, hue=128, scale_q8=256, layers=2, blend=1, detail=3 | 83,951/83,952 | 83,958/83,959 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 5 | 1 | phase=0, speed=8, hue=128, scale_q8=256, layers=2, blend=1, detail=3 | 83,951/83,952 | 83,958/83,959 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 5 | 2 | phase=0, speed=8, hue=128, scale_q8=256, layers=2, blend=1, detail=3 | 83,951/83,952 | 83,958/83,959 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 6 | 0 | phase=0, speed=8, hue=128, scale_q8=256, layers=3, blend=1, detail=1 | 59,459/59,467 | 59,466/59,473 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 6 | 1 | phase=0, speed=8, hue=128, scale_q8=256, layers=3, blend=1, detail=1 | 59,460/59,467 | 59,466/59,473 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 6 | 2 | phase=0, speed=8, hue=128, scale_q8=256, layers=3, blend=1, detail=1 | 59,459/59,467 | 59,466/59,473 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 7 | 0 | phase=0, speed=8, hue=128, scale_q8=256, layers=3, blend=1, detail=2 | 89,436/89,444 | 89,442/89,450 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 7 | 1 | phase=0, speed=8, hue=128, scale_q8=256, layers=3, blend=1, detail=2 | 89,436/89,444 | 89,443/89,450 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 7 | 2 | phase=0, speed=8, hue=128, scale_q8=256, layers=3, blend=1, detail=2 | 89,436/89,444 | 89,443/89,450 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 8 | 0 | phase=0, speed=8, hue=128, scale_q8=256, layers=3, blend=1, detail=3 | 111,680/111,681 | 111,686/111,687 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 8 | 1 | phase=0, speed=8, hue=128, scale_q8=256, layers=3, blend=1, detail=3 | 111,680/111,681 | 111,686/111,687 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 8 | 2 | phase=0, speed=8, hue=128, scale_q8=256, layers=3, blend=1, detail=3 | 111,680/111,681 | 111,686/111,687 | 235,276/110,580/160,776 (integrity=1) | MISS |

Snapshots: 0 LCD GRAM readbacks. Raw samples: 3240. Raw serial SHA-256: `1d75f121547b563c1f032b85d1cc8cc45e60f8ad49e3c4bbf2e089a7de4a330b`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.
