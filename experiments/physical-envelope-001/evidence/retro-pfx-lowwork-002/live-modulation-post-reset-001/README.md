# Live PFX parameter updates

The tool verified the running board identity and exact firmware image before issuing parameter writes.
Each `PFX SET` was followed by status verification while `active=1`. Optional LCD GRAM captures explicitly stop live animation, render one parameterized frame, read it back, and restart the effect.

Firmware SHA-256: `52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e`  
Source: `PROVENANCE,source_digest=ff769721be5a7bd2e5c350f3f1cccd66e38586874116269ab1afd4cae7dcf2d8,sketch_md5=6cf85b1ae2b8f9fe61adf98b03f7ccff,build=Dec  2 2026 21:15:50`  
Transport readback: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`  
Raw serial SHA-256: `50bffbab5a4570ac90f5d561fa33d45c957b3a0b24933cdcc3771d49c936817f`

| # | Change | Prior layers×detail | Before tuple | Active status after set | SET round-trip (ms) | Tick delta during settle | GRAM FNV |
| ---: | --- | ---: | --- | --- | ---: | ---: | --- |
| 0 | `hue=0` | 1×1 | `51cccf1a` | active=1, tick=10173, tuple=`95ac139a` | 36.297 | 30 | `` |
| 1 | `hue=64` | 1×1 | `95ac139a` | active=1, tick=10206, tuple=`73bc715a` | 36.504 | 30 | `` |
| 2 | `hue=128` | 1×1 | `73bc715a` | active=1, tick=10239, tuple=`51cccf1a` | 36.816 | 30 | `` |
| 3 | `hue=192` | 1×1 | `51cccf1a` | active=1, tick=10272, tuple=`2fdd2cda` | 36.546 | 30 | `` |
| 4 | `hue=255` | 1×1 | `2fdd2cda` | active=1, tick=10305, tuple=`5f232105` | 36.339 | 30 | `` |
| 5 | `scale_q8=64` | 1×1 | `5f232105` | active=1, tick=10338, tuple=`88d05d31` | 36.552 | 30 | `` |
| 6 | `scale_q8=512` | 1×1 | `88d05d31` | active=1, tick=10371, tuple=`087ed73f` | 36.933 | 30 | `` |
| 7 | `scale_q8=1024` | 1×1 | `087ed73f` | active=1, tick=10404, tuple=`5f232105` | 37.099 | 30 | `` |
| 8 | `speed=0` | 1×1 | `5f232105` | active=1, tick=10437, tuple=`3ea8877d` | 36.344 | 30 | `` |
| 9 | `speed=4` | 1×1 | `3ea8877d` | active=1, tick=10470, tuple=`f190bc19` | 36.552 | 30 | `` |
| 10 | `speed=8` | 1×1 | `f190bc19` | active=1, tick=10503, tuple=`5f232105` | 36.512 | 30 | `` |
| 11 | `scale_q8=544` | 1×1 | `5f232105` | active=1, tick=10536, tuple=`b4aabb5f` | 36.969 | 30 | `` |
| 12 | `hue=192` | 1×1 | `b4aabb5f` | active=1, tick=10569, tuple=`0402ceac` | 36.419 | 30 | `` |
| final | restored tuple | 1×1 | `0402ceac` | — | — | — | `2f909c6f` |

## Final LCD GRAM capture

![Final native LCD GRAM capture](snapshots/cfg-0013-phase-0-speed-8-hue-192-scale_q8-544-layers-1-blend-3-detail-1.png)

Raw `serial-rx.bin`, timestamped `events.jsonl`, `receipt.json`, and `live-updates.json` preserve the complete run.
