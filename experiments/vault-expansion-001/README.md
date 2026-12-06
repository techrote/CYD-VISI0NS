# Vault Expansion 001 — solid voxel architecture

Owner-directed return to voxel environments after Prism's 81 wireframe effects. Separate stacked draft PR based on exact Prism #37 head `2735b09350270668555460e5561e6e287a23f40f`; no existing scene implementation is changed.

## Worlds

Subterranean Vaults: Basalt Catacombs (stone roofs, ribs and niches), Ember Foundry (furnace stacks, elevated platforms and molten channels), Viridian Rootvault (organic columns, porous crowns and emissive growths).

Ancient Megastructures: Sunken Ziggurats (flooded plazas and tiered temples), Sapphire Aqueduct (elevated channel decks and piers), Obsidian Arcade (solid gateways, window bays and spires).

Deep Voxel Expeditions: Faultline Descent, Glacier Maw and Furnace Deep. Their periodic routes descend 56, 48 and 64 height units over 96 map units and recover over 32. Protected camera envelope and integer lateral/vertical continuity; no camera teleport. These are visual flythroughs, not interactive physics or fluid simulation.

## Implementation

New private Vault scene derives its packed-column representation from the existing Volume renderer. Each of the 4096 horizontal columns holds 32 independently occupied 8-unit-high cells and eight 2-bit material bands. Finite roofs, bridges, openings and detached crowns are actual occupied runs. The near-to-far sampled horizontal projection uses eight-word pixel coverage masks and retains first-claim visibility. This is not an exact per-pixel ray tracer. Face exposure and four-neighbour occupancy provide local stylized contact shading; nearby emissive materials contribute a bounded shade increment. Animated highlights, rim shading and material-specific ramps retain solid silhouettes. No physically accurate light transport, lava or water simulation.

Arena: 16384 occupancy bytes + 8192 material bytes + 76800 native indexed frame bytes = 101376. Compile-time bounded scene object, no second full-frame buffer or per-frame allocation. Existing display settings, PSRAM requirements, clock settings and worker ownership unchanged.

## Qualification

Nine independent 4096-step cohorts and a separate nine-world initial gallery diversity test; 36864 route steps and 1728 exact serial/parallel comparisons are planned, not yet executed. Gates include voxel clearance, route continuity, downhill/recovery, visible separated geometry and emissive material, immutable volume/materials, short arena refusal, memory guards, view-only horizon, scalar nearest-span and rim ownership oracle. Append-only registry: 86 cumulative scene IDs, 258 presets. Owner-only Vault plan 18 windows. Focused Release/native gallery job separate from full inherited Foundation workflow. Clean source receipts and matched serial/parallel benchmark frames required.

Prior Prism campaign 47611970940: focused native/gallery, Windows evaluator and classic ESP32 jobs passed; cumulative sanitizer CTest was cancelled, full gallery and combined owner package skipped. Local container and Python execution were unavailable during Vault implementation; no new compile, qualification, visual inspection or physical FPS PASS claimed at publication. Exact-head CI, actual native stills/animations and owner evaluation outstanding. No hardware access, flashing, merge, Ready promotion or clock change. Draft/HOLD.


## Second Vault expansion — twelve additional solid worlds

The same PR now appends four three-preset Vault families while retaining the original nine qualified presets byte-for-byte at matched frame level:

- **Sky Bastions:** Sky Bastion, Copper Citadel, Crystal Keep.
- **Colossal Machina:** Reactor Spine, Foundry Array, Gearvault.
- **Living Megastructures:** Mycelial Palace, Coral Monoliths, Root Cathedral.
- **Deepways:** Sepulchre Steps, Icefall Ramparts, Magma Basilica.

The new geometry continues to use the exact packed 64×64×32 occupancy representation and eight 2-bit vertical material bands. No persistent arena growth: 16,384 occupancy bytes + 8,192 material bytes + 76,800 indexed native frame bytes = **101,376 bytes**. The renderer, worker ownership, 320×240 native output, panel settings and clock settings are unchanged.

The additional geometry includes solid keeps, stepped citadels, crystalline buttresses, reactor towers, pylon arrays, radial machine vaults, finite fungal crowns, coral towers, root arches and three continuously descending architectural routes. Finite bridges, decks, crowns and overhead structures are actual separated occupied runs rather than heightfield decoration. Emissive surfaces use the pre-existing Vault local-neighbour shade contribution; no new lighting buffer, secondary ray or physical light-transport claim.

