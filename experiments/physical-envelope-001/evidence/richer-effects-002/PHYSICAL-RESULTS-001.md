# Richer-effects physical results

Measurements are native 320×240 RGB565 **frame-service intervals**, or isolated CPU kernel times where labelled. They do not measure optical LCD cadence.

Verified 6 completed captures, 160 measurements, and 36,480 raw timing samples. Incomplete and invalid captures are excluded from performance tables.

## Capture status and evidence hashes

| Capture | Status | Measurements | Raw samples | Serial SHA-256 |
| --- | --- | ---: | ---: | --- |
| [physical-lut-flash-control-001](physical-lut-flash-control-001/receipt.json) | VERIFIED | 5 | 600 | `a5088466e395b788b87dcbf323652d30907bcc30d606fbd0f8311359a8afcec6` |
| [physical-lut-sram-smoke-001](physical-lut-sram-smoke-001/receipt.json) | VERIFIED | 5 | 600 | `0810b7fbdb56b5bf2e2c44f260d15e898f2a861564caa6927bfa3503d8bd8309` |
| [physical-mandala-flash-001](physical-mandala-flash-001/receipt.json) | VERIFIED | 3 | 360 | `4c6930e318da76aa1bee6e30174fc6930ed241b1896f73fd6cfe04a8586e16f3` |
| [physical-mandala-sram-001](physical-mandala-sram-001/receipt.json) | VERIFIED | 3 | 360 | `e194158984e5e78352effeacead7afe189638e5ba250fdfd764a8af32aac02f7` |
| [physical-new600-snapshots-001](physical-new600-snapshots-001/receipt.json) | VERIFIED | 36 | 21600 | `2d7436394f8321596382051716dc2ae24d92f0b17be1a769d6b8d256759c18b4` |
| [physical-screen-sram-001](physical-screen-sram-001/receipt.json) | VERIFIED | 108 | 12960 | `44928118b612d1c77f73c62643cbac34c9f0730526f27dec3cabb78acc409c55` |

## Configuration 0ae668da9dd0 — service

