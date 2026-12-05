# Saltglass Dunes route-wrap review 002

Read-only follow-up after `route-wrap-fix-001`, 2026-12-04. I inspected the
updated scene source, wrap assertions and CSV captures, all three palette
renders, native logs and target-compiler record. No Saltglass implementation
or hardware was changed or accessed.

The owner has since relaxed the new-scene stretch gate to **strictly above 28
FPS per sample**, meaning each measured frame interval must be at most 35,714
µs. None of the host measurements reviewed here demonstrates that target.

## Findings

- **The 11,520 projection-visit bound is intact and exercised.** The source
  statically sets 36 depth samples × 320 columns; wrap campaigns for all three
  palettes reached but did not exceed 11,520. The same 402-frame campaigns
  preserve exact serial/four-thread state and RGB565 parity.
- **The periodic fields materially improve the route seam.** Direct terrain
  edge deltas are 8 / 10 / 8 height units, and the pre/post wrap contact sheet
  shows no obvious pop at its displayed scale. At the actual two crossings,
  measured changed-pixel counts (31,179 / 31,874 / 32,112) are lower than the
  largest neighboring ordinary steps (33,347 / 34,145 / 35,328). The palette
  atlas clearly distinguishes Roseglass Dawn, Blue Salt Moon, and Verdigris
  Mirage; the central salt ribbon remains legible.
- **P2 evidence mismatch: the direct route-delta assertion uses the wrong
  post-wrap position.** At maximum pace, `update()` adds 168 Q8 units. The
  campaign is at 32,760 immediately before the crossing, so the next position
  is `(32760 + 168) & 32767 = 160`, or row 0 + 160/256. However,
  `measureWrap()` compares against 112, and the native comment/README say
  112/256. Using the checked-in sine table, the current helper reports 17 Q8
  units while the actual 160/256 post-step gives 24. Both remain below the
  asserted threshold of 32, and the rendered CSVs test the actual update path,
  so this does not indicate a visible seam regression. Update the helper and
  prose to use the actual 160/256 step before treating 17 as the measured
  camera-route delta.
- **P2 seam guard is much looser than its report wording suggests.** The test
  rejects a seam only above `2 * neighboringMaximum + 2048`. With the measured
  neighboring maxima, this permits roughly 68,742–72,704 changed pixels out of
  76,800. Current measured seam counts are comfortably lower, but a near
  full-screen discontinuity could still pass. Tighten the assertion to a
  nearby-step bound plus a small fixed allowance, or report it explicitly as a
  coarse sanity cap.
- **Residual composition risk:** the three images now read as asymmetric
  dunes around a clear route, but tall spires and dense voxel grain still make
  the shoulders busy, and their near-horizon convergence can read as a narrow
  corridor. This may be intentional; if the desired read is a more open dune
  field, adjust the broad shoulder layout or spire density in a separate
  visual candidate and preserve the current image as the quality reference.
- **Performance remains unqualified on target.** The desktop cohorts report
  0.267–0.289 ms mean and 0.385–0.603 ms max, but those do not predict the
  classic ESP32 or include physical panel timing. The candidate still uses a
  full 101,376-byte arena and produces the complete 320×240 image. The Xtensa
  syntax/object check is useful compiler evidence, not a linked firmware or
  the revised >28 FPS qualification. No changed quality setting is justified by the host
  timings alone.

## Evidence reviewed

- `../../prototype-saltglass-dunes-001/evidence/route-wrap-fix-001/README.md`
- `../../prototype-saltglass-dunes-001/evidence/route-wrap-fix-001/current/native-run.txt`
- `../../prototype-saltglass-dunes-001/evidence/route-wrap-fix-001/current/route-wrap-p{0,1,2}.csv`
- `../../prototype-saltglass-dunes-001/evidence/route-wrap-fix-001/current/route-wrap-contact-sheet.png`
- `../../prototype-saltglass-dunes-001/evidence/route-wrap-fix-001/current/saltglass-atlas.png`
- `../../prototype-saltglass-dunes-001/saltglass_dunes_voxel.cpp`
- `../../prototype-saltglass-dunes-001/native/saltglass_native.cpp`

