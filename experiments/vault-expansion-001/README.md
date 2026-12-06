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
