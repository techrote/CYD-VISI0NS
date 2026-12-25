## Status: Draft/HOLD — recorded and paused for owner reboot

This preserves Stormglass worlds, exact arithmetic/worker/DMA/batching improvements, resident serial updates, comprehensive technique documentation, and reviewed PR28/30–36 imports:24 families/72 presets in a gated lane. Donor PRs and main remain unchanged by this independent qualification.

## Current installed image

Mission COM28/MAC b8:bb:11:82:b2:24; classic ESP32-D0WD-V3, CPU 240/LCD 40 MHz, native 320×240, noPSRAM. Clean source 244194ff7912dbb7edfe845def887e81677a584f, tree ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b, app SHA256 a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da. BIN986112/program985753/static42876 B; slot headroom586752 B. AppO3/depsO2; selected/running0x10000 VALID, first-frame PASS. All 209 firmware inputs and eight linked overrides audited; full native64/64 and target build pass. [Integration](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/experiments/voxel-worlds-003/evidence/pr-scenes-batch-integration001/README.md).

## Completed PR scene campaign

Historical source 7d baseline:144 cohorts/13824 samples/all 144 final native software image/state pairs PASS. FixedN1 preset averages10.812–21.740 FPS; ordinary accumulator averages3.764–12.469 FPS, with12262 measured dropped steps. Fixed and ordinary are distinct workloads. [Full report/atlases](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/report-baseline001/report-002/REPORT.md).

The installed source 244 image passes **32 ABBA cohorts / 3,072 measured frames** across eight baseline-selected representatives. Equal N4 complete-interval P50 falls **47.87–65.30%**. All modes retain the same 504-step native final image/state endpoint. This is a same-image fixed-work comparison; the new all 72 ordinary playback is deferred.

| Pack / representative | Batch off P50 ms | Batch on P50 ms | Reduction |
| --- | ---: | ---: | ---: |
| PR28 `atlas-biomes` P0 | 109.187 | 53.000 | 51.46% |
| PR30 `strata-skyworks` P0 | 101.144 | 50.123 | 50.44% |
| PR31 `volume-relics` P1 | 231.887 | 83.044 | 64.19% |
| PR32 `kinetic-life` P2 | 148.431 | 64.398 | 56.61% |
| PR33 `aether-ecology` P0 | 97.876 | 51.020 | 47.87% |
| PR34 `hydro-rivers` P1 | 200.314 | 81.012 | 59.56% |
| PR35 `nimbus-climes` P0 | 182.830 | 71.624 | 60.83% |
| PR36 `radiance-nebula` P2 | 265.129 | 92.001 | 65.30% |

Smoke adds2 cohorts/192 samples: total34/3264/all 34 final native pairs PASS. Every supplied context still advances simulation/particles/waves/occupancy/collision; only intermediate projection is skipped. No quality/resolution/clock reduction. [Matched results](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/PHYSICAL-RESULTS-001.md).

## Earlier independent findings retained

- Amber arithmetic plus worker:96 cohorts/9216 intervals across two studies; fixed arithmetic5.38–5.58% lower, same-alias worker15.46–16.69% lower; all96 finalpairs exact. Combined reference→worker ordinary18.37→23.08 FPS belongs to that earlier image. Cache-only regression remains.
- Original three-scene batching:72 cohorts/6912 presents; N4 complete medians 31.56/53.00/38.65% lower. DMA preparation:24 cohorts/2304 samples, 3.60–7.27% lower complete P50 on its own image.
- Admission:14 jobs/42 contexts/126 resource phases; active heap/largest 39648/14324 B, restored126996/86004 B. This did not display its prepared cache.
- Finite async display integration is host/controller/target qualified, gated off/unflashed. Lumen Marsh remains a native unregistered prototype.

[Technique guide/retrieval index](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/docs/voxel-techniques/README.md), [performance ledger](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/docs/PERFORMANCE.md), [current board](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/docs/CURRENT-STATE.md), [reboot checkpoint](https://github.com/techrote/CYD-VISI0NS/blob/lab/stormglass-v2ijk-001/experiments/voxel-worlds-003/evidence/reboot-checkpoint-2026-12-05-001/README.md).

## Evidence and hold

Raw UART, actual endpoint native pixels, source snapshots, strict typed replay, negative preparation attempts, exact binaries/source/ELF/map/compiler records and screenshot atlases are retained. The initial host status-schema and native dirty-flag mismatches were corrected without firmware changes; failures remain. Software endpoint hashes are not LCD GRAM, optical cadence or every-frame proof.

Keep Draft/HOLD for new all 72 ordinary batch-enabled timing, broader controls/routes, owner motion, physical touch, optical cadence and endurance. Do not multiply gains across images. COM28 is closed, the final AuroraFjords audition advances, and testing is paused at the owner request. Resident OTA needs no BOOT/RESET.