Deepways route profiles descend 72, 56 and 80 height units over the first 96 map cells and recover over the final 32 cells, with the same protected eye-height envelope and toroidal continuity.

### Executed local qualification

The exact qualified PR #38 Windows package was recovered from artifact `15975501829`; its `source.zip` SHA-256 is `3bbdfd6c297053033aebfa8d357e3518af6503061cf137f9a629f836ddbf024e`, and the package manifest reports exact clean source `5dade7a315391ccd3b9e4f3d4fb402daff72c47b`.

The expanded extracted source was compiled with GCC 14.2 / CMake 3.31.6 / Ninja Release. This local tree was then committed only to give strict gallery tooling a clean local source identity; that local commit is not a project delivery identity.

- **22/22 Vault CTests PASS** — 21 4,096-step route cohorts plus catalogue diversity.
- **86,016 traversal steps** across 21 Vault presets.
- **4,032 exact serial/parallel RGB565 and state comparisons**.
- All 21 presets produced 64/64 distinct sampled frames.
- All 12 new presets showed separated finite-volume geometry and visible emissive material.
- New-preset minimum camera clearance: **17 units** (Sepulchre Steps).
- Deepways descent/ascent eye-step witnesses:
  - Sepulchre Steps: **87 / 72**
  - Icefall Ramparts: **67 / 56**
  - Magma Basilica: **96 / 80**
- New preset multi-run column populations range from 122 to 2,332.
- No arena growth, short-arena admission failure retained, frame arena stable, guard words intact, and the scalar nearest-span/rim-ownership oracle passes.
- Broad population qualification: **255 presets + 3 FP32 variants PASS**.
- Python tooling: **71/71 PASS**.
- Original nine Vault presets: **1,728 / 1,728 old/new matched frame hashes PASS** (9 presets × 2 control settings × 96 measured frames, 30 warmup).

The twelve-new-world native gallery also completed with exact serial/parallel render and benchmark hashes. It contains twelve 320×240 PNG stills and twelve lossless animations: 48-frame clips for the nine non-Deepways presets and 120-frame extended clips for the three descents, **792 native animation samples total**. Actual contact sheet inspected before publication.

### Hosted gate update

The PR-scoped `vault-focused` job is extended to run all 21 Vault tests, render only the twelve new worlds for the selected native gallery, build exact previous head `5dade7a315391ccd3b9e4f3d4fb402daff72c47b`, and compare all nine previous Vault presets across two control settings using `tools/vault_regression.py` (**1,728 exact previous-effect frame pairs**). The inherited full Foundation jobs remain unchanged.

Physical ESP32 FPS, target stack high-water and panel visual acceptance remain NOT RUN for this expanded head. Draft/HOLD. No hardware access, flashing, merge or Ready promotion.


## Third Vault expansion — twelve exterior, geological, industrial and xeno worlds

Four append-only families extend Vault from 21 to 33 effects while preserving the exact packed-volume architecture and 101,376-byte arena:

- **Skyline Colossi:** Tower Sea, Skyrail Citadel, Neon Quarry.
- **Geologic Cathedrals:** Geode Basilica, Salt Labyrinth, Basalt Needles.
- **Industrial Horizons:** Pipeline Expanse, Conveyor Gorge, Turbine Cathedral.
- **Xeno Megastructures:** Bone Palace, Glass Forest, Meteor Vault.

The new worlds deliberately move Vault outward from enclosed rooms into city-scale silhouettes and open structural landscapes. Geometry remains finite occupancy: towers, rail decks, excavation terraces, crystalline masses, maze walls, column forests, elevated pipe runs, conveyors, turbine pylons, rib structures, suspended crystalline crowns and meteor blocks are all represented by real occupied voxel runs with genuine gaps and overhangs. No line renderer, polygon overlay, second geometry map, per-frame allocation or additional arena storage is introduced.

Neon Quarry, Conveyor Gorge and Meteor Vault use continuous periodic descent/recovery profiles of 60, 68 and 76 height units respectively. Existing camera corridor carving, eye-height slew and route wrapping are retained. These are visual flythroughs rather than physics, mining, transport, city or gameplay simulations.

