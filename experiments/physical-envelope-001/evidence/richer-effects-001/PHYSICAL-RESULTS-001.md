# Richer-effects physical results

Measurements are native 320×240 RGB565 **frame-service intervals**, or isolated CPU kernel times where labelled. They do not measure optical LCD cadence.

Verified 4 completed captures, 131 measurements, and 15,270 raw timing samples. Incomplete and invalid captures are excluded from performance tables.

## Capture status and evidence hashes

| Capture | Status | Measurements | Raw samples | Serial SHA-256 |
| --- | --- | ---: | ---: | --- |
| [physical-pfx-1x2-001](physical-pfx-1x2-001/receipt.json) | VERIFIED | 9 | 1080 | `4d3bae631b628ab1dbae5e2a48ccd2648c94269450740ca32d876bb199d1cabc` |
| [physical-pfx-2x1-001](physical-pfx-2x1-001/receipt.json) | VERIFIED | 9 | 1080 | `b26da8e3deb2e7a03b47e9133827121634535414eea52fb499fdf6bbf53d75d4` |
| [physical-screen-001](physical-screen-001/receipt.json) | VERIFIED | 108 | 12960 | `b0978f709ebe33e856da4c06a4a4957b58bec58154e12b33dd42de54a889d926` |
| [physical-smokecheck-001](physical-smokecheck-001/receipt.json) | VERIFIED | 5 | 150 | `d208f4c7980c047f2620877392de05771a20673cde63abb91723ebe06c4096d0` |

## Configuration 0122789646b1 — service

Firmware SHA-256: `084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `1`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 30 fps.

Parameters: `{"blend": 3, "detail": 2, "hue": 128, "layers": 1, "phase": 0, "scale_q8": 512, "speed": 8}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| PFX | 1 | 3 / 360 | 41.353 | 41.360 | 360 | 0/3 / 0/3 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| pfx | pfx | PFX | 3 / 360 | 41.344–41.345 | 41.352 | 41.353 | 41.360 | 360 / 360 / 0 | 120 | 0/3 / 0/3 |

## Configuration 56db02ebfeb8 — service

Firmware SHA-256: `084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `0`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 30 fps.

Parameters: `{"blend": 3, "detail": 1, "hue": 128, "layers": 2, "phase": 0, "scale_q8": 512, "speed": 8}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| PFX | 1 | 3 / 360 | 48.165 | 48.197 | 360 | 0/3 / 0/3 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| pfx | pfx | PFX | 3 / 360 | 48.157 | 48.164 | 48.165 | 48.197 | 360 / 360 / 360 | 120 | 0/3 / 0/3 |

## Configuration 71b1ec3aba64 — service

