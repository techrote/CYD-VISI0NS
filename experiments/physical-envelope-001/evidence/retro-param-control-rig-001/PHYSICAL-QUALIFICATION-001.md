# PFX physical parameter-control qualification 001

## Installed image and board

- Mission board: classic ESP32-D0WD-V3 rev3.1, dual-core LX6 at 240 MHz, 4 MiB flash, no PSRAM.
- Display: ILI9341, native 320×240 RGB565, SPI write 40 MHz and read 4 MHz.
- Image: O3, SHA-256 `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`.
- Source digest: `b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a`.
- The COM28 downloader probe matched mission MAC `b8:bb:11:82:b2:24`; the application-only write at `0x10000` was verified.
- The first post-flash serial handshake returned no bytes. A manual BOOT-release/RESET started the app; the read-only identity and PFX status then matched the packaged image.
- No CPU or SPI overclocking was used. COM16 and COM27 were not accessed.

Physical timing values below are completed frame-service intervals, not optical panel scanout. The rig renders at native resolution with no text overlay or scaling.

## Parameter envelope

The full grid held `phase=0,speed=4,hue=128,scale_q8=512,blend=1`, varied layers 1–8 and detail 1–4, and ran 120 samples × 3 repeats for each tuple on stream16/PIPE1.

| Layers × detail | 1 | 2 | 3 | 4 |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 38.504 ✓24 | 48.500 | 55.911 | 63.658 |
| 2 | 49.147 | 69.136 | 83.959 | 99.441 |
| 3 | 59.473 | 89.450 | 111.687 | 134.899 |
| 4 | 69.777 | 109.755 | 139.415 | 170.365 |
| 5 | 80.097 | 130.069 | 167.142 | 205.826 |
| 6 | 90.410 | 150.376 | 194.867 | 241.294 |
| 7 | 100.731 | 170.687 | 222.593 | 276.755 |
| 8 | 111.042 | 190.994 | 250.318 | 312.222 |

The full grid contains 32 tuples, 96 repeated runs and 11,520 raw frame samples.
At p95, 1/32 tuples meet 24 fps, 3/32 meet 18 fps, and 5/32 meet 16 fps.
Only 1 layer × 1 harmonic reaches 24 fps. It misses 26 fps by 43 µs (38,504 µs versus the 38,461 µs limit); no tested tuple reaches 26, 29, 30, 31 or 32 fps.
The maximum allowed tuple (8 layers × 4 harmonics) measures 312.222 ms p95, about 3.20 fps. All 96 full-grid repeat records report intact heap; hashes match across the three repeats for each tuple.

## Repeated and visual qualification

- Low-work 1×1 tuple: 120 seconds of live preview followed by 20 × 120-frame repeats. All 20 repeats pass 24 fps at p95 38.503–38.504 ms; frame hash is stable and heap integrity passes.
- Medium 2×1 tuple: 120 seconds live followed by 20 × 120-frame repeats. All 20 pass 18 fps at p95 49.147 ms; heap integrity passes.
- Maximum 8×4 tuple: 60 seconds live plus three 120-frame repeats and one LCD GRAM snapshot. Repeated p95 is 312.222–312.223 ms; no reset or heap-integrity failure.
- Live serial modulation was exercised without stopping or reflashing: hue, scale and speed changed while `active=1`; the frame tick advanced; `PFX SET layers 0` was rejected and the active tuple remained unchanged.
- Hue and scale each changed native RGB565 readbacks without measurable timing change. Quarter-turn phase variants exposed exact output symmetries for the product blend.

## Transfer, blend and memory findings

- Fastest tested schedule at 1×1: stream16/PIPE1 around 38.50 ms p95. Stream16/PIPE0 is around 40.56 ms; direct16/PIPE1 around 38.71 ms; stream8/PIPE1 around 38.56 ms; stream4/PIPE1 around 38.66 ms; legacy4/PIPE0 around 50.83 ms.
- Product interference and sign-gated blend are fastest at the minimum workload (about 38.50 ms). Average-sum is about 40.77 ms and absolute-difference about 40.12 ms.
- A 65,536-byte internal DMA allocation probe succeeded. Largest free internal block was 110,580 bytes. After the explicit probe, heap low-water mark was 160,776 bytes; subsequent receipts include that deliberate probe in `heap_min_free`.
- The legacy transfer path reduced steady free heap by 960 bytes on first use (235,276 bytes versus 236,236 before legacy) while largest block remained 110,580 bytes and heap integrity stayed valid.

## Reproducible evidence

52 completed sweep directories were aggregated into `configuration-results.csv`. Their per-run `README.md`, `summary.json`, `results.csv`, `samples.csv`, `receipt.json`, `events.jsonl` and `serial-rx.bin` remain beside each cohort.
The full matrix is also exported as `layer-detail-grid.csv`. From the repository root, run `python experiments/physical-envelope-001/tools/retro_param_report.py` to regenerate this report and both aggregate CSV files.

Important cohorts:

- [Default 3×2 baseline](physical-qualification-002-baseline/README.md)
- [Layer scaling](physical-qualification-003-layers/README.md)
- [Detail scaling](physical-qualification-004-detail/README.md)
- [Blend comparison](physical-qualification-005-blends/README.md)
- [Hue readbacks](physical-qualification-011-hue/README.md)
- [Speed and phase modulation](physical-qualification-012-speed/README.md), [phase offsets](physical-qualification-013-phase/README.md)
- [Spatial scale readbacks](physical-qualification-017-scale-visual/README.md)
- [120-second low-work soak](physical-qualification-016-lowwork-soak/README.md)
- [Maximum-load soak and LCD readback](physical-qualification-021-max-load-soak/README.md)
- [Full 32-point layers×detail grid](physical-qualification-022-full-grid/README.md)
- [120-second medium-load soak](physical-qualification-023-medium-soak/README.md)
- [Continued pipeline crossover, higher-load transports and layered blend sweeps](PHYSICAL-QUALIFICATION-002-PIPELINE-AND-BLENDS.md)
- [Live parameter mutation and bounds rejection](physical-qualification-019-live-control/receipt.json)
- [Internal DMA heap probe](physical-qualification-015-memory-probe/receipt.json)

## Recommendations

- For a dependable 24 fps live field, use one layer, one harmonic and product or sign-gated blending; tune phase, speed, hue and scale for visual richness without changing measured cost.
- For a richer 18 fps workload, two layers × one harmonic passed a 120-second preview and 20 repeated cohorts.
- Treat layers and detail as intentional compute-load controls. The generic PFX renderer is not a substitute for the specialized 24–32 fps scene kernels: even its minimum tuple does not reach 26 fps.
- Keep `stream16/PIPE1` as the default physical measurement transport for PFX; switching transport cannot recover the 26 fps target.

### Incomplete installation attempt

- `physical-qualification-001`: STOP: no expected response before timeout; raw serial bytes 0.
