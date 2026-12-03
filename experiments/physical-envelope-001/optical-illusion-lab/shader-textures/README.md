# Shader texture audition pack

Six native 320×240 RGB565 effects extend the illusion laboratory with layered,
shader-like color fields while keeping the pixel kernels integer-only and
allocation-free. They are split into three independent packs so each kernel can
be reused without adopting the audition firmware.

| Effect ID | Effect | Pack | Renderer |
|---:|---|---|---|
| 12 | Silk Flow | [flow](flow/README.md) | `cyd_shader_flow::renderRect` |
| 13 | Braided Currents | [flow](flow/README.md) | `cyd_shader_flow::renderRect` |
| 14 | Pool Caustics | [caustics](caustics/README.md) | `shader_caustics::renderRect` |
| 15 | Turbulent Marble | [caustics](caustics/README.md) | `shader_caustics::renderRect` |
| 16 | Liquid Crystal | [optics](optics/README.md) | `shader_textures::renderRows` |
| 17 | Thin-Film Moiré | [optics](optics/README.md) | `shader_textures::renderRows` |

Each pack keeps its own source, host oracle, preview and compiler evidence. The
audition adapter is in `../firmware/src/main.cpp`. Target compilation and host
pixel equality do not establish displayed FPS; these six scenes remain pending
physical timing, LCD inspection and sustained qualification.

The follow-up firmware adds runtime `SET,QUALITY,reference|smooth|fast`.
`smooth` applies exact full-sine lookups while preserving reference pixels at
each fixed phase. `fast` selects visibly different lower-work versions and
stays opt-in so the original look remains available. Every path renders
directly at native 320×240 resolution with no overlays.
