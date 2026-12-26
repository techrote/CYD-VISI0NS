# VISI0NS · December 2026 release atlas

[Download firmware](https://github.com/techrote/CYD-VISI0NS/releases/tag/visions-2026.12.26) · [Historical FX atlas](../README.md) · [Frame hashes and seeds](frames.json)

| Lantern Gorge | Megalith Causeway | Stellar Estuary |
|---|---|---|
|![stormglass-v2l preset 0](frames/stormglass-v2l-0.png)|![atlas-voyager preset 1](frames/atlas-voyager-1.png)|![radiance-nebula preset 2](frames/radiance-nebula-2.png)|

| Browse by subject | Scene IDs | Presets |
|---|---:|---:|
| [Fields and simulations](fields-and-simulations.md) | 18 | 54 |
| [Landscapes](landscapes.md) | 11 | 33 |
| [Stormglass and Amber](stormglass-and-amber.md) | 13 | 39 |
| [Atlas and volumes](atlas-and-volumes.md) | 12 | 36 |
| [Radiance and sky](radiance-and-sky.md) | 12 | 36 |
| [Prism](prism.md) | 27 | 81 |
| **Total** | **93** | **279** |

Each 320×240 PNG comes from the [native evaluator](https://github.com/techrote/CYD-VISI0NS/tree/afdc20eba2ef742ce39508fdb7b8ca43ad206b1d) at frame 126, with the HUD hidden, centered controls and the default scene model. Some IDs compare algorithms that deliberately draw identical pictures. These are software renders. For measured hardware results see the [COM19 audit](https://techrote.github.io/cyd-evidence/com19.html#latency).

## Reproduce a view

Build the release source with CMake options `VISIONS_STORMGLASS_LMN_EXPERIMENT=ON` and `VISIONS_AMBER003_EXPERIMENT=ON`. Run `visions list` to inspect the registry. The preset is the column number starting at zero. P2 means palette 2.

```sh
visions render --scene radiance-nebula --preset 2 --palette 2 --frames 126 --compute 0 --out estuary.ppm
```

Compare decoded RGB bytes using the matching entry in the manifest. PNG encoding can change file hashes without changing pixels.
