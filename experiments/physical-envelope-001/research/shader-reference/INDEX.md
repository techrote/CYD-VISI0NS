# Shader reference cards

These small cards retain the visual model, units, and essential implementation
details needed to reproduce an effect elsewhere. Read one card without loading
the complete application shader or the lab's experimental history.

| Need | Card | Main implementation |
|---|---|---|
| Fire tongues and molten basalt plates | [CyberSand Fire and Lava](cybersand-fire-lava.md) | `src/material_thermal.{h,cpp}` |
| Billowing smoke and pale steam curls | [CyberSand Smoke and Steam](cybersand-smoke-steam.md) | `src/material_vapour.{h,cpp}` |
| Toxic acid, blue water, and liquid mercury | [CyberSand liquids](cybersand-acid-water-mercury.md) | `src/material_fluids.{h,cpp}` |
| Animated insulated wire bundle | [Cable and charged-wire study](cybersand-wires.md) | `src/material_wires.{h,cpp}` |
| Neon, LED, sparks, circuitry, rockets, pipes, and chainlink | [Electric and industrial finishes](cybersand-electric-industrial.md) | `src/material_signal.{h,cpp}` |
| Foam, powder, ice, wet stone, rust, plant, fungus, and mite | [Organic and surface finishes](cybersand-organic-surface.md) | `src/material_nature.{h,cpp}` |
| Warped caustic filaments and liquid interference | [Live caustics texture](caustics-live-texture-001.md) | `src/material_caustics.{h,cpp}` |
| Prismatic carrier and Boolean Moire planes | [Prismatic Moire live texture](prismatic-moire-live-texture-001.md) | `src/material_prismatic.{h,cpp}` |
| 26-scene portable RGB565 gallery | [Materials experiment](../../MATERIALS-001.md) | `src/material_dispatch.{h,cpp}`; `tools/material_gallery.cpp` |
| CyberSand swirling oil: dark film, iridescent pools, slow deformation | [CyberSand oil](cybersand-oil.md) | `src/oil_flow.{h,cpp}`; `tools/oil_flow_preview.py` |
| Original sparse chromatic carrier effect praised by the owner | [Iridescent bands 001](iridescent-bands-001.md) | `src/oil_kernels.{h,cpp}` |
| Exact preserved source, binary and physical reference image | [Preserved specimen](../../IRIDESCENT-BANDS-001.md) | `evidence/oil-physical-image/` |
| Physical results and current installed firmware | [Oil experiment](../../OILSLICK-001.md) and current campaign/handover | Follow their image and receipt links |

[`cybersand-oil.parameters.json`](cybersand-oil.parameters.json) preserves the
oil model; [`cybersand-materials.parameters.json`](cybersand-materials.parameters.json)
contains scene IDs, field grids, tick conventions, state bytes and frame hashes
for all 26 independent material effects. `index.json` supplies machine-readable titles, tags,
source identifiers and destination paths. Useful retrieval terms: **CyberSand
Fire, Smoke, Steam, Acid, Water, Mercury, Lava, Wires, Neon, LED, Spark,
Charged Metal, Circuitry, Rocket, Pipe, Chainlink, Foam, Powder, Ice, Wet Stone,
Rust, Plant, Fungus, Mite, Caustics, Prismatic Moire**, **swirl_field**,
**domain warp**, **thin-film contours**, **IRIDESCENT-BANDS-001**, **semantic
bitplanes**. These identify two distinct visual models.

For a port, preserve the phase relationship between the fields and colour map
first. Change scale, sample density, precision and speed separately. Retain a
source reference and identify approximations with the target artifact. Exact
target hashes establish implementation consistency; they do not establish
source-shader or perceptual equivalence.

These are owner-directed reference/adaptation notes. CyberSand's original
source snapshot has no selected public license and its donor tree was read
only. These notes do not add a redistribution license to the donor work.
