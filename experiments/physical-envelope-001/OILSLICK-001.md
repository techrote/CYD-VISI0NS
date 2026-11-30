# OILSLICK-001 — semantic-bitplane iridescence

Draft/HOLD experiment stacked on PHYSICAL-ENVELOPE-001. Oil uses the isolated
`cyd-oil-o2/o3` environments. Previous laboratory qualification remains bound
to its preserved source/image receipts; newly built images have their own
provenance.

## Physical continuation

The original effect has been corrected, installed on COM28 and exercised with
independent target checks, a complete timing matrix, live motion and an LCD
GRAM snapshot equal to the native reference. The owner praised its appearance
and requested that it be preserved. It is now
[IRIDESCENT-BANDS-001](IRIDESCENT-BANDS-001.md), with its exact source and binary
retained separately.

The subsequent CyberSand-style redesign is a separate direct scalar-field
renderer in `src/oil_flow.{h,cpp}`, exposed as `DEMO oil2`, `oil3`, and `oil4`.
The owner positively assessed all three live presets. See
[current qualification](OIL-FLOW-QUALIFICATION.md) for the exact image,
measurement scopes and physical evidence, and the
[shader reference cards](research/shader-reference/INDEX.md) for portable
equations and reimplementation notes. PR #11 remains Draft/HOLD; these fixes
and the redesign are isolated on `lab/oilslick-physical-001`.

## Rendering contract
A fixed 320×240 dark RGB565 substrate is transformed by 1, 2 or 4 packed LSB-first semantic planes (9,600 bytes each). Plane count currently changes the active ordered operation set:

| layer | operation |
|---|---|
| 0 | bounded cyan/green/blue lift |
| 1 | B/R/G channel remap |
| 2 | XOR RGB565 with `0x8010` |
| 3 | 3/4 per-channel attenuation |

This is a perceptual approximation, not a physically correct thin-film solver and not a claim of CyberSand shader equivalence.

## Commands
- `OILCHECK`: independent per-pixel operator oracle plus full-frame/tiled equality.
- `OILFRAMES`: 1/2/4 planes, regenerated and persistent-mask policies, 3 repetitions × 40 raw samples; emits base, mask, apply, submit/wait and total spans plus hashes.
- `OILSTRESS [seconds]`: animated four-plane output with heap/free/largest/min-free integrity evidence.
- `DEMO oil`: live four-plane animation.
- `SNAP oil [frame]`: ILI9341 GRAM readback through the existing snapshot path.

Persistent masks intentionally measure a frozen-mask lower bound while the substrate evolves; they are not equivalent to the fully animated effect.

## Host qualification
`tools/oil_check.cpp` independently reconstructs the four operators, checks full-frame == 8-row tiled output, zero-plane no-op and deterministic hashes. With `--preview evidence/preview-oil` it emits 1/2/4-plane PPM and RGB565LE native references.

`tools/test_oil_validation.py` gates malformed/failed evidence. `tools/oil_report.py` summarizes complete raw timing captures. Screenshot tooling includes `oil`, and `compare_screenshots.py` compares GRAM RGB565 against `evidence/preview-oil-4.rgb565le`.

## Qualification boundary
CI builds isolated O2/O3 oil firmware and runs the native oracle/parser tests. Physical FPS, optical appearance, motion quality and owner acceptance remain HOLD until captured on the target CYD. GRAM equality is controller-memory evidence, not camera/scanout evidence.

Current motion is deliberately simple phase evolution; it must not be described as fluid advection. Future work should measure per-plane occupancy, overlap and inter-frame churn before introducing more deforming flow fields.


Review-closeout invariant: `SNAP oil` must dispatch to `renderOilFrame`, `DEMO oil` must allocate/render before acknowledgement, and STOP must release oil planes. These control-flow conditions are part of OILSLICK acceptance, not merely documentation.
