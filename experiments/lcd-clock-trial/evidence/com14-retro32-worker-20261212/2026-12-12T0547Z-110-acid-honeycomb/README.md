# COM14 Retro32 #110 Acid Honeycomb

Scheduled 05:47 UTC, 12 Dec 2026. Exact runtime `e17f005369fea167f882cbb3eb4d90b88bc69881`; app0 and established per-boot qualification reused with no new probe. 320×240 RGB565, stream, 16 rows, PIPE1, CORE0. Each leg ran 120 measured frames.

| LCD | Interval p50 / p95 | Median presents/s |
|---|---:|---:|
| 40 MHz | 30,766 / 30,773 µs | 32.50 |
| 80 MHz | 15,405 / 15,410 µs | 64.91 |
| 40 MHz return | 30,766 / 30,773 µs | 32.50 |

All three legs returned frame-17 `53a5f76f`, matching the four-row firmware reference and [prior independent host oracle](https://github.com/techrote/CYD-VISI0NS/blob/4ff5a0b09596d1ba6b0afd42e8b51963e48ad723/experiments/lcd-clock-trial/evidence/com14-retro32-offline/2026-12-12T0402Z-next-oracles.md). Heap integrity reported 1. The 80 MHz p95 is 50 µs over the 15,360 µs wire floor, so dual-render retesting was not warranted. This measures firmware throughput, not optical scanout, tearing, touch latency or per-frame maxima. [Sanitized firmware receipts](receipt.json). Runner restored 40 MHz, no lease, CORE0, stream/16/PIPE1; no flash or slot changes. Next cohort #112 unless historical ranking or other published measurements supersede it.