Firmware SHA-256: `70493ac8d9136df384b106c5d18f1e4b1e821fb5176f3c8fd74b6483ddab9648`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 600 measured frames following eight warmups, first requested tick 17; declared target 30 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "polar_bytes": "76800", "polar_sram": "1", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| New fields | 18 | 18 / 10,800 | 30.769–31.195 | 31.195 | 0 | 18/18 / 18/18 |
| New surfaces | 18 | 18 / 10,800 | 30.769–34.716 | 34.717 | 600 | 17/18 / 17/18 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | silk-lagoon | New fields | 1 / 600 | 30.765 | 30.770 | 30.770 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 1 | iridescent-chevron | New fields | 1 / 600 | 30.766 | 30.773 | 30.773 | 30.774 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 2 | velvet-caustics | New fields | 1 / 600 | 31.050 | 31.129 | 31.136 | 31.141 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 3 | woven-titanium | New fields | 1 / 600 | 30.764 | 30.771 | 30.772 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 4 | prism-macrocells | New fields | 1 / 600 | 30.765 | 30.771 | 30.771 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 5 | lenticular-folds | New fields | 1 / 600 | 30.765 | 30.768 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 6 | contour-aurora | New fields | 1 / 600 | 30.765 | 30.773 | 30.773 | 30.774 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 7 | diamond-veins | New fields | 1 / 600 | 30.780 | 30.787 | 30.788 | 30.788 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 8 | liquid-tartan | New fields | 1 / 600 | 30.780 | 30.787 | 30.788 | 30.789 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 9 | aperture-spiral | New fields | 1 / 600 | 30.763 | 30.770 | 30.771 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 10 | concentric-membrane | New fields | 1 / 600 | 30.769 | 30.774 | 30.774 | 30.776 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 11 | phase-crystals | New fields | 1 / 600 | 30.765 | 30.769 | 30.769 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 12 | ribbon-garden | New fields | 1 / 600 | 30.788 | 30.796 | 30.800 | 30.803 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 13 | magnetic-weave | New fields | 1 / 600 | 30.764 | 30.771 | 30.772 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 14 | relief-chrome | New fields | 1 / 600 | 30.764 | 30.771 | 30.772 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 15 | opal-dunes | New fields | 1 / 600 | 31.188 | 31.194 | 31.195 | 31.195 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 16 | ember-brocade | New fields | 1 / 600 | 30.764 | 30.772 | 30.773 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 17 | chromatic-petals | New fields | 1 / 600 | 30.763 | 30.765 | 30.770 | 30.771 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 18 | liquid-glass | New surfaces | 1 / 600 | 30.764 | 30.771 | 30.771 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 19 | abyss-caustics | New surfaces | 1 / 600 | 30.781 | 30.788 | 30.789 | 30.789 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 20 | opal-silk | New surfaces | 1 / 600 | 31.170 | 31.186 | 31.189 | 31.193 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 21 | molten-chrome | New surfaces | 1 / 600 | 30.769 | 30.779 | 30.779 | 30.779 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 22 | petrol-marble | New surfaces | 1 / 600 | 30.930 | 30.950 | 30.950 | 30.953 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 23 | cobalt-eddies | New surfaces | 1 / 600 | 31.743 | 31.744 | 31.745 | 31.749 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 24 | aurora-volume | New surfaces | 1 / 600 | 30.765 | 30.769 | 30.769 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 25 | jade-cells | New surfaces | 1 / 600 | 30.765 | 30.770 | 30.770 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 26 | ember-continents | New surfaces | 1 / 600 | 30.789 | 30.795 | 30.795 | 30.796 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 27 | glacial-fracture | New surfaces | 1 / 600 | 30.769 | 30.774 | 30.774 | 30.774 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 28 | velvet-smoke | New surfaces | 1 / 600 | 30.764 | 30.771 | 30.772 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 29 | steam-organza | New surfaces | 1 / 600 | 31.071 | 31.077 | 31.077 | 31.078 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 30 | copper-braid | New surfaces | 1 / 600 | 30.764 | 30.771 | 30.772 | 30.775 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 31 | mercury-tide | New surfaces | 1 / 600 | 30.765 | 30.770 | 30.771 | 30.771 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 32 | pearl-shell | New surfaces | 1 / 600 | 34.493 | 34.709 | 34.716 | 34.717 | 600 / 600 / 0 | 600 | 0/1 / 0/1 |
| 33 | acid-pools | New surfaces | 1 / 600 | 30.764 | 30.771 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 34 | solar-convection | New surfaces | 1 / 600 | 30.764 | 30.772 | 30.773 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 35 | biolum-current | New surfaces | 1 / 600 | 30.780 | 30.788 | 30.788 | 30.788 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |

## Configuration 794322eaca96 — service

