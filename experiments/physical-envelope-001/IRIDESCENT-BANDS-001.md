# IRIDESCENT-BANDS-001 — preserved OILSLICK-001 appearance

Owner observation during the physical COM28 run on 2026-11-30:

> Wow although it doesn't look like oil it looks amazing and a copy should be preserved in this visual state.

This checkpoint preserves the current appearance generator and four ordered
semantic planes. It is a retained visual specimen in its own right. Future
viscous-oil experiments should be separate versions and retain this checkpoint.

## Exact retained implementation

- Upstream: PR #11 at `3079136664aaa84b2d5f665c975796fd4e1c0bc6`.
- Reviewed physical source: commit `c2d9183c42845cb127788174a73964df46a0aaf3`
  on `lab/oilslick-physical-001`.
- Source digest: `37f5310c34dbdd1058d51bc478845dafadbc7354fb0c12f9412a642c9d18fdbb`.
- Installed O3 application: 460,320 bytes, SHA-256
  `b2a452552b37367070d233aac6d08668613e153084e156ea3c1a99c13b7d8dae`;
  runtime MD5 `b9801e7c13d2928616eb90c94b7b4c95`.
- Source archive, exact binary, build/debug package and per-file hashes:
  [`evidence/oil-physical-image/`](evidence/oil-physical-image/).
- Preserved controls: `MODE 2`, `ROWS 8`, `DEMO oil`; 320×240, four packed
  semantic planes, regenerated every displayed frame, 240 MHz CPU, 40 MHz LCD
  SPI. The oil path runs on the foreground core, independent of the MODE 3
  worker used by the separate compositor experiments.
- Operators in order: cyan/green/blue lift, channel remap, XOR `0x8010`, then
  3/4 attenuation. The procedural base and plane formulas remain exactly those
  of the original specimen; qualification changes fix submission, bounds and
  evidence, rather than redesigning its appearance.

## Retained reference frame

`SNAP oil 17` was read from the physical LCD controller GRAM. All 76,800
RGB565 pixels equal the native reference. Raw RGB565 SHA-256:
`aec68470560b968be5b65f9aa31a17bd35ed746f399d1b633e722758f86c10c0`.
The [comparison receipt](evidence/oil-snapshot-comparison.json) binds it to the
installed image and source digest.

![Physical controller-GRAM snapshot at frame 17](evidence/oil-physical-o3-shot17/oil.png)

This is controller-memory evidence. The owner's live-panel assessment above
establishes the visual preference; it also explicitly records that the effect
does not yet read as oil. It does not establish optical scanout timing.
