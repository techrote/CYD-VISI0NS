# Recovered artist kernels

This independent host-kernel lane preserves three earlier artist prototypes
and the standalone HoloCraft geometry study. [Provenance](provenance.json)
records the original dirty working copy, its checkout head and exact file
hashes. The recovery is not a historical commit or a new physical deployment.

The three art packs expose **512 variants each, 1,536 entries total**. These
are families of related parameterized designs rather than 1,536 independent
algorithms. Every renderer emits native 320×240 RGB565 tiles into caller-owned
memory; no display driver, scene shell or flashable firmware is supplied here.
The `29`, `30` and `31` FPS metadata are design targets. No achieved ESP32 FPS,
flash capacity or physical image quality is claimed for these recovered packs.

| Pack | Formula and variant taxonomy |
|---|---|
| `retro29_art_pack` | 96 curated scenes plus 13 material families × 32 variants: coordinate orientation × soft/faceted form × four detail choices × two motion rates. Triangle/saw carriers, integer coordinate hashes, 16-entry palette ramps and Boolean modifiers cover auroras, folded silk, cities, radial fields, textile interference, terraces and material-like surfaces. |
| `retro30_art_pack` | 16 kinds × 32 modes: six curated choices and 26 generated combinations per kind. Flow, curtain, bitloom, Bayer ordering, grain, cellular, raster, facet, caustics, city, cloud, prism, terrain, stars, weave and diamond constructions select palette/frequency/phase parameters. |
| `retro31_art_pack` | 16 families × 32 variants: waves, curtains, moiré, mosaic, spectrum, kaleidoscope, raster, beam, cellular, mask, interference, contour, topography, textile, facet and comet. Low-bit palette indices and fixed integer phase operations favor inexpensive pixel emission. |
| `material_holocraft` | Independent rear/external ship and obstacle components, native transparent component compositing, fixed-point perspective projection and a deterministic moving trench/course frame. |

Each pack has its own names, renderer and checker; none is silently added to
the installed richer gallery. The full visual index is in the repository
[FX atlas](../../docs/fx-atlas/README.md). Host previews demonstrate appearance,
while physical measurements require a separately identified firmware/campaign.

## Native checks

Use a C++17 compiler. For example, with GCC on Linux, from this directory:

```sh
mkdir -p ../../build-artist-packs
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Isrc src/retro29_art_pack.cpp tools/retro29_art_pack_check.cpp -o ../../build-artist-packs/retro29-check
../../build-artist-packs/retro29-check ../../build-artist-packs/retro29-previews
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Isrc src/material_holocraft.cpp tools/material_holocraft_check.cpp -o ../../build-artist-packs/holocraft-check
../../build-artist-packs/holocraft-check
```

Substitute `30` or `31` for the pack number. Repeat at O3 and add
`-fsanitize=address,undefined -fno-omit-frame-pointer` for the sanitizer paths
used by [CI](../../.github/workflows/artists.yml). Set
`ASAN_OPTIONS=detect_leaks=1:halt_on_error=1` and
`UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1` when running those executables.
The 29/30 checkers write 512 native PPM previews per run, about 113 MiB, so use
a scratch/build directory. The 31 checker also accepts `--no-previews` as the
second argument after its output directory.

Checks cover names/target metadata, deterministic replay, motion, full-frame
versus strip/crop equality, palette diversity, uniqueness at the checked
frame and invalid-input guards. HoloCraft additionally checks projection,
transparency/layer preservation, generated course geometry and frozen frame
references. These are implementation and host-output checks, not independent
mathematical oracles for every artistic formula or device timing.

## Qualification boundary

The mergedown runs the existing standalone checkers at O2/O3 with GCC
ASan/UBSan. CI retains per-pack logs. Target integration, target builds,
memory/flash admission, DMA behavior, sustained performance and owner visual
review remain unqualified for this source-only lane. Preserve the original
recovery hashes when making future changes and record new qualification
against the revised source. Licensing and donor notices retain their existing
repository scope; this recovery introduces no additional license grant.
