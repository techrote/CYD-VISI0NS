# PR #27 voxel-kernel baseline

This reference connects the Stormglass v2l–v2n experiments to the merged
renderer work in [PR #27](https://github.com/techrote/CYD-VISI0NS/pull/27).
PR #27 head `67c1aa1503be06db2ad32af1e926a64a63bef644` merged as
`8a5cab55e814993361ba0aa3724746eacaa110a4`. The physical O3 image was built
from source commit `35301f769b7a2e2fcb0d79c7258ab7f19a53b6b6`, image SHA-256
`93bab76b81eeb796d82806794565c748a73e19eaf5fc71631db6f95d2b594342`.

## Merged techniques under study

The merged code in `include/visions/population/voxel_projection.h` and
`include/visions/population/signed_quotient_stepper.h` supplies these exact
operations:

- `voxelVisible()` rejects samples with an integer inequality before reciprocal
  division or packed-material reads.
- `voxelLastDepth()` tightens the remaining depth only under a conservative
  maximum-height bound.
- `voxelDivideByDepth()` uses a floor reciprocal and one conditional correction
  for the stated bounded integer domain.
- `SignedQuotientStepper` advances the exact C++ signed-truncating quotient as
  output rows descend, replacing repeated division in voxel-span shading.
- `voxelColumn()` compares serial, interleaved and grouped-four lane ownership;
  the helper comments explicitly leave speed as an experimental question.
- `voxelFog()` and the current scene renderers hoist shared material/fog
  decisions outside inner spans where possible.

Relevant exact-output/arithmetic coverage lives in
`tests/population/test_voxel_renaissance.cpp`; the measurement harness is
`tests/population/benchmark_voxel_renaissance.cpp`. The physical result and its
limits are recorded in
[`docs/PERFORMANCE.md`](../../../../docs/PERFORMANCE.md) and the
[exact-image qualification](../../voxel-worlds-001/evidence/native-rendering-renaissance-001/final-physical-campaign-002/PHYSICAL-QUALIFICATION.md).

## Local native regression run

The existing Release executable `build-foundation-native/voxel_renaissance_tests.exe`
was run after merge. Its tracked test/kernel source was last changed in source
commit `35301f769b7a2e2fcb0d79c7258ab7f19a53b6b6`; the executable timestamp is
2026-12-05 02:18 UTC. The raw console receipt is
[`pr27-kernel-baseline-001.log`](pr27-kernel-baseline-001.log), which records
exit code zero.

| Check | Result |
|---|---:|
| Signed visibility and reciprocal-division cases | 2,389,436 |
| Conservative last-depth-bound cases | 4,915,820 |
| Exact native frame/state comparisons | 97 per scene/preset combination, across four scene families × three presets |
| Arena refusal | One-byte-short arenas rejected for Renaissance and Expedition |
| Lane mapping | Serial/interleaved/grouped mappings checked as full permutations; grouped ownership checked at the 160-column split |

The output also contains host update-time percentiles. They are not a CYD timing
result and are intentionally not used to claim an FPS improvement. This native
test does not include LCD transfer, DMA overlap, panel scanout or physical
input.

The separate physical O3 campaign tested four families in 48 cohorts / 4,608
frames. Its pooled median was 20.74 FPS, its slowest interval was 55.169 ms
(18.13 FPS equivalent), and no sample reached 28 FPS. Every sample passed the
12 FPS floor; paired window/stream hashes matched. Those results apply to that
exact image and matrix only.

## v2l–v2n comparison plan

| Prototype | PR #27 technique | Required comparison |
|---|---|---|
| v2l | Early integer visibility reject, conservative last-depth bound and reciprocal divide | Compare against an exact reference traversal; prove pixel/state equality and report work counts before/after. |
| v2m | `SignedQuotientStepper`, discrete fog and hoisted span decisions | Compare exact signed-division reference shading with the stepped path; report host time separately from pixel parity. |
| v2n | `voxelColumn()` interleaved/grouped-four ownership | Prove complete, disjoint column coverage and identical frame/state hashes for every scheduling mode; treat speed as unproven until target timing. |

No v2l–v2n result should inherit the O3 image's physical performance. Each
prototype still needs its own target integration, full-frame timing and visual
review before any CYD FPS claim.
