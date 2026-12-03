# Richer effects candidate 004

Candidate 004 keeps the 108-scene source lineup and adds six original Claude
pack derivatives (IDs 108–113) plus invisible native touch navigation. It
includes the Aperture Spiral and Pearl Shell source changes developed for
candidate 003. The display remains native 320×240 RGB565 with no text overlays,
scaling, networking or audio.

## Candidate content

| ID | Name | Design target | Derivative |
|---:|---|---:|---|
| 108 | `aurora-throne` | 30 fps | Three braided aurora curtains |
| 109 | `ecliptic-crown` | 30 fps | Large ten-petal jewel with a moving halo |
| 110 | `ringed-world` | 16 fps | HQ16 planet with moving rings and moon |
| 111 | `supercell-strike` | 16 fps | HQ16 storm eye and branching lightning |
| 112 | `lensing-crown` | 32 fps | Dark capture disk, photon ring and jets |
| 113 | `silkstorm-vortex` | 32 fps | Counter-winding spectral ribbons |

Use `RICH GROUP derivatives` to cycle those six, or tap the left/right screen
thirds to move one effect backward/forward. Holding the middle third for
650 ms toggles automatic playback. No control marks are drawn on the display.
See [touch behavior](../../research/RICHER-TOUCH-001.md) and the three linked
derivative notes.

The six derivative previews below are native 320×240 host renders at tick 17.
Individual RGB565 frames and the full 114-scene host reference atlas are kept
under `lineup-host/`.

![Six dramatic Claude-derived effects](derivative-previews/atlas-6-derivatives-tick17.png)

## Builds and provenance

| Profile | Firmware bytes | SHA-256 | Program flash | Static RAM |
|---|---:|---|---:|---:|
| O2 | 588,992 | `dc0618d9aed907b55222dccec90e447a630a6c65f4644a9dcae580c263282c11` | 588,621 B | 53,576 B |
| O3 | 601,472 | `5925309058dff7abb1dda5fc644e9803363117658bcb81f647667b0acb3e5294` | 601,105 B | 53,576 B |

Builds use the isolated `cyd-richer-o2/o3` PlatformIO environments, ESP32
240 MHz and the existing 40 MHz LCD write setting. The 4 MB board's application
partition is 3,145,728 bytes; O3 uses about 19.1% of that partition. The exact
source digest, archive, image MD5s and build logs are in `build-manifest.json`,
`source-inputs.zip` and `checks/`.

## Host and target qualification

Both integrated target builds succeeded. The HQ30 agent's native pixel checker
passed eight animation ticks, full-frame and 4/8/16-row/offset tile equality,
invalid-tile guards and motion. An integrated native Clang run rendered all114
scenes and checked dispatch/name round-trips, targets, preserved HQ output,
4/8/16-row tile splits and motion at ticks17/120. It reports 228 dispatch
comparisons, 684 full-width tile comparisons and 42 animation checks; raw host
references are in `lineup-host/` and the rendered contact sheet is
`lineup-host/atlas-114-host.png`. This checks gallery integration and tile
behavior; it is not an independent mathematical oracle for the new formulas.
The standalone HQ16 checker remains available as an additional source-level
check.

The O3 image was installed on the mission CYD at COM28 after verifying MAC
`b8:bb:11:82:b2:24`. The retained flash log records an application-only write
at `0x10000`; image SHA-256 is
`5925309058dff7abb1dda5fc644e9803363117658bcb81f647667b0acb3e5294`.

### Physical derivative qualification

Each derivative ran three 600-frame cohorts (1,800 samples per scene) at its
inherited design target. The results are frame-service intervals with the
qualified 16-row pipelined stream transport; they do not claim optical panel
cadence. Only `ringed-world` met its inherited target in all three repeats.

| ID | Scene | Target | p95 range | p99 range | Approx. service rate | Target passes |
|---:|---|---:|---:|---:|---:|---:|
| 108 | `aurora-throne` | 30 fps | 46.216 ms | 46.222–46.223 ms | 21.6 fps | 0/3 |
| 109 | `ecliptic-crown` | 30 fps | 75.324–75.325 ms | 75.326 ms | 13.3 fps | 0/3 |
| 110 | `ringed-world` | 16 fps | 62.272–62.278 ms | 62.297–62.304 ms | 16.1 fps | 3/3 |
| 111 | `supercell-strike` | 16 fps | 85.044–85.046 ms | 85.154–85.159 ms | 11.8 fps | 0/3 |
| 112 | `lensing-crown` | 32 fps | 76.470–86.284 ms | 76.895–86.889 ms | 11.6–13.1 fps | 0/3 |
| 113 | `silkstorm-vortex` | 32 fps | 42.751 ms | 42.752–42.754 ms | 23.4 fps | 0/3 |

Heap remained stable across all measurements: 145,776 bytes free,
110,580-byte largest block, integrity check passed. Each scene produced the
same frame hash in every repeat. `lensing-crown` varied materially between
repeats despite matching frame hash and heap, so its runtime needs profiling.
Touch polling was enabled in this image, but the campaign did not compare
against touch disabled; its isolated CPU cost is unknown.

The native-resolution LCD GRAM captures for all six scenes match their tick-17
host RGB565 references byte for byte. They are controller readbacks, not
photographs. The contact sheet and per-frame hashes are in
[`physical-derivatives-600-001`](physical-derivatives-600-001/physical-atlas/README.md);
raw serial, per-frame samples, events and campaign receipt are retained beside
it. Full recomputed statistics and evidence hashes are in
[`PHYSICAL-RESULTS-001.md`](PHYSICAL-RESULTS-001.md).

The image is running in the gallery. Touch-zone accuracy and gesture behavior
still need an owner-operated check; no touchscreen events were logged by this
firmware. The inherited FPS values remain design targets, not claims for the
five scenes which missed their target.
