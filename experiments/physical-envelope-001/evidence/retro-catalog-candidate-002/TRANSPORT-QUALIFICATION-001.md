# Candidate #18 transport qualification — 2026-12-02

## Finding

The 32 fps ceiling was set by the LCD transfer path. A 320×240 RGB565 frame is
1,228,800 bits, so the 40 MHz SPI wire floor is 30.720 ms (32.55 frames/s)
before controller-window commands, synchronization or any unhidden render
work. On the same 240 MHz ESP32 and 40 MHz display clock, legacy row-4
transfer missed every 32 fps scene. Candidate #18's full-frame streaming
window plus cross-frame DMA/computation pipeline passed all 36 32 fps scenes.

`XFER stream`, `ROWS 16`, `PIPE 1` is the current fastest tested configuration.
The worst p95 completed-frame interval was 30.774 ms in the full 140-scene run
(32.49 fps); the repeated 36-scene 32 fps cohort measured 30.776 ms worst
(32.49 fps). The minimum timing margin to the 31.250 ms target was 476 µs in
the first full run and 474 µs in the repeat. These are physical frame-service
measurements including renderer work, DMA completion and cooperative yield;
they are not optical panel scanout measurements.

## Target and image provenance

- Board: mission CYD, ESP32-D0WD-V3 rev3, two LX6 cores, 240 MHz, 4 MiB flash,
  no PSRAM; ILI9341 320×240 RGB565, 40 MHz write SPI. COM28 MAC was checked as
  `b8:bb:11:82:b2:24` before the authorized application-only install.
- Candidate #18 O3 image: 407,152 bytes, SHA-256
  `9b9bfb77c28b168262cbb149680138cb45eeecaada358bb8e5ecd84d560ead6`.
- Source digest reported by the running image:
  `6ff500db40d3b4e62cc4a42cbd60146606fd905acca4945bd820a24c4563403d`.
- Settings: no clock changes; CPU 240 MHz and LCD write SPI 40 MHz throughout.

## Physical comparison

All tests used the same candidate #18 O3 image. Target pass means the measured
worst p95 interval for each scene did not exceed 31,250 µs.

| Transfer | Rows | PIPE | 32 fps scenes passed | Worst p95 | Result |
| --- | ---: | ---: | ---: | ---: | --- |
| Legacy | 4 | 0 | 0/36 | 33,271 µs | Baseline repeat, candidate 001 |
| Direct in-place | 4 | 0 | 32/36 | 31,479 µs | Four misses |
| Direct in-place | 4 | 1 | 35/36 | 31,307 µs | One miss: `retro32-redshift` |
| Stream frame window | 16 | 0 | 5/36 | 31,543 µs | Pipeline needed |
| Stream frame window | 16 | 1 | 36/36 | 30,774 µs | **Best; full BENCH140** |
| Stream frame window | 16 | 1 | 36/36 | 30,776 µs | **Repeated 32 fps cohort** |
| Stream frame window | 8 | 1 | 36/36 | 30,813 µs | 39 µs slower than 16 rows |
| Stream frame window | 4 | 1 | 36/36 | 30,901 µs | 127 µs slower than 16 rows |

The 16-row setting allocates the same two maximum-size DMA buffers as lower
row settings: 20,480 bytes total. The lower settings therefore gave no heap
saving in this firmware. During qualification the heap report was
`free=247580`, `largest=110580`, `min_free=172172`, `integrity=1`.

The `stream` path holds one LCD address window open for the frame rather than
issuing a window setup for every tile. `PIPE 1` prepares the next frame's first
tile while the previous frame's final DMA is in flight. `direct` removes the
copy by swapping tile data in place, but retains per-tile window setup; it gets
close to target with `PIPE 1` and still misses one scene. Without `PIPE 1`,
stream row-16 misses 31 of 36 scenes. The measured gap therefore identifies
the combined window/overlap strategy as the effective change; changing tile
height alone is not enough.

## Full run, repeat and stability

- Full `BENCH140`, stream/16/PIPE1: all 140 scene checks passed and every
  target group passed (24: 16/16; 30: 16/16; 18: 36/36; 26: 36/36; 32:
  36/36). Every cohort's worst p95 interval was 30,774 µs. Raw serial SHA-256:
  `f0cb43d75eb6d43c73d915cabbdfac26a262cdad18fa8e1deed9e186d272300e`.