Local qualification was executed from the exact Windows evaluator source package for prior head `3e469e4d0935bc7ec1282d65d48cc6653cd1950c` (source.zip SHA-256 recorded separately in delivery notes). The candidate compiles with GCC 14.2 / CMake 3.31.6 / Ninja Release. All 33 route cohorts pass plus catalogue diversity: 135,168 traversal steps and 6,336 exact serial/parallel frame/state comparisons. The twelve new effects each produce 64/64 distinct sampled frames, visible separated volumes and emissive material, zero arena growth, guard preservation and voxel clearance >8. New minimum clearance is 18 units (Conveyor Gorge). Descent/ascent witnesses: Neon Quarry 72/60, Conveyor Gorge 81/68, Meteor Vault 91/76. New multi-run column populations range from 180 to 1,145.

Python tooling qualification passes 71/71. The cumulative all-renderers `population_tests` binary exceeded the local execution window and is therefore **not claimed PASS** for this head; the inherited hosted Foundation job remains authoritative for that gate.

The PR-scoped Vault workflow is updated to render only the twelve new families, rebuild exact previous head `3e469e4d0935bc7ec1282d65d48cc6653cd1950c`, and compare all 21 prior Vault presets at two control settings (42 cohorts / 4,032 exact previous-effect frame pairs). Physical board FPS, target stack high-water and owner panel acceptance remain NOT RUN. Draft/HOLD; no flash, hardware access, merge or promotion.

### Third-expansion executed evidence

Exact previous source was recovered from the successful Windows evaluator artifact for `3e469e4d0935bc7ec1282d65d48cc6653cd1950c`; `source.zip` SHA-256 is `7ef987150221205490cea2944458f47524310f8309c06eb1adab9292a72ff6a5`.

Executed local evidence for the 33-effect candidate:

- **34/34 Vault gates PASS**: 33 route cohorts plus catalogue-diversity witness.
- **135,168 traversal steps** and **6,336 exact serial/parallel RGB565 + state comparisons** across all 33 Vault presets.
- Twelve new presets each produce **64/64 distinct sampled frames**.
- New minimum camera clearance: **18 world units** (Conveyor Gorge).
- New descent/recovery witnesses: Neon Quarry **72/60**, Conveyor Gorge **81/68**, Meteor Vault **91/76**.
- New multi-run-column populations range from **180** (Tower Sea) to **1,145** (Glass Forest).
- All twelve new effects show separated finite-volume geometry and visible emissive material; arena remains exactly **101,376 bytes** with guard preservation and short-arena rejection.
- Python tooling: **71/71 PASS**.
- Exact previous-21-effect regression: **4,032/4,032 frame hashes PASS** (21 presets × 2 control settings × 96 measured frames, 30 warmup).
- Native gallery: **12 PNG stills + 12 lossless WebP animations**, 792 animation frames total; three descent clips use 120 frames, nine other clips use 48 frames. Native render and 96-frame benchmark cohorts match serial/parallel exactly for every new preset.

The local gallery used a local-only wrapper that relaxed extracted-source cleanliness checks because the Windows source package has no Git metadata. The renderer and benchmark bytes were unchanged; committed gallery tooling remains strict and the hosted focused job will produce clean-source receipts. The cumulative all-renderers `population_tests` binary exceeded the local execution window and remains **NOT CLAIMED PASS** on this head pending hosted Foundation qualification.


## Fourth Vault expansion — procedurally moving solid voxel systems

This batch is intentionally more advanced than the prior static environments. Four append-only families extend Vault from 33 to 45 effects:

- **Kinetic Machina:** Piston Foundry, Shutter Reactor, Liftworks.
- **Transforming Monuments:** Iris Temple, Sliding Bastion, Phase Bridge.
- **Biomechanical Vaults:** Coral Engine, Mycelial Breather, Rootheart Gate.
- **Dynamic Descents:** Conveyor Abyss, Counterweight Chasm, Forge Elevator.

The central architectural change is a **procedural moving-solid overlay** evaluated during projection. The persisted 64×64×32 occupancy field and eight 2-bit material bands remain immutable after initialization. For worlds 33–44, the renderer derives additional finite voxel runs from `(world cell, frame, seed)` and merges them with the static column only for the current projection sample. Moving pistons, shutters, lift platforms, iris blocks, translating walls, bridge decks, pulsing crowns, root valves, conveyor blocks, counterweights and lift cages therefore behave as actual occluding voxel solids without storing a second occupancy map.

Persistent arena accounting remains unchanged:

- static occupancy: 4,096 × 4 B = 16,384 B
- material bands: 4,096 × 2 B = 8,192 B
- native indexed image: 320 × 240 = 76,800 B
- **total: 101,376 B**

