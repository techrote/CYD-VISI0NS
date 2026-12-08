# Packed Radiance reconstruction candidate

This isolated candidate is based on frozen source commit
`0b630a1f5b3614f489b61b36ed2f841cf809f811`. It adds a default-off compile-time
variant to the existing mapped Radiance reconstruction path. The normal `cyd`,
PR-scene, exact-map, and exact-combined environments are unchanged. The new
`radpacked` environment extends exact-combined and adds only the packed define,
so paired target builds differ only in the interpolation implementation.

`VISIONS_RADIANCE_PACKED_RECONSTRUCT=1` selects the existing exact coordinate
map and evaluates its four bilinear coefficients from a 30-entry table. Each
8-bit cache sample is packed as `(high_nibble << 16) | low_nibble` in a 32-bit
word. The two 16-bit lanes are accumulated together; each rounded lane is at
most `15 * 30 + 15 = 465`, so no carry can cross lanes. The quotient for each
extracted lane is then divided by 30, exactly matching the existing
round-to-nearest integer interpolation. The coefficient table occupies 120
bytes of read-only data; it adds no scene-arena allocation. Compile-time
assertions check that each coefficient quartet sums to 30 and the rounded lane
bound remains below 65,536.

The preserved predecessor commit `f1efc4829b333cdf30253bac4f585358b8204ac0`
contains the 9-bit-lane draft. This successor uses actual 16-bit lanes and
corrects the comparison CSV schema to report both frame hashes and both state
hashes. The 9-bit standalone results are not relabeled as evidence for this
implementation.

The implementation is intentionally limited to this first packed form.
Expansion and quotient tables are deferred because the standalone probe did
not show a meaningful host advantage over the coefficient-LUT variant, and
they add more loads and flash use.

## Frozen implementation

- Worktree: `C:/cyd-diviner/_radiance-packed-reconstruct-20261208-001`
- Branch: `lab/radiance-packed-reconstruct-001`
- Base source: `0b630a1f5b3614f489b61b36ed2f841cf809f811`
- Candidate macro: `VISIONS_RADIANCE_PACKED_RECONSTRUCT`
- PlatformIO environment: `cyd-serial-ota-pr-scenes-radpacked` (`-O3`, inherits
  exact-hotpath and exact-map flags from exact-combined)
- CMake option: `VISIONS_RADIANCE_PACKED_RECONSTRUCT=ON`

## Qualification sequence

No build or hardware action has occurred in this worktree. The candidate is
held for independent source review. After review, first run the existing
`radiance_exact_hotpath_compare` harness in
`radiance-exact-hotpath-001`; with exact-hotpath and packed reconstruction
enabled, it compares 2,016 full RGB565 frame, state-hash,
camera/audit, and arena-guard pairs over all three families, all presets, two
seeds, serial/worker paths, varied parameters, 48 updates, batch counts 1–4,
and horizon variants. Configure it with
`VISIONS_RADIANCE_HOTPATH_COMPARE=ON`,
`VISIONS_RADIANCE_EXACT_HOTPATH=ON`, and
`VISIONS_RADIANCE_PACKED_RECONSTRUCT=ON`. The candidate's source oracle also
compares mapped packed output to the original reconstruction across three
field patterns over the complete 320×240 image. Only if every pair is exact
should the new O3 PlatformIO environment be built and its app size, target
object, stack, and RAM budgets compared against the retained combined package.
Host parity and compiler output do not establish target timing or physical
qualification.
