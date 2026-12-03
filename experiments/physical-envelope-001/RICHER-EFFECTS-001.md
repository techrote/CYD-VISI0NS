# Richer effects comparison laboratory 001

114 native 320×240 scenes: 36 new demonstrations, 72 preserved Claude scenes,
and six dramatic derivatives based on Claude's examples. Graphics only, classic ESP32 at 240 MHz, ILI9341 at 40 MHz SPI,
RGB565 output, no scaled framebuffer or display text overlays. Quality 0 is
the intended image; quality 1 currently aliases it exactly. No quality reduction
is silently selected.

Measured results, memory/bandwidth budgets and remaining candidate-004
qualification work are summarized in [RICHER-OUTCOMES-001](RICHER-OUTCOMES-001.md).

| IDs | Group | Target |
| --- | --- | --- |
| 0–17 | New optical fields, moire and bitplane compositions | 30 fps |
| 18–35 | New flowing surfaces and full-field material textures | 30 fps |
| 36–59 | Claude HQ30, unchanged renderers | 30 fps |
| 60–83 | Claude HQ16, unchanged renderers | 16 fps |
| 84–107 | Claude HQ32, unchanged renderers | 32 fps |
| 108–109 | Claude HQ30 derivatives | 30 fps target |
| 110–111 | Claude HQ16 derivatives | 16 fps target |
| 112–113 | Claude HQ32 derivatives | 32 fps target |

Targets are design goals until measured in this exact app. Historical pack
measurements belong to their original image and configuration. New smoke and
steam are abstract full-field textures, with no plume mask or gravity source.
Derivative designs are documented in the three `RICHER-CLAUDE*-DERIVATIVES-001`
notes. Candidate 004's six derivative scenes have now been installed and each
ran three 600-frame physical cohorts. `ringed-world` met its inherited 16 fps
target in all three runs; the other five missed their inherited targets. The
complete service-time table, raw samples and verified LCD GRAM readbacks are in
the candidate [build and evidence](evidence/richer-effects-004/README.md) and
[physical report](evidence/richer-effects-004/PHYSICAL-RESULTS-001.md).

Candidate 004 includes the candidate 003 source fixes, six derivatives and
three-zone touch controls. Both O2 and O3 builds and the native 114-scene lineup
check pass; the host reference run recorded 228 dispatch, 684 tile-split and 42
motion checks. The hardware touch gestures remain unverified pending an
owner-operated check. Candidate 002's earlier 36-scene cohort remains useful
historical evidence; it is not the currently installed image.

## Commands and comparison paths

Commands use 115200 baud UART on the mission CYD only. Boot starts an automatic
12-second-per-scene gallery. `LIST` reports every name and target; use names or
IDs with `DEMO` and `SNAP`.

| Command | Behavior |
| --- | --- |
| `RICH STATUS` | Active state, actual scene/tick, parameters, transport |
| `RICH GALLERY 12` | Cycle all 114 with 12 seconds per scene |
| `RICH GROUP new` / `claude` / `derivatives` / `all` | Select gallery group |
| Left / right screen-third tap | Previous / next effect |
| Middle screen-third hold (650 ms) | Toggle automatic gallery playback |
| `DEMO mercury-tide` | Continuous native surface animation |
| `RICH SET hue 128` | Palette offset; new 36 only |
| `RICH SET phase 8192` | Phase 0..65535; new 36 only |
| `RICH SET speed 4` | Motion rate 0..8; zero intentionally static |
| `RICH SET scale_q8 512` | Field frequency 64..1024; no output scaling |
| `RICH SET amount 160` | Deformation/complexity 0..255 |
| `RICH SET quality 0` | Full intended output; 1 is an exact alias |
| `RICH KERNEL 0` / `1` / `2` | PFX generic / incumbent specialized / new exact two-term path |
| `RICH LUT 0` / `1` | Exact polar table in flash / internal SRAM (candidate 002) |
| `PFX SET layers 2` / `detail 1` / `blend 3` | Configure independent PFX comparison |
| `PFX START` | Run current PFX continuously |
| `SMOOTH pfx 600 0` | 600 contiguous service samples, starting tick 0 before 8 warmups |
| `SMOOTH 0 600 0` | Same measurement on gallery scene 0 |
| `KERNBENCH pfx 600 0` | Compute-only wall time, no LCD transfers |
| `SNAP 0 17` | Native LCD GRAM readback at tick 17 |
| `XFER stream`, `ROWS 16`, `PIPE 1` | Qualified default display transport |
| `MEM`, `SELFTEST`, `ID`, `STOP` | Diagnostics and control |

