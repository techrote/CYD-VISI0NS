# Delta-V CYD physical qualification 001

**Target:** mission CYD, verified MAC `b8:bb:11:82:b2:24`; classic ESP32-D0WD-V3 rev 3, two cores, 240 MHz, 4 MB flash, no PSRAM, ILI9341 at 320x240. LCD writes stayed at 40 MHz. All world output is native-resolution RGB565, with no scaling, HUD, test text, or cockpit compositing. No overclocking was used.

This report separates renderer computation from the DMA pipeline. `FLIGHTFRAMES` reports a completion interval including its 1 ms yield, so FPS below is a bounded command-path rate, not an uncapped render rate or optical panel measurement.

## Physical comparison

| Image | Source digest | World rate | Pipeline p50 | Raster p50 | DMA submit/wait p50 | Visual check |
|---|---|---:|---:|---:|---:|---|
| Initial world | `4cd36e916a5dacc98f863b7f7e74b2f2fd66f85e47c83dbff8f84f8ee4d29c12` | 4.65 FPS | 215.1 ms | 187.86 ms | ~27 ms | LCD GRAM matched the native reference |
| Scanline + row culling | `925a9778cf96fb843c390ce7e3cf45c47b4e5f04da57ab4ab75896bb635a6e77` | 6.53 FPS | 151.94 ms | 125.97 ms | 25.89 ms | 0 differing pixels |
| Packed 2-bit cache + facet row widths | `5a9d95890d2de7fb764f0a965391b4df70cf3d9f8db8597622db16c1796e426f` | 6.70 FPS | 148.09 ms | 121.76 ms | 26.23 ms | 0 differing pixels |
| Row-level encounter geometry, mode 3 / 8 rows | `23139a393e5d3498555f16c7faa27735b8e1162f4425a7a04ed86909ed391660` | 7.63 FPS | 130.10 ms | 103.85 ms | 26.16 ms | 0 differing pixels; 3 matching cohorts |
| Row-level encounter geometry, mode 3 / 4 rows | `23139a393e5d3498555f16c7faa27735b8e1162f4425a7a04ed86909ed391660` | 8.33 FPS | 118.82 ms | 104.42 ms | 14.24 ms | 0 differing pixels; 3 matching cohorts |

The packed-cache O3 image was installed after checking the mission MAC. Before replacing it, the previous running scanline image was read back from `0x10000`; its 547,680-byte readback matched SHA-256 `a4efe3e5ac49be7d07da2b825c7eea463d58509382cef5ffb7a23c117aae5b2f`. The installed image SHA-256 is `bd4ce0d148a970f61c0fc881acf7f4a8784f12e55df6560deef103a02adf24ab` (550,080 bytes); its runtime provenance reports source digest `5a9d...`, O3, 240 MHz, and the correct ESP32-D0WD-V3.

At a fixed mode 3 / 8-row setting, row-level encounter geometry adds 13.9% over candidate 001. Reducing tile rows from 8 to 4 raises the measured world rate another 9.2%, reaching 8.33 FPS. The best setup is mode 0 / 4 rows: it measured the same time and pixels as mode 3 / 4 rows while retaining 3,320 more free bytes, because mode 0 does not create the parked core-0 worker. The renderer is still compute-bound: raster uses 87.9% of the best-setting pipeline p50. The cockpit is transfer-limited at 30.30 FPS.

## Memory and integrity

The latest image passes `SELFTEST`, LCD readback, heap integrity, and internal/DMA-capable allocation probes. In mode 0 / 4 rows, free heap is 152,216 bytes and the largest block is 110,580 bytes before and after the cohort. Mode 3 / 4 rows had 148,896 bytes free, with the same largest block. All row-4 cohorts passed heap integrity. The 1,800.07-second DEMO ended without a reboot, and post-run `SELFTEST` and heap integrity passed.

## Reproduction and evidence

- Baseline: `evidence/deltav-scenes-qual-o3-001/`, screenshots under `evidence/deltav-scenes-qual-o3-001-screens/`, frames under `evidence/deltav-flight-frames-o3-001/`.
- Scanline candidate: `evidence/deltav-scenes-scanline-o3-qual-001/`, screenshots under `evidence/deltav-scenes-scanline-o3-001-screens/`, frames under `evidence/deltav-flight-frames-scanline-o3-001/`.
- Packed-cache candidate: `evidence/deltav-scenes-cache-o3-qual-001/`, screenshots and exact pixel comparison under `evidence/deltav-scenes-cache-o3-001-screens/`, frames and timing summary under `evidence/deltav-flight-frames-cache-o3-001/`.
- Row-geometry candidate: `evidence/deltav-scenes-rowgeo-o3-qual-001/`, screenshots and exact pixel comparison under `evidence/deltav-scenes-rowgeo-o3-001-screens/`, three raw cohorts under `evidence/deltav-flight-frames-rowgeo-o3-001/` through `-003/`, endurance under `evidence/deltav-endurance-rowgeo-o3-1800-001/`, and post-run checks under `evidence/deltav-poststress-rowgeo-o3-001/`.
- Tile/core sweep: `evidence/deltav-flight-frames-rowgeo-o3-rowsweep-summary.md`, with raw 4/8/16-row and mode-0/3 captures. Final configuration/self-test and the live demo receipt are in `evidence/deltav-final-rowgeo-o3-mode0-rows4-001/` and `evidence/deltav-live-mode0-rows4-final/`.
- Reproduce a frame report with `python tools/analyze_flightframes.py <capture-folder>`.
- `tools/verify_trench_ray_scanline.py` proves 351,540 full-row and crop ray cases equal the original integer-division result.

## Latest image and open gameplay work

Candidate 002 is the installed and physically qualified O3 image (SHA-256 `bfa652a98b3b51fbb3afe681c2df43248a529717584829dc1c9dc3e39a63c838`, 550,048 bytes). O2 and O3 host checks with ASan/UBSan and both ESP target builds pass at 123,152 bytes static RAM. Its exact pre-integration inputs are archived in `evidence/deltav-scenes-target-candidate-002/source-snapshot.zip` and the manifest records the archive hash. The display-only workload passed three repeated timing cohorts, a 4/8/16-row sweep and a 30-minute continuous demo. Touch calibration and play-feel assessment remain open. The board is left showing the world in its best measured mode-0 / 4-row configuration.