Firmware SHA-256: `70493ac8d9136df384b106c5d18f1e4b1e821fb5176f3c8fd74b6483ddab9648`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 32 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "polar_bytes": "76800", "polar_sram": "1", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Claude HQ32 | 24 | 28 / 3,360 | 30.769–72.655 | 73.119 | 840 | 21/28 / 21/28 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 84 | hq32-sunflower-spiral | Claude HQ32 | 2 / 240 | 30.764 | 30.771–30.772 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 2/2 / 2/2 |
| 85 | hq32-twin-plane | Claude HQ32 | 1 / 120 | 30.769 | 30.772 | 30.772 | 30.777 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 86 | hq32-lens-ripple-grid | Claude HQ32 | 1 / 120 | 30.764 | 30.771 | 30.772 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 87 | hq32-neon-hexagons | Claude HQ32 | 1 / 120 | 30.765 | 30.769 | 30.769 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 88 | hq32-tartan-weave | Claude HQ32 | 1 / 120 | 30.797 | 30.804 | 30.809 | 30.809 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 89 | hq32-bubble-rise | Claude HQ32 | 1 / 120 | 30.844 | 30.852 | 30.852 | 30.853 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 90 | hq32-neon-ring-tunnel | Claude HQ32 | 1 / 120 | 30.780 | 30.781 | 30.783 | 30.784 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 91 | hq32-star-pulse | Claude HQ32 | 1 / 120 | 30.764 | 30.771 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 92 | hq32-rainbow-wobble | Claude HQ32 | 1 / 120 | 30.766 | 30.773 | 30.773 | 30.774 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 93 | hq32-mandala | Claude HQ32 | 4 / 480 | 69.445–69.580 | 71.279–72.468 | 71.399–72.655 | 73.119 | 480 / 480 / 480 | 120 | 0/4 / 0/4 |
| 94 | hq32-lake-reflection | Claude HQ32 | 1 / 120 | 30.865 | 30.872 | 30.873 | 30.876 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 95 | hq32-checker-twister | Claude HQ32 | 1 / 120 | 30.765 | 30.769 | 30.770 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 96 | hq32-diamond-rings | Claude HQ32 | 1 / 120 | 30.835 | 30.836 | 30.836 | 30.836 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 97 | hq32-spark-grid | Claude HQ32 | 1 / 120 | 30.765 | 30.770 | 30.771 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 98 | hq32-desert-dunes | Claude HQ32 | 1 / 120 | 30.789 | 30.794 | 30.795 | 30.795 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 99 | hq32-wave-layers | Claude HQ32 | 1 / 120 | 36.928 | 36.941 | 36.947 | 36.951 | 120 / 120 / 0 | 120 | 0/1 / 0/1 |
| 100 | hq32-polar-checker | Claude HQ32 | 1 / 120 | 30.772 | 30.779 | 30.781 | 30.781 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 101 | hq32-smoke-wisps | Claude HQ32 | 1 / 120 | 30.763 | 30.771 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 102 | hq32-digital-rain | Claude HQ32 | 1 / 120 | 31.048 | 31.176 | 31.184 | 31.189 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 103 | hq32-mirror-tiles | Claude HQ32 | 1 / 120 | 30.766 | 30.772 | 30.773 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 104 | hq32-gravity-lens | Claude HQ32 | 1 / 120 | 31.842 | 31.843 | 31.843 | 31.843 | 120 / 0 / 0 | 0 | 0/1 / 0/1 |
| 105 | hq32-radar-sweep | Claude HQ32 | 1 / 120 | 30.764 | 30.771 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 106 | hq32-silk-ribbons | Claude HQ32 | 1 / 120 | 33.469 | 33.488 | 33.489 | 33.489 | 120 / 120 / 0 | 120 | 0/1 / 0/1 |
| 107 | hq32-swirl-stripes | Claude HQ32 | 1 / 120 | 30.765 | 30.770 | 30.771 | 30.771 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |

## Configuration b549e978cdb2 — service

