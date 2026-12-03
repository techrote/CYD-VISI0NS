# Richer comparison candidate 002: exact SRAM polar table

Same 108-scene lineup as [candidate 001](../richer-effects-001/README.md), with
runtime FLASH/SRAM lookup selection. The new 36 remain IDs 0–35; Claude HQ30/HQ16/HQ32
remain 36–107. Native 320×240 RGB565 throughout; no image approximation.

**Status:** host exactness/forced-allocation-failure checks and target O2/O3
builds passed. O3 is installed on the mission CYD. The 108-scene screen and all
36 longer new-scene runs are complete. Each new scene ran 600 contiguous frames;
35 had zero 30 fps deadline misses, while `pearl-shell` measured 34.709 ms p95.
All 36 native LCD readbacks match their host references byte-for-byte, with raw
SNAP/receipt membership verified. Free heap remained 150,932 bytes across all
36 runs. This is frame-service evidence rather than optical panel timing.
See [the complete report](PHYSICAL-RESULTS-001.md),
[the physical atlas](physical-new600-snapshots-001/physical-atlas/README.md), and
[the outcomes investigation](../../RICHER-OUTCOMES-001.md).

O3 app: 587,056 B, SHA-256
`70493ac8d9136df384b106c5d18f1e4b1e821fb5176f3c8fd74b6483ddab9648`.
Static RAM: 49,424 B. A successful startup reserves an additional 76,800 B from
internal byte-capable SRAM and copies the original polar table exactly. The
block persists in both modes; FLASH mode does not reclaim it. Failed startup
allocation leaves FLASH active and rejects SRAM selection safely.

The first fixed-BSS experiment overflowed the classic ESP32 static DRAM linker
region by 1,640 B. That failed build is retained in checks. Startup heap storage
permits the allocator to use the internal regions available at runtime.

`RICH LUT 0` selects immutable flash lookup; `RICH LUT 1` selects the exact SRAM
copy. Every command drains pending DMA before selection. `RICH STATUS` reports
`polar_sram` and actual `polar_bytes`. No per-frame allocation occurs.

Native O2/O3/UBSan checks compare all 108 candidate 001 references exactly, 216 full frames
between modes, 76,800 point lookups, 76,800 row lookups, and 648 tile comparisons.
Matched physical FLASH/SRAM controls confirm improvements with exact frame
hashes; misses and the unresolved cross-image Mandala regression are retained.
Design notes:
[RICHER-POLAR-LUT-001](../../research/RICHER-POLAR-LUT-001.md).

Use the same `tools/richer_campaign.py` with this packaged firmware and explicit
`--lut 0` or `--lut 1` in separate fresh output directories. All baseline 001 raw
measurements, binaries, source archive, and source references remain preserved.
Reporter command: `python tools/richer_report.py --evidence evidence/richer-effects-002`.
