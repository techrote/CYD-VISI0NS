# COM14 Retro32 #113: Rose Phase Raster

Exact worker `e17f005369fea167f882cbb3eb4d90b88bc69881`. CORE0, original 320×240 RGB565, 16-row stream/PIPE1, 120 measured intervals per clock at 40→80→40 MHz. Existing qualification reused, no probe.

| MHz | p50 µs | p95 µs |
|---:|---:|---:|
| 40 | 30766 | 30772 |
| 80 | 15404 | 15410 |
| 40 | 30766 | 30772 |

Identical expected software frame-17 `8aa6c62e`; 64.92 median firmware presents/sec at 80. p95 is within 50 µs of nominal wire floor, so no dual rerun. Firmware restored 40 MHz, lease off, original core/stream settings; no flash. Not optical refresh/tearing. Next unmatched #115, oracle `8b855bc7`. [Raw benchmark receipts](bench.json).
