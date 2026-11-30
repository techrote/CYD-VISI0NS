# CYD-VISI0NS development programme

## Design philosophy

The original ESP32 CYD is the primary target and its constraints are deliberate. Seek maximum visually useful computation per cycle, byte and transmitted pixel. Develop independent specimen implementations and competing pipelines before converging on common abstractions. Prefer compelling visual results over infrastructure for its own sake.

## Missions

| Mission | Scope | Dependencies |
|---|---|---|
| VISIONS-FOUNDATION-001 | Standalone CYD firmware, touch shell, native preview, benchmark harness, donor reference scenes | None |
| VISIONS-KERNELS-001 | Portable math, raster, stencil, LUT and DSP-derived kernels; matched optimisation comparisons | Foundation contract |
| VISIONS-DISPLAY-001 | RGB565 strips, DMA overlap, scanline/tile paths, display capability and clock envelope | Foundation contract |
| VISIONS-POPULATION-001 | Independent procedural-field, particle, geometry, feedback and spatial specimens | Foundation contract |
| VISIONS-MORPHOGENESIS-001 | Cellular automata, reaction-diffusion, excitable media, evolving fields | Foundation contract |
| VISIONS-COMPOSITOR-001 | Native blending, feedback, indexed surfaces, sparse layers and multiresolution fields | Foundation; kernel/display evidence |
| VISIONS-INSTRUMENT-001 | Interactive visual synthesis, touch parameters, palettes, modulation and scene performance | Foundation; selected specimens |
| VISIONS-HYBRID-001 | External S3/RP2350/PC compute services for intelligent CYD visual terminals; measured end-to-end comparison | Standalone baseline and explicit owner go-ahead |

## Competing architectures

- Direct procedural RGB565 row generation; ping-pong DMA strips and producer/consumer scheduling.
- Indexed intensity and palette surfaces; direct expansion once per final output.
- Native packed discrete-state cellular fields (1/2/4 bits) and specialised expanders.
- RGB565 feedback buffers with bounded memory and explicit quantisation.
- Multiresolution grids, separable interpolation, sparse tiles and dirty rectangles.
- Geometry-only line/span pipelines; software 3D and voxel terrain.
- Competing multicore partition strategies and deterministic tile admission.

Do not assume reduced colour depth decreases SPI wire traffic. Keep native RGB565 as a reference. Measure packed-native implementations separately from generic pack/unpack wrappers.

## Reference budgets

Historical donor data: full 320×240 RGB565 frame = 153,600 bytes; 40 MHz SPI transfer measured 32.28 ms, approximately 31 full transfers/s excluding other constraints. Two 320×8 RGB565 strips occupy 10,240 bytes; full 8-bit field 76,800 bytes; 160×120 8-bit field 19,200 bytes. These are reference calculations, not available-memory or VISI0NS throughput guarantees.

Preserve board variant/panel/clock identity. No speculative overclocking or invasive modifications as prerequisites. Fullscreen 30 FPS is aspirational where appropriate, not a universal acceptance criterion; complex simulations may prioritise visual richness and coherence. Measure render, simulation and transfer separately plus observed presentation rate.

## Population principles

Each specimen owns its mathematical model, state representation, update/render contract, parameters, palette and deterministic test seeds. Deliver compelling presets, native previews and reproducible firmware. Include inexpensive and expensive variants; describe quality and resource tradeoffs. Themes: interference fields, warped plasma, polar tunnels, attractors, vector advection, feedback, voxel terrain, raycasting, wireframe surfaces, reaction-diffusion, cellular organisms, excitable waves and spectral synthesis.

## Hybrid architecture mandate

CYDs are served graphical endpoints, never general-purpose compute-cluster workers. Preserve autonomous standalone operation; assisted mode consumes compact remote state and terminal mode consumes remote imagery. External services may be dedicated or shared. Prefer parameters, geometry, particles and scalar fields over full frames. Measure end-to-end costs and multi-client scaling before adoption. See [VISIONS-HYBRID-001](https://github.com/techrote/CYD-VISI0NS/issues/8). Activation remains HOLD pending standalone baseline and owner approval.

## Integration

Use isolated branches and Draft/HOLD PRs; keep independent experiments buildable. Owner accepts physical quality and performance. Preserve failed experiments and non-comparable cohorts. No compulsory common engine, audio stack or radio subsystem. This roadmap is a proposal, not a claim of implementation.