- Repeat `BENCH32`, stream/16/PIPE1: 36/36 pass, worst p95 30,776 µs. Raw
  serial SHA-256:
  `4325e4b121d427e9e6b25888b2d05e22094e89ecc4ad928a06ed1cb9a01befa5`.
- Live stability hold: `DEMO retro32-shattered-halo` ran 120.118 seconds;
  serial remained live and no reset was observed. The preceding
  `SELFTEST_RESULT,PASS,scenes=140,heap_ok=1` also passed. Raw serial SHA-256:
  `6d27dc8215e4f7f63d2943018a621acee6e4428f5df5bf8c87ed3f50a44627e4`.
- Snapshot capture SHA-256:
  `d8f5b428020f827a5a0a33f03c019baa9777cf1bb4af9ebabfb9a3dd1a5af156`.

## LCD GRAM readback

Three 320×240 controller-GRAM captures at frame 17 were decoded to RGB565 and
compared pixel-by-pixel with the independent host renderer references. All
76,800 pixels matched in each image. These are LCD readbacks, not camera
photographs.

| Scene | RGB565 exact match | FNV-32 | Screenshot |
| --- | --- | --- | --- |
| `retro18-diagonal-moire` | yes | `24db0a9d` | [PNG](lcd-snapshots-stream-o3-002/retro18-diagonal-moire.png) |
| `retro26-amber-crossfield` | yes | `22fb3e27` | [PNG](lcd-snapshots-stream-o3-002/retro26-amber-crossfield.png) |
| `aurora-sweep` | yes | `2afbfbf7` | [PNG](lcd-snapshots-stream-o3-002/aurora-sweep.png) |

The exact host PPM references are preserved in `host-reference-snapshots/`.
The capture is reproducible with:

```powershell
python tools/compare_lcd_snapshots.py `
  evidence/retro-catalog-candidate-002/physical-snapshots-stream-rows16-pipe1-002 `
  --references evidence/retro-catalog-candidate-002/host-reference-snapshots `
  --output evidence/retro-catalog-candidate-002/lcd-snapshots-stream-o3-002
```

The utility validates the capture receipt and serial hash, checks snapshot row
coverage and LCD checksum, writes PNG/RGB565/JSON artifacts, and reports exact
RGB565 matches against the supplied PPM files.

## Raw evidence and analysis

| Evidence | Path |
| --- | --- |
| Guarded flash log | `flash-o3.log` |
| Full 140-scene physical capture | `physical-bench140-stream-rows16-pipe1-001/` |
| Full-run report | `benchmark-report-stream-rows16-pipe1-001/` |
| Repeated 32-fps capture/report | `physical-bench32-stream-rows16-pipe1-002/`, `benchmark-report-stream-rows16-pipe1-002/` |
| Transfer alternatives | `physical-bench32-*/`, `benchmark-report-*/` |
| LCD readbacks and decoded images | `physical-snapshots-stream-rows16-pipe1-002/`, `lcd-snapshots-stream-o3-002/` |
| 120-second DEMO hold | `physical-demo-stability-120s-001/` |

## Follow-on

Keep the 40 MHz SPI ceiling in every visual-complexity budget. The measured
margin is only about 0.47 ms at the 32 fps target, so any future UI work or
extra per-frame computation must be benchmarked on the final combined image.
The newer 212-scene HQ candidate is already host-validated and packaged; its
O3 image is 589,296 bytes (18.733% of the 3,145,728-byte app partition) with
40,928 bytes of static RAM. Reserving 1 MiB of app space for future UI/control
code still leaves about 1.44 MiB beyond this image. This is flash headroom,
not a claim of free runtime SRAM. Its physical qualification is the next
hardware step; details are in `../../HQ-EFFECTS-002.md`.

After that, add serial controls for scene parameters (palette/hue, phase/speed,
scale, layers/blend, and detail) plus repeatable modulation sweeps. That will
let future visual and performance experiments run without reflashing for each
parameter setting.
