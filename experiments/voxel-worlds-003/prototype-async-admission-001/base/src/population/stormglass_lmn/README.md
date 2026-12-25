# Stormglass l/m/n application experiment

This is an explicit application integration lane for PR #27-inspired voxel
experiments. Default builds keep their 32-scene roster. Defining
`VISIONS_STORMGLASS_LMN_EXPERIMENT=1` adds seven scene/kernel IDs, for 39 total.
Each scene uses exactly 101,376 arena bytes and native 320×240 output.

| ID | Kernel | Default seed | Audition palettes by preset |
|---|---|---|---|
| `stormglass-v2l` | Visibility rejection, reciprocal quotient, conservative depth bound | `0x4c414e54` | 2 / 2 / 1 |
| `stormglass-v2l-reference` | Direct signed division, full depth | same as v2l | 2 / 2 / 1 |
| `stormglass-v2l-visibility` | Visibility rejection and reciprocal quotient; full depth | same as v2l | 2 / 2 / 1 |
| `stormglass-v2m` | Signed span quotient stepping and hoisted fog | `0x414d4252` | 1 / 1 / 1 |
| `stormglass-v2n` | Serial column traversal | `0x5354474e` | 2 / 1 / 7 |
| `stormglass-v2n-interleaved` | Two-lane interleaved column ownership | same as v2n | 2 / 1 / 7 |
| `stormglass-v2n-grouped4` | Grouped-four column ownership | same as v2n | 2 / 1 / 7 |

Palette indices refer to the app's existing Tidal=2, Ember=1 and Verdant=7.
Selection does not automatically change the global palette. `params.x` is
flight pace and `params.y` is eye height; `horizon auto` or rows 32–144 remain
available. The v2m specimen is serial; the l/n specimens accept the existing
compute executor. Without an executor, every schedule falls back to serial.

The specimen headers and original isolated implementations are preserved.
The three `.inc` integrations add exact `updateBatch` overrides: every supplied
camera/state context is retained and the final projection is built once.
Test-only projection counters compile only with `VISIONS_BATCH_INSTRUMENT`.
Serial v2n also reports no parallel-update support, matching its dispatch;
interleaved/grouped-four retain support. Final rendering/state output is
unchanged for the same supplied contexts. [lineage.json](lineage.json) records
original and integrated byte hashes and each deviation. They live under `src/` because the OTA tree fingerprint includes
that tree and would otherwise omit code imported from experiment directories.
The originals and their evidence are preserved independently. Update the
snapshots and lineage together when a specimen changes.

The wrapper translation units compile only under the experimental flag. l/n
siblings use an identical small forwarding adapter to give each kernel a
truthful telemetry ID while preserving the exact specimen state and pixels.
That common adapter's dispatch is included in all physical sibling timings.
v2l stats counters receive a null pointer in the application lane. v2m's direct
reference remains host-only under the specimen's `!ARDUINO` guard.

Build application sources at O3 with the dedicated
`cyd-serial-ota-stormglass-lmn` PlatformIO environment. Libraries/framework stay
at O2 because the pinned Xtensa compiler can ICE on a LovyanGFX gradient under
global O3. The lane inherits the resident dual-OTA layout, 240 MHz CPU and
40 MHz LCD SPI, with 16-row strips by default. Build/packaging is not a physical
qualification or an FPS result.

Native integration uses CMake option
`-DVISIONS_STORMGLASS_LMN_EXPERIMENT=ON`. `stormglass_lmn_integration` tests all
seven registry IDs and default seeds through App selection, one-byte-short
arena refusal, paused live horizon, pure partial-span rendering, and exact
kernel/schedule parity. The disabled build checks that all seven IDs are absent.
The enabled test includes 135 full native image/state comparisons plus
per-update state parity; App admission also matches the direct specimen oracle
at initialization and after its first update, using the unforced default seed.
