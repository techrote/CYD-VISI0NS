# External parameter control rig 001

## Purpose

This is a separate serial-controlled parametric field for trying visual
settings and measuring their cost without reflashing for each value. The
existing 212 named scenes and their hashes remain unchanged. PFX draws directly
at 320×240 RGB565, has no text overlays or scaling, and allocates no memory
when a parameter changes.

The PFX build environments are `cyd-retro-pfx-o2` and `cyd-retro-pfx-o3`.
The HQ candidate environments do not enable the rig. The initial defaults are
`phase=0,speed=2,hue=0,scale_q8=256,layers=3,blend=1,detail=2`.

## Serial commands

Commands use the existing 115200 baud USB serial link. Each `PFX` command
returns a record followed by `END,PFX`.

The host sweep tool opens COM28 with DTR/RTS held low, sends the read-only `ID`
query first, and verifies the classic ESP32 identity and exact packaged-image
MD5 before sending `STOP` or any other state-changing command. A mismatched
device therefore receives no command beyond `ID`.

| Command | Meaning |
| --- | --- |
| `PFX STATUS` | Read active state and full current tuple. |
| `PFX SET <name> <value>` | Validate one parameter, then update it atomically. |
| `PFX START` | Start the live PFX field from tick 0. |
| `PFX STOP` | Stop live PFX after any in-flight DMA completes; retain settings and last pixels. |
| `PFX BENCH <frames>` | Deterministic benchmark with 3 warmups and 3–120 measured frames, using the current tuple and transport settings. |
| `SNAP pfx [tick]` | Read back the current tuple's native LCD GRAM pixels at the selected tick (default 17). |

Parameter bounds and meaning:

| Name | Range | Meaning |
| --- | ---: | --- |
| `phase` | 0–65535 | Q16 turn offset; the high 10 effective bits select the fixed sine-table phase. |
| `speed` | 0–8 | Phase-table steps per displayed frame; zero freezes the field. |
| `hue` | 0–255 | Offset into the fixed prism palette, applied before palette lookup. |
| `scale_q8` | 64–1024 | Spatial frequency in Q8 units (0.25×–4×). |
| `layers` | 1–8 | Number of crossed wave planes. |
| `blend` | 0–3 | 0 average-sum, 1 product interference, 2 absolute difference, 3 sign-gated wave. |
| `detail` | 1–4 | Harmonics per plane; this deliberately increases inner-loop work. |

Every state/acknowledgment/benchmark/snapshot record includes the seven
parameters in this order: `phase,speed,hue,scale_q8,layers,blend,detail`, then
`tuple=hhhhhhhh`. The tuple is FNV-1a-32 initialized to 2166136261 over the
parameters as seven uint16 little-endian fields. This makes host sweeps
auditable and distinguishes equal-looking parameter settings from missing
updates.

`PFX BENCH n` starts its sample tick at 0 for every invocation, measures 3
warmups and `n` frames, and does not alter the live tick. The result record
contains render and completed-frame interval p50/p95 plus `fps_p95_x100`. The
interval uses the active DMA transport and includes the cooperative task yield;
it is not an optical panel scanout measurement. Timing samples are emitted only
after the measurement loop, for example
`PFX_SAMPLE,index=0,render_us=30742,interval_us=30750,tuple=00ccf5ac`.
The sample tuple hash ties the raw sample to the full tuple in the summary. The
summary also carries `frame_tick=n+2` and `frame_hash=hhhhhhhh`: an FNV-1a-32
hash of the final measured frame's RGB565 pixels, low byte then high byte.
That hash is recomputed after timing in 16-row tiles, so it adds no work to
timed frames. It describes the renderer output; `SNAP` separately reads back
and hashes controller GRAM. `heap_free`, `heap_largest`, `heap_min_free`, and
`heap_integrity` are sampled after the timed loop and post-timing hash, without
running the `MEM` 64 KiB allocation probe.

`SNAP pfx 17` returns the same `BEGIN,SNAP` / 240 `LCDROW` / `SNAP_RESULT`
records used by existing captures, with the full tuple in the snapshot
context. The current `tools/capture.py` and
`tools/compare_lcd_snapshots.py` validate the readback. Serial diagnostics
never render to the panel.

## Build and host validation

```powershell
pio run -e cyd-retro-pfx-o2
pio run -e cyd-retro-pfx-o3

g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc `
  tools/retro_param_lab_check.cpp src/retro_param_lab.cpp src/hq_tables.cpp `
  -o .work/retro-pfx-check-o2.exe
.work/retro-pfx-check-o2.exe

g++ -std=c++17 -O3 -Wall -Wextra -Wpedantic -Werror -Isrc `
  tools/retro_param_lab_check.cpp src/retro_param_lab.cpp src/hq_tables.cpp `
  -o .work/retro-pfx-check-o3.exe
.work/retro-pfx-check-o3.exe
```

Built O2/O3 application images and their provenance are packaged under
`evidence/retro-param-control-rig-001/`; see `build-manifest.json` for exact
digests. The target image includes the existing showcase scenes and enables
the rig with `VLAB_RETRO_PFX`.

The host checker compares deterministic output, motion, palette diversity,
full-frame output against 4/8/16-row tiling, and an offset edge tile across
representative parameter tuples. Physical timing and visual results are
recorded by the board qualification below.

## Physical qualification

The O3 image is installed on the verified mission CYD at COM28. The physical
UART control path, live parameter mutation, invalid-range rejection, native
LCD GRAM readback, heap probe, transfer modes and the 1–8 layer × 1–4 detail
performance matrix have been exercised. A 120-second live preview plus
20 × 120-frame repeats passed at 24 fps for 1×1 and at 18 fps for 2×1.

The full measurements, exact p95 table, transport/blend comparisons, raw
serial evidence, LCD snapshots, and a reproducible aggregation script are in
[`evidence/retro-param-control-rig-001/PHYSICAL-QUALIFICATION-001.md`](evidence/retro-param-control-rig-001/PHYSICAL-QUALIFICATION-001.md).
The continued PIPE0/PIPE1 crossover and layered blend experiments are in
[`evidence/retro-param-control-rig-001/PHYSICAL-QUALIFICATION-002-PIPELINE-AND-BLENDS.md`](evidence/retro-param-control-rig-001/PHYSICAL-QUALIFICATION-002-PIPELINE-AND-BLENDS.md).
Only the 1-layer/1-harmonic tuple reaches 24 fps; the minimum-work setting
misses 26 fps by 43 µs. The extended campaign remains active for further
optimization and qualification work.
