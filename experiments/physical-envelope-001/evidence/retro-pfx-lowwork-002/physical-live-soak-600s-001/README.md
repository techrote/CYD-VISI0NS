# Live PFX parameter updates

The tool verified the running board identity and exact firmware image before issuing parameter writes.
Each `PFX SET` was followed by status verification while `active=1`. Optional LCD GRAM captures explicitly stop live animation, render one parameterized frame, read it back, and restart the effect.

Firmware SHA-256: `9cf57d3dd401e3621ee680fe119effbe59d5312d37f1d71f7fd7a71f0d35fefe`  
Source: `PROVENANCE,source_digest=a5aaa771c4d3d73d1922ce9bb765d87a6a76baae639f713dd10893c0b33e0ef3,sketch_md5=b9d170cf7fecf17751fcf267e22e40e2,build=Dec  3 2026 02:31:09`  
Transport readback: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`  
Raw serial SHA-256: `f98e74c01b7a6de08a3251ff5aefd93067b6199e68093fb680d1c422f229b7d9`

| # | Change | Prior layers×detail | Before tuple | Active status after set | SET round-trip (ms) | Tick delta during settle | GRAM FNV |
| ---: | --- | ---: | --- | --- | ---: | ---: | --- |
| 0 | `phase=1` | 1×1 | `79c68ccc` | active=1, tick=2059, tuple=`d7869551` | 32.563 | 19504 | `` |
| final | phase=1 soak tuple | 1×1 | `d7869551` | — | — | — | `fdb1ba79` |

## Final LCD GRAM capture

![Final native LCD GRAM capture](snapshots/cfg-0001-phase-1-speed-8-hue-128-scale_q8-512-layers-1-blend-3-detail-1.png)

Raw `serial-rx.bin`, timestamped `events.jsonl`, `receipt.json`, and `live-updates.json` preserve the complete run.
