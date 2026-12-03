# Live PFX parameter updates

The tool verified the running board identity and exact firmware image before issuing parameter writes.
Each `PFX SET` was followed by status verification while `active=1`. Optional LCD GRAM captures explicitly stop live animation, render one parameterized frame, read it back, and restart the effect.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport readback: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`  
Raw serial SHA-256: `da4807888914b9d71f83601f86959467d710c278e81a99b04a0edc00a8d1b119`

| # | Change | Before tuple | Active status after set | SET round-trip (ms) | Tick delta during settle | GRAM FNV |
| ---: | --- | --- | ---: | ---: | ---: | --- |
| 0 | `layers=1` | `276972ce` | active=1, tick=264, tuple=`ae1bb8bf` | 314.935 | 16 | `` |
| 1 | `detail=1` | `ae1bb8bf` | active=1, tick=283, tuple=`f00f54b2` | 66.475 | 27 | `` |
| 2 | `layers=8` | `f00f54b2` | active=1, tick=313, tuple=`b5620393` | 41.426 | 10 | `` |
| 3 | `detail=4` | `b5620393` | active=1, tick=326, tuple=`276972ce` | 113.989 | 4 | `` |
| 4 | `layers=1` | `276972ce` | active=1, tick=333, tuple=`ae1bb8bf` | 315.037 | 16 | `` |
| 5 | `detail=1` | `ae1bb8bf` | active=1, tick=352, tuple=`f00f54b2` | 66.432 | 27 | `` |
| 6 | `layers=8` | `f00f54b2` | active=1, tick=382, tuple=`b5620393` | 41.120 | 10 | `` |
| 7 | `detail=4` | `b5620393` | active=1, tick=395, tuple=`276972ce` | 113.565 | 4 | `` |
| 8 | `layers=1` | `276972ce` | active=1, tick=402, tuple=`ae1bb8bf` | 315.038 | 16 | `` |
| 9 | `detail=1` | `ae1bb8bf` | active=1, tick=421, tuple=`f00f54b2` | 66.543 | 27 | `` |
| 10 | `layers=8` | `f00f54b2` | active=1, tick=451, tuple=`b5620393` | 41.432 | 10 | `` |
| 11 | `detail=4` | `b5620393` | active=1, tick=464, tuple=`276972ce` | 114.047 | 4 | `` |
| 12 | `layers=1` | `276972ce` | active=1, tick=471, tuple=`ae1bb8bf` | 314.872 | 16 | `` |
| 13 | `detail=1` | `ae1bb8bf` | active=1, tick=490, tuple=`f00f54b2` | 66.450 | 27 | `` |
| 14 | `layers=8` | `f00f54b2` | active=1, tick=520, tuple=`b5620393` | 40.972 | 10 | `` |
| 15 | `detail=4` | `b5620393` | active=1, tick=533, tuple=`276972ce` | 113.541 | 4 | `` |
| 16 | `layers=1` | `276972ce` | active=1, tick=540, tuple=`ae1bb8bf` | 315.061 | 16 | `` |
| 17 | `detail=1` | `ae1bb8bf` | active=1, tick=559, tuple=`f00f54b2` | 66.574 | 27 | `` |
| 18 | `layers=8` | `f00f54b2` | active=1, tick=589, tuple=`b5620393` | 41.566 | 10 | `` |
| 19 | `detail=4` | `b5620393` | active=1, tick=602, tuple=`276972ce` | 113.936 | 4 | `` |
| final | restored tuple | — | `276972ce` | — | — | `9bdf1c5f` |

## Final LCD GRAM capture

![Final native LCD GRAM capture](snapshots/cfg-0020-phase-0-speed-4-hue-128-scale_q8-512-layers-8-blend-1-detail-4.png)

Raw `serial-rx.bin`, timestamped `events.jsonl`, `receipt.json`, and `live-updates.json` preserve the complete run.
