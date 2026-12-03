# Live PFX parameter updates

The tool verified the running board identity and exact firmware image before issuing parameter writes.
Each `PFX SET` was followed by status verification while `active=1`. Optional LCD GRAM captures explicitly stop live animation, render one parameterized frame, read it back, and restart the effect.

Firmware SHA-256: `9cf57d3dd401e3621ee680fe119effbe59d5312d37f1d71f7fd7a71f0d35fefe`  
Source: `PROVENANCE,source_digest=a5aaa771c4d3d73d1922ce9bb765d87a6a76baae639f713dd10893c0b33e0ef3,sketch_md5=b9d170cf7fecf17751fcf267e22e40e2,build=Dec  3 2026 02:31:09`  
Transport readback: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`  
Raw serial SHA-256: `477ef0246d5fc4688ecb3e013d053d5855bff9f9790eb1b44842e91ceb5564f9`

| # | Change | Prior layers×detail | Before tuple | Active status after set | SET round-trip (ms) | Tick delta during settle | GRAM FNV |
| ---: | --- | ---: | --- | --- | ---: | ---: | --- |
| 0 | `phase=8192` | 1×1 | `d7869551` | active=1, tick=1516, tuple=`e418ba2c` | 33.007 | 33 | `a0e28ae5` |
| 1 | `hue=240` | 1×1 | `e418ba2c` | active=1, tick=4, tuple=`7d8c73dc` | 32.988 | 33 | `6bf5e885` |
| 2 | `scale_q8=768` | 1×1 | `7d8c73dc` | active=1, tick=4, tuple=`2e4079c7` | 33.801 | 33 | `911bac67` |
| 3 | `speed=4` | 1×1 | `2e4079c7` | active=1, tick=4, tuple=`c1cc3e2b` | 32.438 | 33 | `5cb1ef28` |

## Update 0: phase=8192

![LCD GRAM capture after phase=8192](snapshots/cfg-0000-phase-8192-speed-8-hue-128-scale_q8-512-layers-1-blend-3-detail-1.png)

## Update 1: hue=240

![LCD GRAM capture after hue=240](snapshots/cfg-0001-phase-8192-speed-8-hue-240-scale_q8-512-layers-1-blend-3-detail-1.png)

## Update 2: scale_q8=768

![LCD GRAM capture after scale_q8=768](snapshots/cfg-0002-phase-8192-speed-8-hue-240-scale_q8-768-layers-1-blend-3-detail-1.png)

## Update 3: speed=4

![LCD GRAM capture after speed=4](snapshots/cfg-0003-phase-8192-speed-4-hue-240-scale_q8-768-layers-1-blend-3-detail-1.png)

Raw `serial-rx.bin`, timestamped `events.jsonl`, `receipt.json`, and `live-updates.json` preserve the complete run.
