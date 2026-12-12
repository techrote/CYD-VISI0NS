# COM14 · Retro32 #118 Crimson X-Ray, qualified 40/80/40 MHz

Exact worker `e17f005369fea167f882cbb3eb4d90b88bc69881`, source-tree SHA-256 `310aee94b9f3b7efa89dcdaaf8eca1fa66339222aa837888968939bf0b052a4e`, approved app `0f83b0655dbf884e6fe776180d82ee48b22151b6e65eceeb971a1d6bc90a63b9`. Verified local app/install proof and running identity, VALID app0 and boot-scoped qualification before test. Used the existing bounded lease and immutable staged runner; no GRAM repeat, flash, reset, OTA or NVS writes. CORE0, stream/16/PIPE1, native 320×240. 120 firmware samples in each window (3 × 40).

| MHz | p50 µs | p95 µs | Presents/s from p50 |
|---:|---:|---:|---:|
| 40 | 30766 | 30773 | 32.503 |
| 80 | 15404 | 15410 | 64.918 |
| 40 | 30766 | 30773 | 32.503 |

All frame17 exactness receipts matched each other and the [pre-pinned independent oracle](https://github.com/techrote/CYD-VISI0NS/commit/2b6cebce15fa4a6c6b13973fb370b0c4fcd4feca), `2a3803c7`. 80 MHz p95 is only 50 µs above the 15,360 µs wire floor, so no dual-row repeat is warranted. Restored 40 MHz idle, lease 0, boot-qualified flag 1, CORE0, stock stream and standard #133 demo. [Actual firmware receipts](bench.json); individual timing samples, optical FPS, tearing and touch response are not measured. Scope is just this effect and board; no default or schedule change.
