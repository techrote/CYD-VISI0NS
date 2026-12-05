# Stormglass v2c–v2k prototype family

These are separate experimental voxel scenes built around the existing 101,376-byte native-resolution arena. Each prototype has its own source, host audition harness, previews, and evidence. The scenes are not registered in the production firmware and have not been physically qualified on the mission CYD. Host workload counts and target compile-only results are not FPS measurements.

The [PR #27 kernel baseline](evidence/PR27-KERNEL-BASELINE-001.md) records
the exact helpers, passing native regression run, physical campaign limits and
the v2l–v2n comparison plan.

| Version | Scene | Character | Work budget | Evidence state |
|---|---|---|---:|---|
| [v2c](v2c/README.md) | Tidecrown Catenary | Basalt reef canyon with a low route | 20,480 height/material visits/frame | Host audition and minimal Xtensa linked probe; no physical result |
| [v2d](README-v2d.md) | Tidal Cathedral | S-curve between offshore basalt stacks | 17,920 max visits/frame | Host parity and Xtensa source-object compile; no physical result |
| [v2e](README.md) | Polar Lead | Broken ice floes and cached aurora | 16,640 max visits/frame | Host preview; no physical result |
| [v2f](v2f/README.md) | Gale Runner | Low flight through diagonal storm-surge banks | 17,920 max visits/frame | Host replay, exact arena and horizon checks; no target build or physical result |
| [v2g](v2g/README.md) | Eyewall Run | Intended low orbit around a calm hurricane pool, lighthouse and curved eyewall bands | 15,360 visits/update | Host replay, pace/eye endpoints and Xtensa compile-only pass (13,371 B text); independent review still holds visual acceptance because the cyclone reads as layered ocean/cloud bands; no physical result |
| [v2h](v2h/README.md) | Beacon Archipelago | Low flight through fractured basalt islands, led by a rotating beacon | 15,360 terrain samples/frame; <=72 touched-cell clears; screen ray <=360 Bresenham iterations | 16 deterministic host replay cases; exact 101,376 B arena; all 10 source/binary provenance inputs independently resolved and hash-checked; no Xtensa build or physical result |
| [v2i](v2i/README.md) | Thunderhead Cliffs | Curved basalt coast with a notched headland and lightning into the cleft | 15,360 max projection visits/frame | 19 deterministic host replay cases; exact arena; Xtensa object-only compile (17,446 B text, 0 data/BSS); cross-review verified source/evidence hashes and identified/fixed the detached strike; no physical result |
| [v2j](v2j/README.md) | Icefall Chasm | Covered glacier cleft opening into a fractured meltwater lagoon | 15,360 max projection visits/update | 19 deterministic host replay cases; exact arena; minimal Xtensa/Arduino compile-link probe (21,032 B RAM / 247,485 B flash, framework-inclusive); independent source/provenance review passed; exit remains portal-like and water bands visible; no physical result |
| [v2k](v2k/README.md) | Blackwater Delta | Winding current with split/rejoin distributaries, silt shelves, reeds and lightning | 15,360 max projection visits/frame | 20 deterministic host replay cases; exact arena; Xtensa syntax and conversion-warning checks; source/evidence hashes checked; no physical result |

## How to compare

- Every scene uses its own projection geometry and route; visit counts are not directly equivalent to elapsed time.
- Arena bytes exclude framework state, palettes, caller-owned display buffers, stack use and fixed program data unless a scene report explicitly says otherwise.
- Native previews are controller-format renderings, not LCD photographs or GRAM readbacks.
- Target object files establish that a translation unit compiles for the classic ESP32 toolchain. They do not prove a complete firmware link, available runtime heap, or display frame rate.
- Before any production integration, run an owner-reviewed isolated candidate on the mission CYD and measure complete displayed-frame timing, visual coherence, and sustained stability.

## Visual contact sheets

- [v2f — Gale Runner](v2f/evidence/previews/stormglass-v2f-contact-sheet.png)
- [v2g — Eyewall Run](v2g/previews/stormglass-v2g-contact-sheet.png)
- [v2g pace/eye endpoints](v2g/previews/stormglass-v2g-control-endpoints.png)
- [v2h — Beacon Archipelago](v2h/evidence/previews/stormglass-v2h-contact-sheet.png)
- [v2i — Thunderhead Cliffs](v2i/evidence/previews/stormglass-v2i-contact-sheet.png)
- [v2j — Icefall Chasm](v2j/evidence/previews/stormglass-v2j-contact-sheet.png)
- [v2k — Blackwater Delta](v2k/evidence/previews/stormglass-v2k-contact-sheet.png)

The next PR-27-inspired tranche, v2l–v2n, is in progress. It will isolate
visibility/depth rejection, exact scanline quotient stepping and dual-core
column scheduling as separate scene experiments. Their host results will remain
distinct from the existing physical O3 matrix until a candidate is integrated
and measured on the CYD.