Firmware SHA-256: `70493ac8d9136df384b106c5d18f1e4b1e821fb5176f3c8fd74b6483ddab9648`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 16 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "polar_bytes": "76800", "polar_sram": "1", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Claude HQ16 | 24 | 24 / 2,880 | 30.772–69.738 | 69.739 | 240 | 22/24 / 22/24 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 60 | hq16-planet-earth | Claude HQ16 | 1 / 120 | 43.864 | 44.131 | 44.191 | 44.213 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 61 | hq16-gas-giant | Claude HQ16 | 1 / 120 | 44.413 | 44.423 | 44.431 | 44.445 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 62 | hq16-metaball-lava | Claude HQ16 | 1 / 120 | 44.700 | 44.957 | 44.995 | 45.004 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 63 | hq16-brick-tunnel | Claude HQ16 | 1 / 120 | 34.441 | 34.546 | 34.548 | 34.550 | 0 / 120 / 0 | 120 | 1/1 / 1/1 |
| 64 | hq16-cloud-flight | Claude HQ16 | 1 / 120 | 63.594 | 63.798 | 63.832 | 63.860 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 65 | hq16-ink-marble | Claude HQ16 | 1 / 120 | 35.931 | 35.961 | 35.975 | 35.975 | 0 / 120 / 0 | 120 | 1/1 / 1/1 |
| 66 | hq16-julia-drift | Claude HQ16 | 1 / 120 | 37.275 | 38.761 | 38.789 | 38.805 | 0 / 120 / 0 | 120 | 1/1 / 1/1 |
| 67 | hq16-glass-orbs | Claude HQ16 | 1 / 120 | 38.798 | 39.287 | 39.331 | 39.368 | 0 / 120 / 0 | 120 | 1/1 / 1/1 |
| 68 | hq16-kaleido-texture | Claude HQ16 | 1 / 120 | 31.214 | 31.221 | 31.222 | 31.222 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 69 | hq16-chromatic-zones | Claude HQ16 | 1 / 120 | 30.764 | 30.771 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 70 | hq16-warp-starfield | Claude HQ16 | 1 / 120 | 32.387 | 32.395 | 32.396 | 32.397 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 71 | hq16-aurora-hq | Claude HQ16 | 1 / 120 | 35.395 | 35.407 | 35.411 | 35.414 | 0 / 120 / 0 | 120 | 1/1 / 1/1 |
| 72 | hq16-ocean-sunset | Claude HQ16 | 1 / 120 | 30.781 | 30.788 | 30.788 | 30.789 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 73 | hq16-synthwave-hq | Claude HQ16 | 1 / 120 | 30.859 | 30.868 | 30.868 | 30.868 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 74 | hq16-plasma-ball | Claude HQ16 | 1 / 120 | 31.997 | 32.009 | 32.010 | 32.011 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 75 | hq16-fire-noise | Claude HQ16 | 1 / 120 | 46.859 | 46.906 | 46.907 | 46.918 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 76 | hq16-caustics-rgb | Claude HQ16 | 1 / 120 | 32.198 | 32.206 | 32.206 | 32.206 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 77 | hq16-interference-rgb | Claude HQ16 | 1 / 120 | 30.764 | 30.771 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 78 | hq16-twist-tunnel | Claude HQ16 | 1 / 120 | 30.779 | 30.783 | 30.785 | 30.786 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 79 | hq16-voronoi-glass | Claude HQ16 | 1 / 120 | 69.651 | 69.727 | 69.738 | 69.739 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 80 | hq16-ripple-rain | Claude HQ16 | 1 / 120 | 39.825 | 43.683 | 44.378 | 44.450 | 0 / 120 / 31 | 120 | 1/1 / 1/1 |
| 81 | hq16-dna-helix | Claude HQ16 | 1 / 120 | 34.790 | 34.792 | 34.794 | 34.795 | 0 / 120 / 0 | 120 | 1/1 / 1/1 |
| 82 | hq16-nebula-hq | Claude HQ16 | 1 / 120 | 55.615 | 55.645 | 55.655 | 55.656 | 0 / 120 / 120 | 120 | 1/1 / 1/1 |
| 83 | hq16-hologram-rings | Claude HQ16 | 1 / 120 | 39.593 | 39.602 | 39.603 | 39.604 | 0 / 120 / 0 | 120 | 1/1 / 1/1 |

## Configuration d63196ef901e — service

Firmware SHA-256: `70493ac8d9136df384b106c5d18f1e4b1e821fb5176f3c8fd74b6483ddab9648`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 32 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "polar_bytes": "76800", "polar_sram": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Claude HQ32 | 2 | 4 / 480 | 43.532–93.276 | 93.391 | 480 | 0/4 / 0/4 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 84 | hq32-sunflower-spiral | Claude HQ32 | 1 / 120 | 43.497 | 43.524 | 43.532 | 43.538 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 93 | hq32-mandala | Claude HQ32 | 3 / 360 | 90.790–90.812 | 92.957–93.016 | 93.234–93.276 | 93.391 | 360 / 360 / 360 | 120 | 0/3 / 0/3 |

