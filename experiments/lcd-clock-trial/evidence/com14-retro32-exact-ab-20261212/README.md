# Exact Retro Catalog FX at 40/80 MHz on COM14

**Measured on a real ESP32-2432S028R with ILI9341.** This is the historical Retro
Catalog path, not the lightweight substitute scenes tested on the resident
VISI0NS player. The comparator [02c30ce](https://github.com/techrote/CYD-VISI0NS/commit/02c30ce71d1c73776a4bae3a0e7c2dbef45db3c5)
used the authenticated archive's scene kernels and stream / 16-row / PIPE1
transport; 14 historical source/header files were byte-identical. The
413,440-byte app SHA-256 was
`7cb15626022da1a380e9844c65c8fae08c37ad9ef92eac494ec12aaf3a14d037`.
Host validation compared original 4-row, 16-row serial, and concurrent
8+8-row rendering for all 140 scenes at four ticks, exact RGB565.

The app-only resident OTA went to app0 (0x10000) after the exact source
fingerprint and slot/identity checks. Bootloader and partition table remained in
place. The comparator booted at 40 MHz, emitted the exact clean identity and
passed its on-board startup test including SHA verification of the original
app1 and a stock-speed full-screen GRAM pattern. The separate 7-pass probe
then returned **zero errors out of 537,600 RGB565 checks** at the fixed
4 MHz read clock. Pattern generation/write/drain medians were 36.426 ms at
40 MHz and 21.070 ms at 80 MHz; those are not raw LCD wire times.

## Matched firmware throughput

Each row below is a 40/80/40 MHz triplet. Every cohort has three repeats of
40 measured frames plus three untimed warm-ups per repeat. Total:
18 cohorts, 2,160 timed native-resolution frames, identical 153,600-byte
frame payloads. Same original DMA pipeline and worker option per triplet.
Frame-17 software oracles matched the original serial implementation in all
clock/core combinations. The Aurora Sweep hash also matches its retained
[historical physical GRAM capture](../../../physical-envelope-001/evidence/retro-catalog-candidate-002/TRANSPORT-QUALIFICATION-001.md).

| Archived FX | Raster rows | 40 MHz FPS | 80 MHz FPS | 40 MHz return FPS | 80 MHz p95 interval | FNV-32 |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| #133 retro32-shattered-halo | serial rows | 32.499 | 64.906 | 32.499 | 15.414 ms | `a675aa47` |
| #133 retro32-shattered-halo | split rows | 32.499 | 64.901 | 32.499 | 15.414 ms | `a675aa47` |
| #135 retro32-redshift | serial rows | 32.503 | 64.914 | 32.503 | 15.409 ms | `63a48bf5` |
| #135 retro32-redshift | split rows | 32.503 | 64.914 | 32.503 | 15.408 ms | `63a48bf5` |
| #17 aurora-sweep | serial rows | 32.503 | 64.914 | 32.503 | 15.409 ms | `2afbfbf7` |
| #17 aurora-sweep | split rows | 32.503 | 64.914 | 32.503 | 15.408 ms | `2afbfbf7` |

The original works at the SPI limit at both settings: the 80 MHz payload floor
is 15.360 ms and measured p50 was 15.405–15.408 ms. On these exact cheap FX,
splitting rows onto both cores adds no throughput; this does not contradict
[the resident proxy matrix](../com14-light-fx-dual-ab-20261212/), where heavier
raster workloads gained from using both cores. The numbers are **firmware
frame service**, not a measured 65 Hz panel scanout, touch latency, or optical
tearing result. 80 MHz remains an opt-in physical test, not a board-wide or
production default; optical assessment and long-run qualification are not
established by these tests.

## Return and preservation

The comparator SHA-checked app1, selected it and software-restarted. The
first immediate status assertion did not match its full strict tuple; the
failing field was not logged, so no cause is attributed. Two later identity
checks confirmed original app1 `31d39fd` running and selected at 0x150000, OTA
state 2 (VALID), slot size 0x140000, same clean source tree, ready/touch ready,
40 MHz, and the original runtime settings.

Only after that verification, the guarded resident uploader staged the exact
929,568-byte previous app0 application (`08c1f5ce535af305123c842748c0d6716a4433c2993cdedf93815e7664274caa`)
into inactive 0x10000, completing SHA and ESP image validation and receiving
ABORT acknowledgment. The comparison build was not left on either slot.
App1 was again verified selected, running and VALID with identical settings.
This re-establishes app0 application bytes, not the whole 0x140000-byte
partition contents or prior boot metadata. App0 was never selected or run in
this restoration step. No bootloader, partition table, NVS or other board
was targeted.

[Structured results, exact frame hashes and serial receipts](results.json).
