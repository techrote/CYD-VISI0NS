# CYD-VISI0NS source-only reconciliation, 2026-12-30

Historical, unqualified source recovery; do not merge as a functional feature branch. The files here are intentionally separate from the current build graph. No generated output, captured device data, firmware binaries or test logs are retained.

## Exact base-addressed changes

- Physical envelope: exact channel-separated mask lookup (full versus grouped tables), render integration, host checks and capture/report support. Patch against hosted 6f365d3208ccd9554582d96dd05c1834fe2a1b2d; SHA-256 863b80a0d2ca37663ec70bb2fd69c7a7728e951fbe48edd063b30a85d1b60001. Standalone research and host check scripts from that checkout are retained below.
- Retro parameter rig: phase-cache/report and sweep tooling, patch against hosted b7635dd636153702f7b00680bc3c2e95ea92fed7; SHA-256 1d67f17f806c8dd157c5eca531280cbdb8b2a70575a8a8b615313b1bd64a95e2. It is an experimental candidate, not a physical speedup claim.
- Both patches passed an isolated-index git apply --cached --check against their stated base; no fresh hardware run.

## Untracked source variants

The materials checkout has early procedural RGB565 art packs 29–31, supporting host checks and an older showcase entry point/build configuration. These are preserved only as source fragments at their original relative paths beneath `materials/`; dependencies that already exist on hosted branches should be obtained from those branches. The physical-envelope research helpers are under `physical-envelope/`. The source manifest gives exact raw Git blob identities.

## Not duplicated

22/23 tracked material files matched hosted material/retro branches. All five dynamic voxel batching source changes matched hosted refs, including lab/fresh-cyd-20261208-001. Of the selected untracked sources, 44/67 from materials, 111/112 from retro, and 4/4 from dynamic batching matched hosted refs. Remaining packaging/report variants are not retained unless materially useful to the archived experiment. Reproducible outputs and historical reviews are omitted. The earlier voxel-worlds experimental checkpoint already has private custody and the hosted recovery/worlds-phase-research-20261227 branch; this archive does not recreate excluded build contents or claim physical qualification.