## Configuration e8e5edb8e82b — service

Firmware SHA-256: `70493ac8d9136df384b106c5d18f1e4b1e821fb5176f3c8fd74b6483ddab9648`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 30 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "polar_bytes": "76800", "polar_sram": "0", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| New fields | 2 | 2 / 240 | 47.290–48.137 | 48.148 | 240 | 0/2 / 0/2 |
| New surfaces | 2 | 2 / 240 | 49.171–53.195 | 53.214 | 240 | 0/2 / 0/2 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 9 | aperture-spiral | New fields | 1 / 120 | 47.845 | 48.052 | 48.137 | 48.148 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 17 | chromatic-petals | New fields | 1 / 120 | 47.212 | 47.271 | 47.290 | 47.295 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 23 | cobalt-eddies | New surfaces | 1 / 120 | 49.116 | 49.158 | 49.171 | 49.180 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |
| 32 | pearl-shell | New surfaces | 1 / 120 | 52.858 | 53.141 | 53.195 | 53.214 | 120 / 120 / 120 | 120 | 0/1 / 0/1 |

## Configuration f80460b8e28b — service

Firmware SHA-256: `70493ac8d9136df384b106c5d18f1e4b1e821fb5176f3c8fd74b6483ddab9648`. Profile `O3`. Transport `{"pipe": 1, "rows": 16, "transfer": "stream"}`. Kernel `2`. Each run has 120 measured frames following eight warmups, first requested tick 0; declared target 30 fps.

Parameters: `{"amount": 128, "hue": 0, "phase": 0, "quality": 0, "scale_q8": 256, "speed": 2}`. Runtime renderer controls: `{"amount": "128", "hue": "0", "phase": "0", "polar_bytes": "76800", "polar_sram": "1", "quality": "0", "scale_q8": "256", "speed": "2"}`.

| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| New fields | 18 | 20 / 2,400 | 30.769–31.195 | 31.195 | 0 | 20/20 / 20/20 |
| New surfaces | 18 | 20 / 2,400 | 30.769–34.670 | 34.671 | 240 | 18/20 / 18/20 |
| Claude HQ30 | 24 | 24 / 2,880 | 30.771–32.265 | 32.266 | 0 | 24/24 / 24/24 |

| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |
| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | silk-lagoon | New fields | 1 / 120 | 30.765 | 30.770 | 30.772 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 1 | iridescent-chevron | New fields | 1 / 120 | 30.766 | 30.773 | 30.773 | 30.774 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 2 | velvet-caustics | New fields | 1 / 120 | 31.071 | 31.127 | 31.133 | 31.136 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 3 | woven-titanium | New fields | 1 / 120 | 30.764 | 30.771 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 4 | prism-macrocells | New fields | 1 / 120 | 30.765 | 30.771 | 30.771 | 30.771 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 5 | lenticular-folds | New fields | 1 / 120 | 30.765 | 30.768 | 30.769 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 6 | contour-aurora | New fields | 1 / 120 | 30.765 | 30.773 | 30.773 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 7 | diamond-veins | New fields | 1 / 120 | 30.780 | 30.787 | 30.788 | 30.788 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 8 | liquid-tartan | New fields | 1 / 120 | 30.780 | 30.787 | 30.788 | 30.788 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 9 | aperture-spiral | New fields | 2 / 240 | 30.763 | 30.770 | 30.771–30.772 | 30.772 | 0 / 0 / 0 | 0 | 2/2 / 2/2 |
| 10 | concentric-membrane | New fields | 1 / 120 | 30.768 | 30.774 | 30.775 | 30.776 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 11 | phase-crystals | New fields | 1 / 120 | 30.765 | 30.769 | 30.769 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 12 | ribbon-garden | New fields | 1 / 120 | 30.788 | 30.796 | 30.797 | 30.797 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 13 | magnetic-weave | New fields | 1 / 120 | 30.764 | 30.771 | 30.773 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 14 | relief-chrome | New fields | 1 / 120 | 30.764 | 30.771 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 15 | opal-dunes | New fields | 1 / 120 | 31.188 | 31.194 | 31.195 | 31.195 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 16 | ember-brocade | New fields | 1 / 120 | 30.764 | 30.772 | 30.773 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 17 | chromatic-petals | New fields | 2 / 240 | 30.763 | 30.764–30.765 | 30.771 | 30.771 | 0 / 0 / 0 | 0 | 2/2 / 2/2 |
| 18 | liquid-glass | New surfaces | 1 / 120 | 30.765 | 30.771 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 19 | abyss-caustics | New surfaces | 1 / 120 | 30.781 | 30.788 | 30.789 | 30.789 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 20 | opal-silk | New surfaces | 1 / 120 | 31.169 | 31.187 | 31.192 | 31.192 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 21 | molten-chrome | New surfaces | 1 / 120 | 30.769 | 30.779 | 30.779 | 30.779 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 22 | petrol-marble | New surfaces | 1 / 120 | 30.900 | 30.915 | 30.920 | 30.923 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 23 | cobalt-eddies | New surfaces | 2 / 240 | 31.743 | 31.744 | 31.745 | 31.749 | 0 / 0 / 0 | 0 | 2/2 / 2/2 |
| 24 | aurora-volume | New surfaces | 1 / 120 | 30.765 | 30.769 | 30.769 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 25 | jade-cells | New surfaces | 1 / 120 | 30.765 | 30.769 | 30.770 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 26 | ember-continents | New surfaces | 1 / 120 | 30.789 | 30.795 | 30.795 | 30.795 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 27 | glacial-fracture | New surfaces | 1 / 120 | 30.769 | 30.774 | 30.774 | 30.775 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 28 | velvet-smoke | New surfaces | 1 / 120 | 30.764 | 30.772 | 30.773 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 29 | steam-organza | New surfaces | 1 / 120 | 31.071 | 31.077 | 31.077 | 31.078 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 30 | copper-braid | New surfaces | 1 / 120 | 30.764 | 30.771 | 30.772 | 30.776 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 31 | mercury-tide | New surfaces | 1 / 120 | 30.765 | 30.770 | 30.770 | 30.771 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 32 | pearl-shell | New surfaces | 2 / 240 | 34.340–34.342 | 34.654 | 34.668–34.670 | 34.671 | 240 / 240 / 0 | 120 | 0/2 / 0/2 |
| 33 | acid-pools | New surfaces | 1 / 120 | 30.764 | 30.771 | 30.771 | 30.771 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 34 | solar-convection | New surfaces | 1 / 120 | 30.764 | 30.772 | 30.772 | 30.773 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 35 | biolum-current | New surfaces | 1 / 120 | 30.780 | 30.788 | 30.788 | 30.788 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 36 | hq30-silk-plasma | Claude HQ30 | 1 / 120 | 30.889 | 30.894 | 30.896 | 30.897 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 37 | hq30-polar-tunnel | Claude HQ30 | 1 / 120 | 30.769 | 30.774 | 30.774 | 30.774 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 38 | hq30-zone-plate-duo | Claude HQ30 | 1 / 120 | 31.191 | 31.199 | 31.206 | 31.206 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 39 | hq30-starburst-sunset | Claude HQ30 | 1 / 120 | 30.843 | 30.850 | 30.851 | 30.851 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 40 | hq30-kaleido-bloom | Claude HQ30 | 1 / 120 | 30.784 | 30.790 | 30.791 | 30.791 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 41 | hq30-spiral-arms | Claude HQ30 | 1 / 120 | 30.769 | 30.773 | 30.774 | 30.774 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 42 | hq30-synthwave-grid | Claude HQ30 | 1 / 120 | 30.769 | 30.771 | 30.771 | 30.775 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 43 | hq30-copper-cascade | Claude HQ30 | 1 / 120 | 30.770 | 30.773 | 30.778 | 30.778 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 44 | hq30-roto-checker | Claude HQ30 | 1 / 120 | 30.773 | 30.781 | 30.781 | 30.781 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 45 | hq30-roto-plasma | Claude HQ30 | 1 / 120 | 30.835 | 30.836 | 30.836 | 30.836 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 46 | hq30-dot-matrix-wave | Claude HQ30 | 1 / 120 | 31.376 | 31.384 | 31.385 | 31.388 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 47 | hq30-parallax-stars | Claude HQ30 | 1 / 120 | 30.770 | 30.773 | 30.777 | 30.777 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 48 | hq30-caustic-light | Claude HQ30 | 1 / 120 | 30.785 | 30.791 | 30.792 | 30.792 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 49 | hq30-aurora-ribbons | Claude HQ30 | 1 / 120 | 30.768 | 30.776 | 30.777 | 30.777 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 50 | hq30-metaball-trio | Claude HQ30 | 1 / 120 | 31.034 | 31.037 | 31.041 | 31.044 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 51 | hq30-tri-grating | Claude HQ30 | 1 / 120 | 31.194 | 31.199 | 31.203 | 31.203 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 52 | hq30-ripple-pool | Claude HQ30 | 1 / 120 | 30.879 | 30.900 | 30.907 | 30.908 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 53 | hq30-vortex-swirl | Claude HQ30 | 1 / 120 | 30.870 | 30.909 | 30.914 | 30.921 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 54 | hq30-warp-flow | Claude HQ30 | 1 / 120 | 30.838 | 30.851 | 30.854 | 30.856 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 55 | hq30-lissajous-glow | Claude HQ30 | 1 / 120 | 30.784 | 30.790 | 30.791 | 30.791 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 56 | hq30-beat-rings | Claude HQ30 | 1 / 120 | 30.769 | 30.772 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 57 | hq30-noise-cosmos | Claude HQ30 | 1 / 120 | 32.253 | 32.260 | 32.265 | 32.266 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 58 | hq30-chevron-flow | Claude HQ30 | 1 / 120 | 30.769 | 30.772 | 30.772 | 30.772 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |
| 59 | hq30-orbit-glints | Claude HQ30 | 1 / 120 | 30.768 | 30.775 | 30.775 | 30.776 | 0 / 0 / 0 | 0 | 1/1 / 1/1 |

## Interpretation and reproduction

Percentiles shown as ranges are the minimum and maximum per-run values; samples from different runs are not concatenated to manufacture a new percentile. Worst time is the maximum observed sample. Deadline counts are summed within the exact configuration, while consecutive misses are the longest observed within any one measured sequence. Different firmware, timing kinds, tuples, kernels, transport settings, run lengths, first ticks, and targets receive separate tables.

The reporter verifies retained firmware and serial SHA-256, matches timestamped event RX content to raw serial, reconstructs every timed transaction, recomputes nearest-rank statistics and deadline counters from raw samples, checks result/receipt/sample CSV agreement, and checks native GRAM/PNG hashes. Runtime image MD5 and mission MAC are checked against the receipt. A valid capture can contain a target miss; that remains valid negative evidence.

Hashes establish retained evidence consistency and reproducibility; software image hashes alone do not establish panel appearance or optical presentation rate. Readback images are LCD controller GRAM captures, not photographs. Owner visual acceptance is separate.

Regenerate offline:

```powershell
python experiments/physical-envelope-001/tools/richer_report.py
```

Machine-readable configurations, aggregates, hashes, and status are retained in `physical-results-summary.json`.
