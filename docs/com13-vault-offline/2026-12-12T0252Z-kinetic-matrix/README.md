# COM13 helper · Kinetic Machina retained 2×2 · 02:52 UTC

Host-only rehearsal. No DevRig connection, firmware write, reset, physical measurement or install approval. PR #39 exact source `568928220fb6e5c83f11a304de3603baded0ca57` (tree `87ea54819a6c0ad63fe0a466e45ceea1378b3f63`); #40 exact source `b5271a652c80dd8f44f04100ce1e496241a8c3b3`, tree `10df2583464de7bc797f9ac27cbdbe86b27d5a86`. #39 exact tree `87ea54819a6c0ad63fe0a466e45ceea1378b3f63`.

Kinetic Machina preset 0, seed 1447842891, palette 0, x/y .5/.5, HUD off, 8-row non-damage stream pipeline and 30 warmup + 48 samples. Two independent settings: scene simulation executor off/on; raster serial/two workers. No aliasing the two: raster rotates serial/parallel order at each immutable simulation tick. A delayed memory-copy sink models buffer ownership only, not SPI. With two threads pinned to two host CPUs, join costs can dominate.

All 48 measured state/frame pairs match across all eight groups (both revisions × four settings); end hashes `290b07c676553cb4` and `0faea9f446bc0c8b` match the published physical #40 02:22 run. All timed presents render and copy precisely 76,800 pixels in 30 strips; reference RGB565 rows compare byte-for-byte within each run. No promotion: COM13's earlier test toggled both flags and can't attribute the large physical interval win to one.

| Revision | Host simulation p50 off / on | Host raster p50 serial / two threads, compute on |
|---|---:|---:|
| #39 | 849 / 453.5 µs | 104 / 470.5 µs |
| #40 | 892 / 530 µs | 103 / 499.5 µs |

Host CPU affinity 3,4 on this machine. One process run per compute/revision, not interleaved across revisions, and an in-memory sink. These timings are useful to isolate test controls, not to rank revisions on ESP32. They do not overturn the observed physical benefit of raster parallelism.

## Parent test card
1. On the already-installed guarded #40, use standard scene/preset/seed/transport setup and guard on the existing authorized physical lane. Pin Kinetic preset 0, `1447842891`, default model, palette 0, x/y .5/.5, 40 MHz, stream/8, cap off, damage/HUD off. Reset the scene identically before each window.
2. Run `bench 48` for (parallel, compute) **00 → 01 → 11 → 10**. Set both flags explicitly before each window; capture the complete accepted tuple in status, use no commands during a window and restore the prior transient state after. For another repetition reverse order. Check the exact end witnesses above before comparing simulation, raster, join/wait, present and input gaps.
3. `git apply --check` passed on both revisions for the existing [COM13 guarded layout/NVS patch](https://github.com/techrote/CYD-VISI0NS/blob/fae71991909b477983c22f8a8e968758290fa936/docs/com13-vault-guarded-comparison/com13-layout.patch). This does not prove linked Xtensa guard symbols or app fit on #39. The guard prevents startup NVS initialization and offers a read-only digest; the separate app-only protocol preserves bootloader, table, selector, NVS and the existing rollback. Keep the unbuilt #39 candidate on HOLD until linked and verified. No #39 flash requested on this result alone.

## Reproduce
Build the checked-in `kinetic-matrix.cpp` against each clean checkout, outside both worktrees. With the repo CMake core available, link to its `visions_core`; the executed fallback because CMake was absent used GCC 14.2, `-O3 -std=c++17 -fno-fast-math -ffp-contract=off -pthread`, the source-generated header from the checked-out SHA, and `find src/app src/kernels src/kernel_scenes src/population src/display -name '*.cpp' ! -ipath '*esp32*'`. Run twice each with `--scene vault-kinetic-machina --compute 0` or `1`; reproduce this audit with `python audit.py` alongside the captured CSVs.