Firmware SHA-256: `084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 30 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| New fields | 18 | 18 / 2,160 | 30.771–49.688 | 49.711 | 240 | 16/18 / 16/18 |
| New surfaces | 18 | 18 / 2,160 | 30.772–53.363 | 53.407 | 240 | 16/18 / 16/18 |
| Claude HQ30 | 24 | 24 / 2,880 | 30.770–45.059 | 45.156 | 840 | 17/24 / 17/24 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | silk-lagoon | New fields | 1 / 120 | 30.769 | 30.773 | 30.776 | 30.780 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 1 | iridescent-chevron | New fields | 1 / 120 | 30.769 | 30.776 | 30.777 | 30.777 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 2 | velvet-caustics | New fields | 1 / 120 | 31.105 | 31.129 | 31.134 | 31.136 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 3 | woven-titanium | New fields | 1 / 120 | 30.768 | 30.775 | 30.775 | 30.775 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 4 | prism-macrocells | New fields | 1 / 120 | 30.768 | 30.775 | 30.775 | 30.775 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 5 | lenticular-folds | New fields | 1 / 120 | 30.769 | 30.772 | 30.772 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 6 | contour-aurora | New fields | 1 / 120 | 30.769 | 30.771 | 30.771 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 7 | diamond-veins | New fields | 1 / 120 | 30.827 | 30.835 | 30.835 | 30.835 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 8 | liquid-tartan | New fields | 1 / 120 | 30.768 | 30.774 | 30.774 | 30.774 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 9 | aperture-spiral | New fields | 1 / 120 | 49.419 | 49.638 | 49.688 | 49.711 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 10 | concentric-membrane | New fields | 1 / 120 | 30.772 | 30.780 | 30.781 | 30.782 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 11 | phase-crystals | New fields | 1 / 120 | 30.769 | 30.772 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 12 | ribbon-garden | New fields | 1 / 120 | 30.792 | 30.805 | 30.807 | 30.808 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 13 | magnetic-weave | New fields | 1 / 120 | 30.768 | 30.774 | 30.775 | 30.775 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 14 | relief-chrome | New fields | 1 / 120 | 30.768 | 30.775 | 30.775 | 30.775 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 15 | opal-dunes | New fields | 1 / 120 | 31.288 | 31.301 | 31.302 | 31.306 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 16 | ember-brocade | New fields | 1 / 120 | 30.769 | 30.773 | 30.773 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 17 | chromatic-petals | New fields | 1 / 120 | 47.504 | 47.536 | 47.545 | 47.549 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 18 | liquid-glass | New surfaces | 1 / 120 | 30.771 | 30.777 | 30.777 | 30.777 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 19 | abyss-caustics | New surfaces | 1 / 120 | 30.777 | 30.783 | 30.783 | 30.783 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 20 | opal-silk | New surfaces | 1 / 120 | 31.170 | 31.183 | 31.188 | 31.188 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 21 | molten-chrome | New surfaces | 1 / 120 | 30.765 | 30.770 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 22 | petrol-marble | New surfaces | 1 / 120 | 31.182 | 31.188 | 31.189 | 31.189 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 23 | cobalt-eddies | New surfaces | 1 / 120 | 51.438 | 51.562 | 51.666 | 51.677 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 24 | aurora-volume | New surfaces | 1 / 120 | 30.765 | 30.768 | 30.772 | 30.777 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 25 | jade-cells | New surfaces | 1 / 120 | 30.824 | 30.828 | 30.832 | 30.832 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 26 | ember-continents | New surfaces | 1 / 120 | 30.772 | 30.775 | 30.777 | 30.777 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 27 | glacial-fracture | New surfaces | 1 / 120 | 30.828 | 30.835 | 30.836 | 30.836 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 28 | velvet-smoke | New surfaces | 1 / 120 | 30.763 | 30.771 | 30.772 | 30.775 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 29 | steam-organza | New surfaces | 1 / 120 | 30.823 | 30.830 | 30.831 | 30.831 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 30 | copper-braid | New surfaces | 1 / 120 | 30.764 | 30.771 | 30.772 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 31 | mercury-tide | New surfaces | 1 / 120 | 30.765 | 30.770 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 32 | pearl-shell | New surfaces | 1 / 120 | 53.104 | 53.315 | 53.363 | 53.407 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 33 | acid-pools | New surfaces | 1 / 120 | 30.764 | 30.771 | 30.773 | 30.775 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 34 | solar-convection | New surfaces | 1 / 120 | 30.764 | 30.772 | 30.772 | 30.775 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 35 | biolum-current | New surfaces | 1 / 120 | 30.780 | 30.787 | 30.788 | 30.788 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 36 | hq30-silk-plasma | Claude HQ30 | 1 / 120 | 30.766 | 30.774 | 30.777 | 30.777 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 37 | hq30-polar-tunnel | Claude HQ30 | 1 / 120 | 40.766 | 40.846 | 40.877 | 40.879 | 120 / 120 / 0 | 120 | 0/1 / 0/1 |
| 38 | hq30-zone-plate-duo | Claude HQ30 | 1 / 120 | 31.296 | 31.310 | 31.311 | 31.318 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 39 | hq30-starburst-sunset | Claude HQ30 | 1 / 120 | 41.869 | 41.952 | 42.013 | 42.081 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 40 | hq30-kaleido-bloom | Claude HQ30 | 1 / 120 | 42.840 | 42.897 | 42.907 | 42.927 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 41 | hq30-spiral-arms | Claude HQ30 | 1 / 120 | 41.341 | 41.381 | 41.387 | 41.387 | 120 / 120 / 0 | 120 | 0/1 / 0/1 |
| 42 | hq30-synthwave-grid | Claude HQ30 | 1 / 120 | 30.765 | 30.773 | 30.773 | 30.778 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 43 | hq30-copper-cascade | Claude HQ30 | 1 / 120 | 30.766 | 30.774 | 30.774 | 30.774 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 44 | hq30-roto-checker | Claude HQ30 | 1 / 120 | 31.187 | 31.194 | 31.195 | 31.195 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 45 | hq30-roto-plasma | Claude HQ30 | 1 / 120 | 30.765 | 30.769 | 30.771 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 46 | hq30-dot-matrix-wave | Claude HQ30 | 1 / 120 | 31.365 | 31.372 | 31.373 | 31.377 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 47 | hq30-parallax-stars | Claude HQ30 | 1 / 120 | 30.766 | 30.774 | 30.774 | 30.777 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 48 | hq30-caustic-light | Claude HQ30 | 1 / 120 | 30.764 | 30.771 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 49 | hq30-aurora-ribbons | Claude HQ30 | 1 / 120 | 30.764 | 30.772 | 30.773 | 30.774 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 50 | hq30-metaball-trio | Claude HQ30 | 1 / 120 | 31.082 | 31.089 | 31.093 | 31.094 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 51 | hq30-tri-grating | Claude HQ30 | 1 / 120 | 31.308 | 31.310 | 31.311 | 31.317 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 52 | hq30-ripple-pool | Claude HQ30 | 1 / 120 | 41.309 | 41.371 | 41.411 | 41.422 | 120 / 120 / 0 | 120 | 0/1 / 0/1 |
| 53 | hq30-vortex-swirl | Claude HQ30 | 1 / 120 | 43.986 | 44.833 | 45.059 | 45.156 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 54 | hq30-warp-flow | Claude HQ30 | 1 / 120 | 30.819 | 30.835 | 30.837 | 30.848 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 55 | hq30-lissajous-glow | Claude HQ30 | 1 / 120 | 30.764 | 30.772 | 30.775 | 30.776 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 56 | hq30-beat-rings | Claude HQ30 | 1 / 120 | 30.765 | 30.769 | 30.770 | 30.771 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 57 | hq30-noise-cosmos | Claude HQ30 | 1 / 120 | 30.822 | 30.830 | 30.830 | 30.831 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 58 | hq30-chevron-flow | Claude HQ30 | 1 / 120 | 30.765 | 30.768 | 30.771 | 30.771 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 59 | hq30-orbit-glints | Claude HQ30 | 1 / 120 | 44.800 | 44.835 | 44.860 | 44.878 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |

## Configuration 7b5bce7b2171 — service

Firmware SHA-256: `084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `0`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 30 fps.

