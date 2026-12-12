# COM13 helper · Rapid Machina alternate test card

04:07 UTC · Software-only. Safe distinct on-installed-image follow-up, not a rerun of Kinetic Machina or a flash request. Parent guarded PR #40 source `b5271a652c80dd8f44f04100ce1e496241a8c3b3`; no source or firmware changed in this run. Exact code built from that tree on the Dot cloud host; no native ESP32 timing, emulator or DevRig access. #39 remains unchanged and not authorized for install.

Rapid Machina, preset 0 default model and seed **1448104525**, palette 0, x/y .5, HUD off. 30 warmups + 48 fixed ticks. Independently vary compute, raster worker use and strip height, with order rotated across immutable state. 384 copies of 76,800 pixels compare byte-for-byte against the row oracle. 48 sample-level frame/state pairs identical across all eight configs; final state `1e132ce59c7ea90d` and frame `4b153ccb416eed0c`. Each path transmitted 76,800 modeled pixels (30 or 15 submits). Delayed memory sink verifies ownership, **not** SPI or optical pacing.

| Compute | Rows | Raster | Host sim p50 µs | Host present p50 µs | Host join p50 µs |
|---|---|---|---:|---:|---:|
| 0 | 8 | serial | 751.5 | 122 | 0 |
| 0 | 8 | two-host-threads | 751.5 | 708 | 450 |
| 0 | 16 | serial | 751.5 | 118 | 0 |
| 0 | 16 | two-host-threads | 751.5 | 398 | 232.5 |
| 1 | 8 | serial | 764 | 121 | 0 |
| 1 | 8 | two-host-threads | 764 | 683 | 377.5 |
| 1 | 16 | serial | 764 | 118 | 0 |
| 1 | 16 | two-host-threads | 764 | 409.5 | 198 |

This differs from Kinetic Machina: no saved simulation time here on the host. OS thread overhead dominates host raster, so neither result ranks board modes. **Physical suggestion**: enroll `vault-rapid-machina` into the existing buffered runner by first verifying this exact seed and accepted controls, pin stream/8, 40 MHz, cap/damage/HUD off, auto horizon, run one 00→01→11→10 fixed-step set with zero mid-window commands, enforce both independent final oracles and restore start tuple/NVS. Distinct fallback if the parent is busy; no reason to repeat Kinetic or to flash #39. If guards reject a tuple, stop and preserve the receipt.

Reproduce using [host harness](https://github.com/techrote/CYD-VISI0NS/tree/1dbe4b9/docs/com13-vault-guarded-comparison) at the preceding helper revision, setting CaseCount=4 and choices `{{8,false},{8,true},{16,false},{16,true}}`. Compile core with GCC 14.2.0, `-O3 -std=c++17 -fno-fast-math -ffp-contract=off -pthread -Iinclude`, all non-ESP32 .cpp under src/{app,kernels,kernel_scenes,population,display}. Run `--scene vault-rapid-machina --compute 0` and `--compute 1`.
