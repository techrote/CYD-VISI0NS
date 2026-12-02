# PFX exact phase-index cache candidate 001

This candidate precomputes the native X/Y phase-index terms for every supported scale and keeps the reference renderer as the fallback. It changes no pixel math, palette, blend or RGB565 output. A compile-time flag selects the cached renderer only for the serial-controlled PFX scene.

The candidate requires 13,440 bytes of additional internal static RAM. PIO reported 54,376 bytes RAM for both cached profiles, versus 40,936 bytes for the baseline. Flash sizes and both image digests are in `build-manifest.json`.

Host O2/O3 equivalence checks passed in 129 full-frame cases: 128 layer/detail/blend combinations and one uint32 tick-wrap case. Five exhaustive scales are [64, 256, 512, 768, 1024]. The eight representative full-frame cases separately cover 4/8/16-row tiles, an offset tile, deterministic replay, motion, and palette diversity; those extra checks are not repeated for all 129. The independent review found signed-int overflow near INT32_MAX in both renderers, so the equivalence claim is limited to the checked cases.

Physical A/B qualification is recorded in `physical-ab-001/README.md`. Candidate 001 was slower at all three tested workloads while preserving pixels, so it is rejected as a performance optimization. The baseline O3 image was restored and passed a 20×120-frame 24 FPS recovery cohort; see the manifest for digests. The report validator checks board/profile identity, per-workload transport, raw UART and snapshot file hashes, frame hashes, heap integrity, and LCD GRAM snapshots.

To rebuild from the experiment root:

```powershell
pio run -e cyd-retro-pfx-cache-o2
pio run -e cyd-retro-pfx-cache-o3
python tools/package_pfx_phase_cache.py
```

The O3 application image is `firmware-o3.bin`. It was written only at `0x10000` after verifying COM28 MAC `b8:bb:11:82:b2:24`; the write hash was verified. Keep CPU at 240 MHz and display SPI write at 40 MHz. Candidate 001 is preserved for comparison; use the original baseline O3 image for current PFX work.
