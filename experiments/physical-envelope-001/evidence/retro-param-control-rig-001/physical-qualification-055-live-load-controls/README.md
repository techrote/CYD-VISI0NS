# Live PFX parameter updates

The tool verified the running board identity and exact firmware image before issuing parameter writes.
Each `PFX SET` was followed by status verification while `active=1`. Optional LCD GRAM captures explicitly stop live animation, render one parameterized frame, read it back, and restart the effect.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport readback: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`  
Raw serial SHA-256: `a16b199eec6eb492b29598f65ea4269a829c95bcaa94d2b391b7ebc0b7368d90`

| # | Change | Before tuple | Active status after set | SET round-trip (ms) | Tick delta during settle | GRAM FNV |
| ---: | --- | --- | ---: | ---: | ---: | --- |
| 0 | `layers=8` | `f00f54b2` | active=1, tick=2561, tuple=`b5620393` | 41.337 | 10 | `` |
| 1 | `detail=4` | `b5620393` | active=1, tick=2574, tuple=`276972ce` | 113.562 | 4 | `` |
| 2 | `detail=1` | `276972ce` | active=1, tick=2581, tuple=`b5620393` | 314.990 | 10 | `` |
| 3 | `layers=1` | `b5620393` | active=1, tick=2594, tuple=`f00f54b2` | 113.578 | 27 | `` |
| final | restored tuple | — | `f00f54b2` | — | — | `039d08e5` |

## Final LCD GRAM capture

![Final native LCD GRAM capture](snapshots/cfg-0004-phase-0-speed-4-hue-128-scale_q8-512-layers-1-blend-1-detail-1.png)

Raw `serial-rx.bin`, timestamped `events.jsonl`, `receipt.json`, and `live-updates.json` preserve the complete run.