The CYD's XPT2046 touch controller is polled on its independent SPI bus. The
invisible three-zone gestures add no labels or performance-test overlays. See
[RICHER-TOUCH-001](research/RICHER-TOUCH-001.md) for gesture and timing details;
gesture behavior awaits a physical touch check, and polling overhead has not
been isolated from renderer cost.

The PFX candidate explicitly unrolls 2 layers × detail 1 and 1 layer × detail 2, hoists
row terms, advances coordinates by exact recurrence, and replaces runtime
term averaging with its exact constant form. It adds no persistent allocation.
Other PFX tuples fall back to the incumbent specialization. Full equations and
native oracle results: [PFX research](research/RICHER-PFX-OPT-001.md).

Candidate 002 allocates 76,800 bytes of internal SRAM once at startup for an
exact copy of the polar table. Allocation failure safely keeps flash lookup.
The allocation persists in both modes; selection itself allocates nothing.
`RICH STATUS` reports `polar_sram` and actual `polar_bytes`. Matched comparisons
use the same image, native pixels, parameters and transport. The earlier fixed
BSS attempt failed by 1,640 bytes in the static DRAM linker region; its negative
build log is retained. [Polar placement notes](research/RICHER-POLAR-LUT-001.md)
explain the distinction between static storage and available internal heap.

## Smoothness evidence contract

`SMOOTH` retains up to 600 consecutive intervals in fixed BSS. No serial output
or allocation occurs in the measured loop. Eight warmups precede samples;
each sample advances tick, renders, and yields. Raw sample output follows the
final DMA drain. Reported statistics include p50/p95/p99, maximum, missed 30/24 fps
deadlines and the longest consecutive 30 fps miss run. The capture tool independently
recomputes statistics from raw samples and checks scene, firmware and mission MAC.

Under PIPE 1 these are task service intervals; the final transfer can still be
in flight when rendering returns. Tail drain time is retained separately.
They are not panel scanout or optical completion timestamps. Compute-only
results use the same native tiles and frame-cache work; their interval also
includes yield. Heap before/after brackets rendering and final DMA drain,
before serial sample output; integrity is checked afterward.

## Build, host references and physical campaign

From the experiment directory run `pio run -e cyd-richer-o2 -e cyd-richer-o3`.
`python tools/package_richer.py` preserves binaries, exact source archive,
source digest and checks under [evidence/richer-effects-001](evidence/richer-effects-001).
Evidence packages are immutable; use `--output evidence/richer-effects-003`
when packaging another revision. Candidate 001 preserves the baseline image;
[candidate 002](evidence/richer-effects-002/README.md) retains the SRAM comparison.
The source digest covers all files in `src`, platformio.ini and identity.py.

Native O2/O3, sanitizer and integration checks distinguish host correctness
from hardware timing. All 72 Claude scenes must match the original pack functions
exactly at ticks 17/120. All 108 native tick 17 RGB565 references and PNGs are in
[lineup-host](evidence/richer-effects-001/lineup-host/README.md).

Physical installation requires mission MAC `b8:bb:11:82:b2:24` and writes only
the packaged application at `0x10000`, using the existing guarded `tools/flash.py`.
Retain the previous qualified image for restoration. No other COM port is opened.

Campaign driver examples (from repository root, use a fresh output directory):

```powershell
python experiments/physical-envelope-001/tools/richer_campaign.py --firmware experiments/physical-envelope-001/evidence/richer-effects-001/firmware-o3.bin --output experiments/physical-envelope-001/evidence/richer-effects-001/physical-screen-001 --scenes all --frames 120 --repeats 1
python experiments/physical-envelope-001/tools/richer_campaign.py --firmware experiments/physical-envelope-001/evidence/richer-effects-001/firmware-o3.bin --output experiments/physical-envelope-001/evidence/richer-effects-001/physical-pfx-2x1-001 --scenes pfx --kernels 0,1,2 --pfx 2,1,3 --frames 600 --repeats 3
```

Add `--cpu-only` for isolated generation, `--snapshots` for native GRAM captures,
`--set amount=192` for new-effect modulation, or `--plan-only` for offline preflight.
Repeat both PFX shapes, screen all 108, then qualify slow/hitching scenes across
longer tick windows and transitions. Retain misses. An all-frame deadline pass
is stronger than p95. Firmware installation and physical results are recorded
separately from this guide; never infer a hardware pass from a host atlas.
