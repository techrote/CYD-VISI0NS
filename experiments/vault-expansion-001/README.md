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