Parameters: `{"blend": 3, "detail": 2, "hue": 128, "layers": 1, "phase": 0, "scale_q8": 512, "speed": 8}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| PFX | 1 | 3 / 360 | 47.521–47.522 | 47.542 | 360 | 0/3 / 0/3 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| pfx | pfx | PFX | 3 / 360 | 47.518 | 47.520 | 47.521–47.522 | 47.542 | 360 / 360 / 360 | 120 | 0/3 / 0/3 |

## Configuration 9071e092f533 — service

Firmware SHA-256: `084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `1`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 30 fps.

Parameters: `{"blend": 3, "detail": 1, "hue": 128, "layers": 2, "phase": 0, "scale_q8": 512, "speed": 8}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| PFX | 1 | 3 / 360 | 42.973–42.975 | 42.981 | 360 | 0/3 / 0/3 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| pfx | pfx | PFX | 3 / 360 | 42.968–42.970 | 42.972–42.974 | 42.973–42.975 | 42.981 | 360 / 360 / 360 | 120 | 0/3 / 0/3 |

## Configuration 93e45e2394e3 — service

Firmware SHA-256: `084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 16 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Claude HQ16 | 24 | 24 / 2,880 | 30.772–69.741 | 69.781 | 240 | 22/24 / 22/24 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 60 | hq16-planet-earth | Claude HQ16 | 1 / 120 | 43.616 | 43.647 | 43.650 | 43.650 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 61 | hq16-gas-giant | Claude HQ16 | 1 / 120 | 44.412 | 44.428 | 44.437 | 44.438 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 62 | hq16-metaball-lava | Claude HQ16 | 1 / 120 | 44.942 | 45.245 | 45.303 | 45.317 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 63 | hq16-brick-tunnel | Claude HQ16 | 1 / 120 | 51.818 | 52.059 | 52.117 | 52.139 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 64 | hq16-cloud-flight | Claude HQ16 | 1 / 120 | 63.643 | 63.846 | 63.885 | 63.890 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 65 | hq16-ink-marble | Claude HQ16 | 1 / 120 | 35.958 | 35.990 | 36.003 | 36.003 | 0 / 120 / 0 | 120 | 1/1 / 1/1 |
| 66 | hq16-julia-drift | Claude HQ16 | 1 / 120 | 37.752 | 39.279 | 39.288 | 39.288 | 0 / 120 / 0 | 120 | 1/1 / 1/1 |
| 67 | hq16-glass-orbs | Claude HQ16 | 1 / 120 | 38.857 | 39.331 | 39.391 | 39.396 | 0 / 120 / 0 | 120 | 1/1 / 1/1 |
| 68 | hq16-kaleido-texture | Claude HQ16 | 1 / 120 | 52.266 | 52.494 | 52.650 | 52.692 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 69 | hq16-chromatic-zones | Claude HQ16 | 1 / 120 | 30.764 | 30.772 | 30.775 | 30.776 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 70 | hq16-warp-starfield | Claude HQ16 | 1 / 120 | 47.806 | 47.822 | 47.829 | 47.835 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 71 | hq16-aurora-hq | Claude HQ16 | 1 / 120 | 35.396 | 35.408 | 35.412 | 35.456 | 0 / 120 / 0 | 120 | 1/1 / 1/1 |
| 72 | hq16-ocean-sunset | Claude HQ16 | 1 / 120 | 30.765 | 30.770 | 30.772 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 73 | hq16-synthwave-hq | Claude HQ16 | 1 / 120 | 30.860 | 30.867 | 30.868 | 30.886 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 74 | hq16-plasma-ball | Claude HQ16 | 1 / 120 | 44.556 | 44.593 | 44.606 | 44.622 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 75 | hq16-fire-noise | Claude HQ16 | 1 / 120 | 46.930 | 46.971 | 46.986 | 47.039 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 76 | hq16-caustics-rgb | Claude HQ16 | 1 / 120 | 32.174 | 32.182 | 32.182 | 32.223 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 77 | hq16-interference-rgb | Claude HQ16 | 1 / 120 | 30.764 | 30.771 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 78 | hq16-twist-tunnel | Claude HQ16 | 1 / 120 | 46.119 | 46.220 | 46.245 | 46.247 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 79 | hq16-voronoi-glass | Claude HQ16 | 1 / 120 | 69.649 | 69.727 | 69.741 | 69.781 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 80 | hq16-ripple-rain | Claude HQ16 | 1 / 120 | 39.833 | 43.676 | 44.380 | 44.449 | 0 / 120 / 31 | 120 | 1/1 / 1/1 |
| 81 | hq16-dna-helix | Claude HQ16 | 1 / 120 | 34.791 | 34.792 | 34.792 | 34.819 | 0 / 120 / 0 | 120 | 1/1 / 1/1 |
| 82 | hq16-nebula-hq | Claude HQ16 | 1 / 120 | 55.496 | 55.524 | 55.538 | 55.574 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 83 | hq16-hologram-rings | Claude HQ16 | 1 / 120 | 56.037 | 56.124 | 56.153 | 56.154 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |

## Configuration b5938fddb6bd — service

Firmware SHA-256: `084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 30 fps.

Parameters: `{"blend": 3, "detail": 1, "hue": 128, "layers": 2, "phase": 0, "scale_q8": 512, "speed": 8}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| PFX | 1 | 3 / 360 | 30.773–30.775 | 30.776 | 0 | 3/3 / 3/3 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| pfx | pfx | PFX | 3 / 360 | 30.764 | 30.772 | 30.773–30.775 | 30.776 | 0 / 0 / 0 | 0 | 3/3 / 3/3 |

## Configuration b998134a35c1 — service

Firmware SHA-256: `084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 32 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Claude HQ32 | 24 | 24 / 2,880 | 30.771–56.854 | 56.868 | 1320 | 13/24 / 13/24 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 84 | hq32-sunflower-spiral | Claude HQ32 | 1 / 120 | 43.840 | 43.875 | 43.884 | 43.884 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 85 | hq32-twin-plane | Claude HQ32 | 1 / 120 | 30.769 | 30.772 | 30.772 | 30.777 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 86 | hq32-lens-ripple-grid | Claude HQ32 | 1 / 120 | 43.513 | 43.603 | 43.616 | 43.618 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 87 | hq32-neon-hexagons | Claude HQ32 | 1 / 120 | 30.765 | 30.769 | 30.771 | 30.776 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 88 | hq32-tartan-weave | Claude HQ32 | 1 / 120 | 30.766 | 30.773 | 30.777 | 30.777 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 89 | hq32-bubble-rise | Claude HQ32 | 1 / 120 | 30.888 | 30.895 | 30.895 | 30.895 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 90 | hq32-neon-ring-tunnel | Claude HQ32 | 1 / 120 | 40.561 | 40.694 | 40.784 | 40.817 | 120 / 120 / 0 | 120 | 0/1 / 0/1 |
| 91 | hq32-star-pulse | Claude HQ32 | 1 / 120 | 41.616 | 41.641 | 41.650 | 41.650 | 120 / 120 / 0 | 120 | 0/1 / 0/1 |
| 92 | hq32-rainbow-wobble | Claude HQ32 | 1 / 120 | 31.100 | 31.128 | 31.129 | 31.130 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 93 | hq32-mandala | Claude HQ32 | 1 / 120 | 56.471 | 56.791 | 56.854 | 56.868 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 94 | hq32-lake-reflection | Claude HQ32 | 1 / 120 | 30.849 | 30.857 | 30.858 | 30.867 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 95 | hq32-checker-twister | Claude HQ32 | 1 / 120 | 30.765 | 30.769 | 30.772 | 30.779 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 96 | hq32-diamond-rings | Claude HQ32 | 1 / 120 | 30.835 | 30.836 | 30.836 | 30.840 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 97 | hq32-spark-grid | Claude HQ32 | 1 / 120 | 30.764 | 30.770 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 98 | hq32-desert-dunes | Claude HQ32 | 1 / 120 | 30.764 | 30.773 | 30.773 | 30.776 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 99 | hq32-wave-layers | Claude HQ32 | 1 / 120 | 36.892 | 36.905 | 36.907 | 36.920 | 120 / 120 / 0 | 120 | 0/1 / 0/1 |
| 100 | hq32-polar-checker | Claude HQ32 | 1 / 120 | 40.078 | 40.181 | 40.195 | 40.203 | 120 / 120 / 0 | 120 | 0/1 / 0/1 |
| 101 | hq32-smoke-wisps | Claude HQ32 | 1 / 120 | 30.763 | 30.771 | 30.775 | 30.776 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 102 | hq32-digital-rain | Claude HQ32 | 1 / 120 | 31.035 | 31.160 | 31.171 | 31.178 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 103 | hq32-mirror-tiles | Claude HQ32 | 1 / 120 | 30.771 | 30.776 | 30.779 | 30.793 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 104 | hq32-gravity-lens | Claude HQ32 | 1 / 120 | 48.999 | 49.016 | 49.020 | 49.029 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 105 | hq32-radar-sweep | Claude HQ32 | 1 / 120 | 41.495 | 41.519 | 41.529 | 41.535 | 120 / 120 / 0 | 120 | 0/1 / 0/1 |
| 106 | hq32-silk-ribbons | Claude HQ32 | 1 / 120 | 33.445 | 33.464 | 33.465 | 33.466 | 120 / 120 / 0 | 120 | 0/1 / 0/1 |
| 107 | hq32-swirl-stripes | Claude HQ32 | 1 / 120 | 40.381 | 40.418 | 40.430 | 40.433 | 120 / 120 / 0 | 120 | 0/1 / 0/1 |

## Configuration c581a92210e9 — service

Firmware SHA-256: `084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 30 measured frames following eight warmups, first requested tick 0; declared target 32 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Claude HQ32 | 1 | 1 / 30 | 43.870 | 43.870 | 30 | 0/1 / 0/1 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 84 | hq32-sunflower-spiral | Claude HQ32 | 1 / 30 | 43.837 | 43.866 | 43.870 | 43.870 | 30 / 30 / 30 | 30 | 0/1 / 0/1 |