The procedural overlay allocates no persistent or per-frame heap memory. It does not mutate the backing occupancy/material arrays. A test-only dynamic signature samples the generated column state at fixed intervals to prove that moving solids change independently of camera travel while the stored maps remain byte-identical. Dynamic solids use the existing first-claim nearest-span visibility, material ramping, edge emphasis and fog path. For performance, local-neighbour contact/emissive contribution continues to use the immutable backing field rather than recursively evaluating neighbouring dynamic overlays; this is a stylized shading approximation, not physical light transport.

Dynamic Descents retain continuous periodic route profiles and protected camera corridors. Conveyor Abyss, Counterweight Chasm and Forge Elevator descend 64, 72 and 88 height units over the first 96 map cells and recover over the final 32, while machinery continues to animate independently.

### Executed local qualification

Exact prior source was recovered from the successful Windows evaluator artifact for `6c728f51ac9f44c0bc4a615ec08dac7bd9fe79a3`; its `source.zip` SHA-256 is `0fcadf9a3faa262c7eba793c37fa3ab323d3e4511552d5912cd5ff203904992c`.

The expanded source compiles with GCC 14.2 / CMake 3.31.6 / Ninja Release.

- **46/46 Vault gates PASS:** 45 independent 4,096-step route cohorts plus catalogue-diversity witness.
- **184,320 traversal steps** across 45 Vault effects.
- **8,640 exact serial/parallel RGB565 + state comparisons** (192 per effect).
- The twelve advanced effects each produce **64/64 distinct sampled frames**.
- Stored occupancy + material bytes remain immutable throughout every advanced route.
- Procedural dynamic-state witnesses range from **8 to 184 distinct sampled states**; sampled moving columns range from **7 to 84**.
- New minimum camera clearance is **26 world units**.
- Dynamic Descent down/recovery witnesses:
  - Conveyor Abyss: **76 / 64**
  - Counterweight Chasm: **87 / 72**
  - Forge Elevator: **105 / 88**
- Advanced multi-run static-column populations range from **128 to 933**.
- Short-arena rejection, arena guards, view-only horizon and scalar nearest-span/rim-ownership oracle remain PASS.
- Python tooling: **71/71 PASS**.
- Full cumulative population qualification: **PASS — 279 presets + 3 FP32 variants**, including replay, bounds, spans, admission, parameter corners, Q12 bounds, packed-byte oracle, trail-diffusion oracle, sine tolerance, exact signed quotient recurrences and ocean ray projection.
- Previous **33 Vault effects:** **6,336 / 6,336 exact old/new frame hashes PASS** (33 presets × 2 control settings × 96 measured frames, 30 warmup).

### Advanced native gallery and host evidence

The selected twelve-effect native gallery completed with exact serial/parallel render and benchmark hashes for every preset:

- 12 native 320×240 PNG stills.
- 12 lossless WebP animations.
- 792 animation frames total: nine 48-frame clips plus three 120-frame descent clips.
- 96 matched benchmark frames per compute mode per preset.

Local host simulation p50 for the advanced effects ranges from **652 µs to 1,340 µs** across the sampled serial/compute cohorts; raster p50 ranges from **86 µs to 136 µs**. These are host-only observations and do **not** establish ESP32 FPS.

The local gallery/regression wrappers relaxed only extracted-source cleanliness checks because the Windows source archive contains no `.git` metadata. Renderer, test and benchmark logic was unchanged. Committed tooling remains strict and hosted CI must reproduce clean-source receipts.

### Hosted gate update

The PR-scoped `vault-focused` job now runs all 45 Vault route cohorts plus catalogue diversity, renders the four advanced families, rebuilds exact previous head `6c728f51ac9f44c0bc4a615ec08dac7bd9fe79a3`, and compares all 33 previous Vault presets across two controls (**6,336 exact previous-effect frame pairs**). The focused job timeout is raised from 20 to 30 minutes solely for the larger catalogue and regression workload; no acceptance criterion is weakened.

Physical CYD FPS, target stack high-water and owner panel acceptance remain NOT RUN for this advanced head. Draft/HOLD; no hardware access, flashing, clock change, merge or Ready promotion.

### Mergedown review — effective moving-solid clearance

The previous 45-cohort clearance receipt measured backing occupancy only. The review correction reserves the existing static camera corridor in dynamic additions, tests candidate movement against the same next-frame occupancy used by projection, and reports combined occupancy to the host route audit. The existing per-frame clearance gate now covers moving solids as well; backing storage and earlier 33 effects remain unchanged by construction. New exact-head qualification, including prior-effect regression, is required before admission. Earlier clearance figures must not be interpreted as combined moving-solid clearance evidence.
