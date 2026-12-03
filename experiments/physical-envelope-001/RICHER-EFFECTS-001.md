# Richer effects comparison laboratory 001

108 native 320×240 scenes: 36 new demonstrations plus Claude's three preserved
24-scene HQ packs. Graphics only, classic ESP32 at240MHz, ILI9341 at40MHz SPI,
RGB565 output, no scaled framebuffer or display text overlays. Quality0 is
the intended image; quality1 currently aliases it exactly. No quality reduction
is silently selected.

| IDs | Group | Target |
| --- | --- | --- |
| 0–17 | New optical fields, moire and bitplane compositions | 30fps |
| 18–35 | New flowing surfaces and full-field material textures | 30fps |
| 36–59 | Claude HQ30, unchanged renderers | 30fps |
| 60–83 | Claude HQ16, unchanged renderers | 16fps |
| 84–107 | Claude HQ32, unchanged renderers | 32fps |

Targets are design goals until measured in this exact app. Historical pack
measurements belong to their original image and configuration. New smoke and
steam are abstract full-field textures, with no plume mask or gravity source.

## Commands and comparison paths

Commands use115200baud UART on the mission CYD only. Boot starts an automatic
12-second-per-scene gallery. `LIST` reports every name and target; use names or
IDs with `DEMO` and `SNAP`.

| Command | Behavior |
| --- | --- |
| `RICH STATUS` | Active state, actual scene/tick, parameters, transport |
| `RICH GALLERY 12` | Cycle all108 with12seconds per scene |
| `RICH GROUP new` / `claude` / `all` | Select gallery group |
| `DEMO mercury-tide` | Continuous native surface animation |
| `RICH SET hue 128` | Palette offset; new36 only |
| `RICH SET phase 8192` | Phase0..65535; new36 only |
| `RICH SET speed 4` | Motion rate0..8; zero intentionally static |
| `RICH SET scale_q8 512` | Field frequency64..1024; no output scaling |
| `RICH SET amount 160` | Deformation/complexity0..255 |
| `RICH SET quality 0` | Full intended output;1 is exact alias |
| `RICH KERNEL 0` / `1` / `2` | PFX generic / incumbent specialized / new exact two-term path |
| `PFX SET layers 2` / `detail 1` / `blend 3` | Configure independent PFX comparison |
| `PFX START` | Run current PFX continuously |
| `SMOOTH pfx 600 0` |600contiguous service samples, starting tick0 before8warmups |
| `SMOOTH 0 600 0` | Same measurement on gallery scene0 |
| `KERNBENCH pfx 600 0` | Compute-only wall time, no LCD transfers |
| `SNAP 0 17` | Native LCD GRAM readback at tick17 |
| `XFER stream`, `ROWS 16`, `PIPE 1` | Qualified default display transport |
| `MEM`, `SELFTEST`, `ID`, `STOP` | Diagnostics and control |

The PFX candidate explicitly unrolls2layers×detail1 and1layer×detail2, hoists
row terms, advances coordinates by exact recurrence, and replaces runtime
term averaging with its exact constant form. It adds no persistent allocation.
Other PFX tuples fall back to the incumbent specialization. Full equations and
native oracle results: [PFX research](research/RICHER-PFX-OPT-001.md).

## Smoothness evidence contract

`SMOOTH` retains up to600consecutive intervals in fixed BSS. No serial output
or allocation occurs in the measured loop. Eight warmups precede samples;
each sample advances tick, renders, and yields. Raw sample output follows the
final DMA drain. Reported statistics include p50/p95/p99, maximum, missed30/24fps
deadlines and longest consecutive30fps miss run. The capture tool independently
recomputes statistics from raw samples and checks scene, firmware and mission MAC.

Under PIPE1 these are task service intervals; the final transfer can still be
in flight when rendering returns. Tail drain time is retained separately.
They are not panel scanout or optical completion timestamps. Compute-only
results use the same native tiles and frame-cache work; their interval also
includes yield. Heap before/after brackets rendering and final DMA drain,
before serial sample output; integrity is checked afterward.

## Build, host references and physical campaign

From the experiment directory run `pio run -e cyd-richer-o2 -e cyd-richer-o3`.
`python tools/package_richer.py` preserves binaries, exact source archive,
source digest and checks under [evidence/richer-effects-001](evidence/richer-effects-001).
The source digest covers all files in`src`, platformio.ini and identity.py.

Native O2/O3, sanitizer and integration checks distinguish host correctness
from hardware timing. All72Claude scenes must match the original pack functions
exactly at ticks17/120. All108native tick17 RGB565 references and PNGs are in
[lineup-host](evidence/richer-effects-001/lineup-host/README.md).

Physical installation requires mission MAC`b8:bb:11:82:b2:24` and writes only
the packaged application at`0x10000`, using the existing guarded`tools/flash.py`.
Retain the previous qualified image for restoration. No other COM port is opened.

Campaign driver examples (from repository root, use a fresh output directory):

```powershell
python experiments/physical-envelope-001/tools/richer_campaign.py --firmware experiments/physical-envelope-001/evidence/richer-effects-001/firmware-o3.bin --output experiments/physical-envelope-001/evidence/richer-effects-001/physical-screen-001 --scenes all --frames 120 --repeats 1
python experiments/physical-envelope-001/tools/richer_campaign.py --firmware experiments/physical-envelope-001/evidence/richer-effects-001/firmware-o3.bin --output experiments/physical-envelope-001/evidence/richer-effects-001/physical-pfx-2x1-001 --scenes pfx --kernels 0,1,2 --pfx 2,1,3 --frames 600 --repeats 3
```

Add`--cpu-only`for isolated generation,`--snapshots`for native GRAM captures,
`--set amount=192`for new-effect modulation, or`--plan-only`for offline preflight.
Repeat both PFX shapes, screen all108, then qualify slow/hitching scenes across
longer tick windows and transitions. Retain misses. An all-frame deadline pass
is stronger than p95. Firmware installation and physical results are recorded
separately from this guide; never infer a hardware pass from a host atlas.
