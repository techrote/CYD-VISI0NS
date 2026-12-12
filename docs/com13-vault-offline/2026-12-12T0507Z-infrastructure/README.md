# COM13 helper · Vault Infrastructure candidate
05:07 UTC · Host-only exact #40 source `b5271a652c80dd8f44f04100ce1e496241a8c3b3`, no hardware and no firmware changes. Following the [Kinetic strip experiment](https://github.com/techrote/CYD-VISI0NS/blob/6bd37d03b0172c88128bac3e60d5b834b6b26635/docs/com13-vault-guarded-comparison/2026-12-12T0452Z-kinetic-four-row.md), establish distinct Infrastructure preset 0 on retained firmware as a follow-up. Seed 1447842889, palette 0, x/y=.5, auto horizon, cap/damage/HUD off; 30 warmup + 48 measured frames. Both compute settings, 8-row serial and 4/8/16-row two-thread choices.
 
All 384×76,800 RGB565 comparisons matched the host row oracle; all frame/state hash pairs match across all 48 ticks, no pixel count changes. Final frame **`8246127c953a351c`** and state **`e9025d1109c2783c`**. This does not measure touch, optical or ESP32 pacing. Host compute-on was slower, which did not predict the recent physical Rapid Machina result. Use the on-board run for timing.
 
| Compute | Rows | Worker | Host sim p50 µs | Host present p50 µs | Join p50 µs | Submits |
|---:|---:|---|---:|---:|---:|---:|
| 0 | 16 | two-host-threads | 854.5 | 287.5 | 0.5 | 15 |
| 0 | 4 | two-host-threads | 854.5 | 461 | 2 | 60 |
| 0 | 8 | serial | 854.5 | 234.5 | 0 | 30 |
| 0 | 8 | two-host-threads | 854.5 | 348 | 1 | 30 |
| 1 | 16 | two-host-threads | 943 | 289 | 0 | 15 |
| 1 | 4 | two-host-threads | 943 | 466 | 3 | 60 |
| 1 | 8 | serial | 943 | 236 | 0 | 30 |
| 1 | 8 | two-host-threads | 943 | 350.5 | 1 | 30 |
 
**Physical test card**: select `vault-infrastructure` only after authenticating exact #40. At stream/8 and 40MHz test 00→01→11→10 once with the known buffered runner, fixed ticks and no mid-window commands. Pin the two hash witnesses above and restore transient tuple/NVS. Do not use #39 or rerun Kinetic. A separate actual touch test is needed to connect findings to latency.
 
[Exact harness](matrix.cpp) from [existing host oracle](https://github.com/techrote/CYD-VISI0NS/blob/1dbe4b9/docs/com13-vault-offline/2026-12-12T0252Z-kinetic-matrix/kinetic-matrix.cpp), changed CaseCount and Choices only. [Compute off](off.csv) and [compute on](on.csv) raw receipts. GCC 14.2.0 `-O3 -std=c++17 -fno-fast-math -ffp-contract=off -pthread -Iinclude`; link non-ESP32 sources under src/{app,kernels,kernel_scenes,population,display}. Run `--scene vault-infrastructure --compute 0`, then 1.
