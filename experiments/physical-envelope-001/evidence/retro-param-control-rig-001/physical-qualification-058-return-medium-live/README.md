# Live PFX parameter updates

The tool verified the running board identity and exact firmware image before issuing parameter writes.
Each `PFX SET` was followed by status verification while `active=1`. Optional LCD GRAM captures explicitly stop live animation, render one parameterized frame, read it back, and restart the effect.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport readback: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`  
Raw serial SHA-256: `393d0a53d0c08691d6da50a8e122535ebc6ee39e8b6e1097ee21c47d099e6ae1`

| # | Change | Prior layers×detail | Before tuple | Active status after set | SET round-trip (ms) | Tick delta during settle | GRAM FNV |
| ---: | --- | ---: | --- | --- | ---: | ---: | --- |
| 0 | `layers=2` | 8×4 | `276972ce` | active=1, tick=343, tuple=`116d42a4` | 315.013 | 6 | `` |
| 1 | `detail=1` | 2×4 | `116d42a4` | active=1, tick=352, tuple=`9f65d369` | 102.576 | 11 | `` |
| 2 | `speed=8` | 2×1 | `9f65d369` | active=1, tick=366, tuple=`c97589a5` | 51.959 | 11 | `` |
| final | restored tuple | 2×1 | `c97589a5` | — | — | — | `f860b1b5` |

## Final LCD GRAM capture

![Final native LCD GRAM capture](snapshots/cfg-0003-phase-0-speed-8-hue-128-scale_q8-512-layers-2-blend-1-detail-1.png)

Raw `serial-rx.bin`, timestamped `events.jsonl`, `receipt.json`, and `live-updates.json` preserve the complete run.
