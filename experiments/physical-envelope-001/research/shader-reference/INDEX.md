# Shader reference cards

These small cards retain the visual model, units, and essential implementation
details needed to reproduce an effect elsewhere. Read one card without loading
the complete application shader or the lab's experimental history.

| Need | Card | Main implementation |
|---|---|---|
| CyberSand swirling oil: dark film, iridescent pools, slow deformation | [CyberSand oil](cybersand-oil.md) | `src/oil_flow.{h,cpp}`; `tools/oil_flow_preview.py` |
| Original sparse chromatic carrier effect praised by the owner | [Iridescent bands 001](iridescent-bands-001.md) | `src/oil_kernels.{h,cpp}` |
| Exact preserved source, binary and physical reference image | [Preserved specimen](../../IRIDESCENT-BANDS-001.md) | `evidence/oil-physical-image/` |
| Physical results and current installed firmware | [Oil experiment](../../OILSLICK-001.md) and current campaign/handover | Follow their image and receipt links |

[`cybersand-oil.parameters.json`](cybersand-oil.parameters.json) preserves the
numeric model and port presets for code generation in another environment.
`index.json` supplies machine-readable titles, tags, source identifiers and
destination paths. Useful retrieval terms: **CyberSand oil**, **swirl_field**,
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
