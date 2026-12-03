# Live PFX parameter updates

The tool verified the running board identity and exact firmware image before issuing parameter writes.
Each `PFX SET` was followed by status verification while `active=1`. Optional LCD GRAM captures explicitly stop live animation, render one parameterized frame, read it back, and restart the effect.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport readback: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`  
Raw serial SHA-256: `991737b889ef0506d4a2f60867f4a67187c1e07679fe0f7e7f3610914c9f248d`

| # | Change | Prior layers×detail | Before tuple | Active status after set | SET round-trip (ms) | Tick delta during settle | GRAM FNV |
| ---: | --- | ---: | --- | --- | ---: | ---: | --- |
| 0 | `layers=8` | 2×1 | `c97589a5` | active=1, tick=2049, tuple=`a4d1395f` | 51.926 | 3 | `` |
| 1 | `detail=4` | 8×1 | `a4d1395f` | active=1, tick=2055, tuple=`e6c4d552` | 113.971 | 1 | `` |
| 2 | `phase=0` | 8×4 | `e6c4d552` | active=1, tick=2059, tuple=`e6c4d552` | 314.983 | 1 | `` |
| 3 | `phase=16384` | 8×4 | `e6c4d552` | active=1, tick=2063, tuple=`abec1e12` | 315.516 | 1 | `` |
| 4 | `phase=32768` | 8×4 | `abec1e12` | active=1, tick=2067, tuple=`f8d1efd2` | 315.448 | 1 | `` |
| 5 | `phase=49152` | 8×4 | `f8d1efd2` | active=1, tick=2071, tuple=`bdf93892` | 315.526 | 1 | `` |
| 6 | `phase=65535` | 8×4 | `bdf93892` | active=1, tick=2075, tuple=`a9a8d5fc` | 315.039 | 1 | `` |
| 7 | `phase=0` | 8×4 | `a9a8d5fc` | active=1, tick=2079, tuple=`e6c4d552` | 314.294 | 1 | `` |
| 8 | `speed=0` | 8×4 | `e6c4d552` | active=1, tick=2083, tuple=`4587604a` | 314.398 | 1 | `` |
| 9 | `speed=8` | 8×4 | `4587604a` | active=1, tick=2087, tuple=`e6c4d552` | 314.987 | 1 | `` |
| 10 | `speed=1` | 8×4 | `e6c4d552` | active=1, tick=2091, tuple=`515dabff` | 315.017 | 1 | `` |
| 11 | `speed=7` | 8×4 | `515dabff` | active=1, tick=2095, tuple=`a8db8469` | 314.591 | 1 | `` |
| 12 | `speed=4` | 8×4 | `a8db8469` | active=1, tick=2099, tuple=`276972ce` | 314.484 | 1 | `` |
| 13 | `hue=0` | 8×4 | `276972ce` | active=1, tick=2103, tuple=`e38a2e4e` | 314.428 | 1 | `` |
| 14 | `hue=51` | 8×4 | `e38a2e4e` | active=1, tick=2107, tuple=`12e2de01` | 314.840 | 1 | `` |
| 15 | `hue=102` | 8×4 | `12e2de01` | active=1, tick=2111, tuple=`6512d2c8` | 315.092 | 1 | `` |
| 16 | `hue=153` | 8×4 | `6512d2c8` | active=1, tick=2115, tuple=`4c3ddec3` | 314.903 | 1 | `` |
| 17 | `hue=204` | 8×4 | `4c3ddec3` | active=1, tick=2119, tuple=`c1226b42` | 314.976 | 1 | `` |
| 18 | `hue=255` | 8×4 | `c1226b42` | active=1, tick=2123, tuple=`8b4341f5` | 314.515 | 1 | `` |
| 19 | `hue=128` | 8×4 | `8b4341f5` | active=1, tick=2127, tuple=`276972ce` | 314.965 | 1 | `` |
| 20 | `scale_q8=64` | 8×4 | `276972ce` | active=1, tick=2131, tuple=`fd1be414` | 315.021 | 1 | `` |
| 21 | `scale_q8=256` | 8×4 | `fd1be414` | active=1, tick=2135, tuple=`cc037aa3` | 315.626 | 1 | `` |
| 22 | `scale_q8=512` | 8×4 | `cc037aa3` | active=1, tick=2139, tuple=`276972ce` | 315.474 | 1 | `` |
| 23 | `scale_q8=768` | 8×4 | `276972ce` | active=1, tick=2143, tuple=`936c93f5` | 315.127 | 1 | `` |
| 24 | `scale_q8=1024` | 8×4 | `936c93f5` | active=1, tick=2147, tuple=`3155cd68` | 315.274 | 1 | `` |
| 25 | `scale_q8=512` | 8×4 | `3155cd68` | active=1, tick=2151, tuple=`276972ce` | 315.033 | 1 | `` |
| 26 | `blend=0` | 8×4 | `276972ce` | active=1, tick=2155, tuple=`7795b1df` | 314.758 | 1 | `` |
| 27 | `blend=1` | 8×4 | `7795b1df` | active=1, tick=2159, tuple=`276972ce` | 387.026 | 1 | `` |
| 28 | `blend=2` | 8×4 | `276972ce` | active=1, tick=2163, tuple=`d73d33bd` | 314.937 | 1 | `` |
| 29 | `blend=3` | 8×4 | `d73d33bd` | active=1, tick=2167, tuple=`8710f4ac` | 373.790 | 1 | `` |
| 30 | `blend=1` | 8×4 | `8710f4ac` | active=1, tick=2171, tuple=`276972ce` | 314.420 | 1 | `` |
| 31 | `layers=1` | 8×4 | `276972ce` | active=1, tick=2175, tuple=`ae1bb8bf` | 314.509 | 5 | `` |
| 32 | `layers=4` | 1×4 | `ae1bb8bf` | active=1, tick=2183, tuple=`cb5d3f32` | 66.489 | 2 | `` |
| 33 | `layers=8` | 4×4 | `cb5d3f32` | active=1, tick=2188, tuple=`276972ce` | 173.035 | 1 | `` |
| 34 | `layers=8` | 8×4 | `276972ce` | active=1, tick=2192, tuple=`276972ce` | 314.931 | 1 | `` |
| 35 | `detail=1` | 8×4 | `276972ce` | active=1, tick=2196, tuple=`b5620393` | 314.557 | 3 | `` |
| 36 | `detail=2` | 8×1 | `b5620393` | active=1, tick=2202, tuple=`435a9458` | 113.544 | 2 | `` |
| 37 | `detail=4` | 8×2 | `435a9458` | active=1, tick=2207, tuple=`276972ce` | 193.891 | 1 | `` |
| 38 | `detail=4` | 8×4 | `276972ce` | active=1, tick=2211, tuple=`276972ce` | 315.104 | 1 | `` |
| 39 | `phase=0` | 8×4 | `276972ce` | active=1, tick=2215, tuple=`276972ce` | 314.551 | 1 | `` |
| 40 | `speed=8` | 8×4 | `276972ce` | active=1, tick=2219, tuple=`e6c4d552` | 314.895 | 1 | `` |
| 41 | `hue=128` | 8×4 | `e6c4d552` | active=1, tick=2223, tuple=`e6c4d552` | 315.042 | 1 | `` |
| 42 | `scale_q8=512` | 8×4 | `e6c4d552` | active=1, tick=2227, tuple=`e6c4d552` | 315.228 | 1 | `` |
| 43 | `layers=2` | 8×4 | `e6c4d552` | active=1, tick=2231, tuple=`0b692598` | 314.987 | 3 | `` |
| 44 | `blend=1` | 2×4 | `0b692598` | active=1, tick=2237, tuple=`0b692598` | 102.391 | 3 | `` |
| 45 | `detail=1` | 2×4 | `0b692598` | active=1, tick=2243, tuple=`c97589a5` | 102.433 | 6 | `` |
| final | restored tuple | 2×1 | `c97589a5` | — | — | — | `f860b1b5` |

## Final LCD GRAM capture

![Final native LCD GRAM capture](snapshots/cfg-0046-phase-0-speed-8-hue-128-scale_q8-512-layers-2-blend-1-detail-1.png)

Raw `serial-rx.bin`, timestamped `events.jsonl`, `receipt.json`, and `live-updates.json` preserve the complete run.
