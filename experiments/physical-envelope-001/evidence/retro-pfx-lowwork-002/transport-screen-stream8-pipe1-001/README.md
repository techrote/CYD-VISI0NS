# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `9cf57d3dd401e3621ee680fe119effbe59d5312d37f1d71f7fd7a71f0d35fefe`  
Source provenance: `PROVENANCE,source_digest=a5aaa771c4d3d73d1922ce9bb765d87a6a76baae639f713dd10893c0b33e0ef3,sketch_md5=b9d170cf7fecf17751fcf267e22e40e2,build=Dec  3 2026 02:31:09`  
Transport: `{'transfer': 'stream', 'rows': 8, 'pipe': 1}`

Target: `30` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,806/30,807 | 30,812/30,813 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 0 | 1 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,806/30,807 | 30,812/30,813 | 236,236/110,580/226,328 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=8, hue=128, scale_q8=512, layers=1, blend=3, detail=1 | 30,806/30,807 | 30,812/30,813 | 236,236/110,580/226,328 (integrity=1) | PASS |

Snapshots: 0 LCD GRAM readbacks. Raw samples: 360. Raw serial SHA-256: `205d5e3749232d4857f20f80331abdc669e99c68ffe2792373bcd201d68826a5`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.
