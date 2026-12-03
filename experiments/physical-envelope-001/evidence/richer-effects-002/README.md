# Richer comparison candidate 002: exact SRAM polar table

Same108-scene lineup as[candidate001](../richer-effects-001/README.md), with
runtime FLASH/SRAM lookup selection. New36 remain IDs0–35; Claude HQ30/HQ16/HQ32
remain36–107. Native320×240RGB565 throughout; no image approximation.

**Status:** host exactness/forced-allocation-failure checks and target O2/O3
builds passed. Physical SRAM/FLASH qualification pending guarded installation.

O3 app:587,056B, SHA-256
`70493ac8d9136df384b106c5d18f1e4b1e821fb5176f3c8fd74b6483ddab9648`.
Static RAM49,424B. A successful startup reserves an additional76,800B from
internal byte-capable SRAM and copies the original polar table exactly. The
block persists in both modes; FLASH mode does not reclaim it. Failed startup
allocation leaves FLASH active and rejects SRAM selection safely.

The first fixed-BSS experiment overflowed the classic ESP32 static DRAM linker
region by1,640B. That failed build is retained in checks. Startup heap storage
permits the allocator to use the internal regions available at runtime.

`RICH LUT 0` selects immutable flash lookup;`RICH LUT 1` selects the exact SRAM
copy. Every command drains pending DMA before selection. `RICH STATUS` reports
`polar_sram` and actual`polar_bytes`. No per-frame allocation occurs.

Native O2/O3/UBSan compare all108candidate001references exactly,216fullframes
between modes,76,800point lookups,76,800row lookups and648tile comparisons.
The candidate's own physical results must establish whether the SRAM placement
improves throughput. Design notes:
[RICHER-POLAR-LUT-001](../../research/RICHER-POLAR-LUT-001.md).

Use the same`tools/richer_campaign.py`with this packaged firmware and explicit
`--lut 0`or`--lut 1`in separate fresh output directories. All baseline001raw
measurements, binaries,sourcearchive,and source references remain preserved.
Reporter command: `python tools/richer_report.py --evidence evidence/richer-effects-002`.