## Configuration d96300705651 — service

Firmware SHA-256: `084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 30 fps.

Parameters: `{"blend": 3, "detail": 2, "hue": 128, "layers": 1, "phase": 0, "scale_q8": 512, "speed": 8}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| PFX | 1 | 3 / 360 | 30.772–30.773 | 30.777 | 0 | 3/3 / 3/3 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| pfx | pfx | PFX | 3 / 360 | 30.764 | 30.771–30.772 | 30.772–30.773 | 30.777 | 0 / 0 / 0 | 0 | 3/3 / 3/3 |

## Configuration e82fd3d7eb94 — service

Firmware SHA-256: `084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 30 measured frames following eight warmups, first requested tick 0; declared target 16 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Claude HQ16 | 1 | 1 / 30 | 43.626 | 43.626 | 0 | 1/1 / 1/1 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 60 | hq16-planet-earth | Claude HQ16 | 1 / 30 | 43.621 | 43.626 | 43.626 | 43.626 | 0 / 30 / 30 | 30 | 1/1 / 1/1 |

## Configuration eee16f7cd1c7 — service

Firmware SHA-256: `084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 30 measured frames following eight warmups, first requested tick 0; declared target 30 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| New fields | 1 | 1 / 30 | 30.781 | 30.781 | 0 | 1/1 / 1/1 |
| New surfaces | 1 | 1 / 30 | 30.783 | 30.783 | 0 | 1/1 / 1/1 |
| Claude HQ30 | 1 | 1 / 30 | 30.774 | 30.774 | 0 | 1/1 / 1/1 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | silk-lagoon | New fields | 1 / 30 | 30.769 | 30.773 | 30.781 | 30.781 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 18 | liquid-glass | New surfaces | 1 / 30 | 30.769 | 30.780 | 30.783 | 30.783 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 36 | hq30-silk-plasma | Claude HQ30 | 1 / 30 | 30.766 | 30.773 | 30.774 | 30.774 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |

## Interpretation and reproduction

Percentiles shown as ranges are the minimum and maximum per-run values; samples from different runs are not concatenated to manufacture a new percentile. Worst time is the maximum observed sample. Deadline counts are summed within the exact configuration, while consecutive misses are the longest observed within any one measured sequence. Different firmware, timing kinds, tuples, kernels, transport settings, run lengths, first ticks, and targets receive separate tables.

The reporter verifies retained firmware and serial SHA-256, matches timestamped event RX content to raw serial, reconstructs every timed transaction, recomputes nearest-rank statistics and deadline counters from raw samples, checks result/receipt/sample CSV agreement, and checks native GRAM/PNG hashes. Runtime image MD5 and mission MAC are checked against the receipt. A valid capture can contain a target miss; that remains valid negative evidence.

Hashes establish retained evidence consistency and reproducibility; software image hashes alone do not establish panel appearance or optical presentation rate. Readback images are LCD controller GRAM captures, not photographs. Owner visual acceptance is separate.

Regenerate offline:

```powershell
python experiments/physical-envelope-001/tools/richer_report.py
```

Machine-readable configurations, aggregates, hashes, and status are retained in `physical-results-summary.json`.
