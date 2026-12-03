# PFX exact phase-index cache candidate retro-phase-index-cache-002

This build precomputes native X/Y phase-index terms for supported scales and keeps the reference renderer as fallback. It changes no intended pixel math, palette, blend or RGB565 output. A compile-time flag selects the cached path only for the serial-controlled PFX scene.

The cache requires 13,440 bytes of additional internal static RAM. Target RAM/flash usage and exact image/source digests are in `build-manifest.json`.

Host equivalence status: **PASS_O2_O3_UBSAN_BOUNDARY**. Exact O2/O3/sanitizer stdout logs and hashes are listed in `build-manifest.json`.

No physical A/B result is packaged for this candidate; treat its performance as unqualified.

No post-candidate baseline recovery cohort is packaged.

The report tool `tools/compare_pfx_cache_ab.py` validates board/profile identity, per-workload transport assignment, receipts, raw UART hashes, snapshot metadata and payload hashes, frame hashes, heap integrity, and LCD GRAM readbacks.

Build and package from the experiment root:

```powershell
pio run -e cyd-retro-pfx-cache-o2
pio run -e cyd-retro-pfx-cache-o3
python tools/package_pfx_phase_cache.py --candidate retro-phase-index-cache-002
python tools/archive_pfx_phase_cache_source.py --candidate retro-phase-index-cache-002
```

The O3 application image is `firmware-o3.bin`. Physical writes must use the guarded COM28 flasher and verify mission MAC `b8:bb:11:82:b2:24` before writing only application offset `0x10000`. Keep CPU at 240 MHz and LCD SPI write at 40 MHz. No overclocking is approved.
