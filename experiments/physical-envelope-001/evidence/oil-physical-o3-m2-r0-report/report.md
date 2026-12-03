# OILSLICK physical timing capture

Complete receipt, raw SHA-256, event log, identity, source/image provenance, oil grids and heap evidence validate.

- Firmware SHA-256: b2a452552b37367070d233aac6d08668613e153084e156ea3c1a99c13b7d8dae
- PROVENANCE,source_digest=37f5310c34dbdd1058d51bc478845dafadbc7354fb0c12f9412a642c9d18fdbb,sketch_md5=b9801e7c13d2928616eb90c94b7b4c95,build=Nov 30 2026 22:53:50
- MODE 2, ROWS 8, worker 0, pingpong

OFR spans generation through DMA drain. OFI measures completion intervals including the one-millisecond yield. Component spans can overlap; optical scanout is unmeasured.

Persistent masks are frozen at the first warmup frame: a static-overlay lower bound. Regenerated masks animate every frame.

| Policy | Layers | Samples | OFI mean us | Software FPS | OFI p95 us | OFI max us |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| persistent | 1 | 120 | 50991.5 | 19.611 | 51004 | 51011 |
| persistent | 2 | 120 | 57000.9 | 17.544 | 57014 | 57403 |
| persistent | 4 | 120 | 69998.9 | 14.286 | 70008 | 70409 |
| regenerated | 1 | 120 | 78003.8 | 12.820 | 78021 | 78449 |
| regenerated | 2 | 120 | 100989.5 | 9.902 | 101020 | 101035 |
| regenerated | 4 | 120 | 145990.5 | 6.850 | 146032 | 146050 |

All scope percentiles/extrema are in summary.csv and summary.json; exact hash and heap records are in evidence.json.
