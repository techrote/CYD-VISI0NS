# Exact batch-projection integration

Candidate source `244194ff7912dbb7edfe845def887e81677a584f`, firmware-input tree
`ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`.
This candidate is installed and boot-qualified on mission COM28, selected and
running VALID at `0x10000`, with retained first-frame self-test PASS. The app
is 986,112 B, SHA256
`a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da`.
Its [install receipt](install-candidate-001/receipt.json) and
[ready-image audit](ready-image-audit-001.json) bind the exact image and source.
Matched timing evidence belongs to the separate
[comparison packet](../pr-scenes-batch-comparison001/README.md).

Eight source files adopt the independently reviewed Atlas/Strata/Volume and
Kinetic/Aether/Hydro/Nimbus/Radiance patches. Every context still advances its
simulation, occupancy, particles, waves, camera and collision checks; only the
intermediate projected images are omitted. Existing `batch 0` keeps sequential
updates; `batch 1` uses final-only projection. Quality, native dimensions,
App/Scene API, roster, pins, clocks and partitions are unchanged.

The [source adoption receipt](../../research/pr-scenes-028-036/batch-integration-001.json)
verifies all eight adopted bodies and all 201 unchanged firmware inputs.
The original source7d image/package and complete fixed/ordinary evidence remain
in [the baseline packet](../pr-scenes-028-036-physical001/README.md).

Build with `cyd-serial-ota-pr-scenes-028-036` (application O3/dependencies O2).
Use a new native output directory; preserve the original source7d evaluator.
The full native suite passes 64/64; the target build passes with linked program
985,753 B and static RAM 42,876 B. All 209 firmware input files equal the source
commit; all eight linked `updateBatch` overrides are present. Each 1,572,864 B
OTA slot retains 586,752 B after this application. The prior baseline remains
in the opposite slot. Compiler/build logs, exact ELF/map archive, source delta,
package and audit are retained here. No bootloader or partition migration was
performed.
