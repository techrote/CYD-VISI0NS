# Live PFX parameter updates

The tool verified the running board identity and exact firmware image before issuing parameter writes.
Each `PFX SET` was followed by status verification while `active=1`. Optional LCD GRAM captures explicitly stop live animation, render one parameterized frame, read it back, and restart the effect.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport readback: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`  
Raw serial SHA-256: `dfbb4bf69b1ab75c9312026b0b899be6e3dbf477e1b0f574d2ae432bac68c2b9`

| # | Change | Before tuple | Active status after set | Tick delta during settle | GRAM FNV |
| ---: | --- | --- | --- | ---: | --- |
| 0 | `hue=128` | `c97589a5` | active=1, tick=3286, tuple=`c97589a5` | 11 | `` |
| 1 | `hue=0` | `c97589a5` | active=1, tick=3300, tuple=`0d54ce25` | 11 | `` |
| 2 | `hue=255` | `0d54ce25` | active=1, tick=3314, tuple=`b8cfda66` | 11 | `` |
| 3 | `hue=128` | `b8cfda66` | active=1, tick=3328, tuple=`c97589a5` | 11 | `` |
| 4 | `scale_q8=256` | `c97589a5` | active=1, tick=3342, tuple=`521e6ff0` | 11 | `` |
| 5 | `scale_q8=768` | `521e6ff0` | active=1, tick=3356, tuple=`dacb95de` | 11 | `` |
| 6 | `scale_q8=512` | `dacb95de` | active=1, tick=3370, tuple=`c97589a5` | 11 | `` |
| 7 | `layers=8` | `c97589a5` | active=1, tick=3384, tuple=`a4d1395f` | 5 | `` |
| 8 | `layers=2` | `a4d1395f` | active=1, tick=3392, tuple=`c97589a5` | 11 | `` |
| 9 | `blend=0` | `c97589a5` | active=1, tick=3406, tuple=`cd9cd3e4` | 10 | `` |
| 10 | `blend=3` | `cd9cd3e4` | active=1, tick=3419, tuple=`69ce07c7` | 11 | `` |
| 11 | `blend=1` | `69ce07c7` | active=1, tick=3433, tuple=`c97589a5` | 11 | `` |
| 12 | `detail=4` | `c97589a5` | active=1, tick=3447, tuple=`0b692598` | 6 | `` |
| 13 | `detail=1` | `0b692598` | active=1, tick=3456, tuple=`c97589a5` | 11 | `` |
| 14 | `speed=0` | `c97589a5` | active=1, tick=3470, tuple=`ed97942d` | 11 | `` |
| 15 | `speed=8` | `ed97942d` | active=1, tick=3484, tuple=`c97589a5` | 11 | `` |
| 16 | `phase=32768` | `c97589a5` | active=1, tick=3498, tuple=`db82a425` | 11 | `` |
| 17 | `phase=0` | `db82a425` | active=1, tick=3512, tuple=`c97589a5` | 11 | `` |
| final | restored tuple | — | `c97589a5` | — | `f860b1b5` |

## Final LCD GRAM capture

![Final native LCD GRAM capture](snapshots/cfg-0018-phase-0-speed-8-hue-128-scale_q8-512-layers-2-blend-1-detail-1.png)

Raw `serial-rx.bin`, timestamped `events.jsonl`, `receipt.json`, and `live-updates.json` preserve the complete run.
