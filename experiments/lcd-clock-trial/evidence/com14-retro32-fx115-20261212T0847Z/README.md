# COM14 · Retro32 #115 Violet Zipper · 40→80→40 MHz

Physical COM14, CORE0, native 320×240, 16 rows, stream, PIPE1, 120 measured frames at each clock (three 40-sample repetitions, not a teardown trace). Source `e17f005369fea167f882cbb3eb4d90b88bc69881`; application SHA-256 `0f83b0655dbf884e6fe776180d82ee48b22151b6e65eceeb971a1d6bc90a63b9`. [Installation and rollback handoff](https://github.com/techrote/CYD-VISI0NS/commit/4700501e0b4f9399d96436631f94e820f9752bbe); matched local build/install provenance and authenticated running source, app0 and OTA-valid state under exclusive COM14 ownership. Retained [previous #113 reference](https://github.com/techrote/CYD-VISI0NS/commit/36392d9f057d1f568a59a8c76738e0650d3f1975).

| LCD write clock | Present interval p50 | p95 | Present/s at p50 | Exact frame-17 oracle |
|---:|---:|---:|---:|---|
| 40 MHz | 30.766 ms | 30.772 ms | 32.503 | `8b855bc7` |
| 80 MHz | 15.405 ms | 15.410 ms | 64.914 | `8b855bc7` |
| 40 MHz restore | 30.766 ms | 30.772 ms | 32.503 | `8b855bc7` |

Existing boot qualification was reused, with no probe; controlled 80 MHz lease ended and confirmed 40 MHz, lease 0, original core, default #133 demo and unchanged transport. App/rollback slots were not modified. No reason to add CORE1 for this cohort: p95 is 50 µs above the 15.360 ms payload floor, aligning with previous bus-limited findings. No claim of display scanout/optical Hz, tearing, touch responsiveness, long thermal stability or individual timings that firmware does not expose. [Sanitized original firmware records](bench.json). Next: #118 Crimson X-Ray if still unmeasured; the suggested #106 candidate already has local physical comparator records, so don't blindly repeat it. Keep the independent optional-recorder test in its own lane.
