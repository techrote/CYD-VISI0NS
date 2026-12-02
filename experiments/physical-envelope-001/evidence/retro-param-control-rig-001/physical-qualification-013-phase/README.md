# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `24` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=2, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,490/38,497 | 38,497/38,503 | 235,276/110,580/226,328 (integrity=1) | PASS |
| 0 | 1 | phase=0, speed=2, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,491/38,497 | 38,497/38,503 | 235,276/110,580/226,328 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=2, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,490/38,498 | 38,497/38,504 | 235,276/110,580/226,328 (integrity=1) | PASS |
| 1 | 0 | phase=16384, speed=2, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,490/38,498 | 38,496/38,504 | 235,276/110,580/226,328 (integrity=1) | PASS |
| 1 | 1 | phase=16384, speed=2, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,489/38,498 | 38,496/38,504 | 235,276/110,580/226,328 (integrity=1) | PASS |
| 1 | 2 | phase=16384, speed=2, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,489/38,497 | 38,495/38,505 | 235,276/110,580/226,328 (integrity=1) | PASS |
| 2 | 0 | phase=32768, speed=2, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,491/38,497 | 38,497/38,503 | 235,276/110,580/226,328 (integrity=1) | PASS |
| 2 | 1 | phase=32768, speed=2, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,491/38,497 | 38,497/38,503 | 235,276/110,580/226,328 (integrity=1) | PASS |
| 2 | 2 | phase=32768, speed=2, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,490/38,498 | 38,496/38,504 | 235,276/110,580/226,328 (integrity=1) | PASS |
| 3 | 0 | phase=49152, speed=2, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,490/38,497 | 38,497/38,505 | 235,276/110,580/226,328 (integrity=1) | PASS |
| 3 | 1 | phase=49152, speed=2, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,490/38,498 | 38,496/38,504 | 235,276/110,580/226,328 (integrity=1) | PASS |
| 3 | 2 | phase=49152, speed=2, hue=128, scale_q8=256, layers=1, blend=1, detail=1 | 38,490/38,498 | 38,496/38,504 | 235,276/110,580/226,328 (integrity=1) | PASS |

Snapshots: 0 LCD GRAM readbacks. Raw samples: 1440. Raw serial SHA-256: `732ec13e14e9d443e186a3bf6740e0a7cf84df1faa9a0c4c1b0f8d795d042a09`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.
