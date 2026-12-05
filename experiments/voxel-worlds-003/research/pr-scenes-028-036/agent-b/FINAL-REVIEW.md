# PR32 / PR33 / PR34 review completion

**PASS: no required scene correctness fixes found.** The original Kinetic,
Aether and Hydrosphere renderers were imported without arithmetic changes.
This lane made no donor or shared firmware changes, opened no ports and made
no commits. Root owns final linked builds, installation and physical results.

## Evidence and import contract

| PR | Exact reviewed head | Families | Native tests | Arena / object bytes |
| --- | --- | --- | ---: | ---: |
| [32](https://github.com/techrote/CYD-VISI0NS/pull/32) | `60cf14aea9d004315f367162cea8a3aaa0145b9f` | kinetic-cosmos / kinetic-life / kinetic-machina | 9/9 | 101376 / 1048 |
| [33](https://github.com/techrote/CYD-VISI0NS/pull/33) | `da539f625b7120abe6fd1323ebb758536d8bdb67` | aether-storm / aether-ecology / aether-cosmos | 9/9 | 98560 / 1380 |
| [34](https://github.com/techrote/CYD-VISI0NS/pull/34) | `4a9e3046ae5a0edf4e09d3192f1298301ceb6339` | hydro-mirror / hydro-shoals / hydro-rivers | 9/9 | 93184 / 1116 |

All six source/header files are byte-identical at cumulative PR36 head
`594f8a2c6170f828c1e77f1887ea476d6157981c`. The
[baseline handoff](BASELINE-HANDOFF.md) and [machine-readable inventory](baseline-import-001.json)
give factory/registry adjacency, dependencies, seeds, preset palettes and
resource details. PR32/33 need the inline occupancy helpers in the PR31 Volume
header; they do not require the Volume renderer implementation. Preserve the
resident 101376-byte arena, native 320×240, OTA/touch hooks and 240/40 clocks.

Exact-head tests exercised 110592 simulation steps and 5184 complete
serial/parallel RGB565 and state pairs across 27 presets. Coverage includes
scalar span/depth/reflection oracles, route seams, changing frames and arena
guards. [Archived logs and target artifacts](qualification-001/) and
[their byte inventory](qualification-archive-001.json) preserve the existing
executions. `archive_review.py` rechecked all 960 extracted snapshot input
files unchanged before copying the evidence. Host test durations are not
ESP32 FPS, and the extracted archives correctly retain an unversioned/dirty
identity rather than claiming clean package qualification.

Classic Xtensa GCC8.4 O3 translation-unit compilation passed for all three.
The reported text sizes are 35319 / 21005 / 15170 bytes; projection static
frames are 192 / 368 / 496 bytes. These are ET_REL objects and individual
compiler stack frames, not linked firmware flash costs or task high-water
measurements. Smaller logical scene arenas do not release part of the
resident arena allocation. Synchronous disjoint-column computation and pure
render spans passed source/native review; no per-frame heap allocation was
introduced.

## Native visual references

All 27 native 320×240 frame-240 previews have identical serial/worker image
and state hashes. The [preview manifest](previews-001/manifest.json) binds
exact heads, seeds, palettes, executables, frames and PNGs. Contact sheets
were visually inspected; labels are outside the native rendered image.

![Kinetic: nine native previews](previews-001/pr32-contact-sheet.png)

![Aether: nine native previews](previews-001/pr33-contact-sheet.png)

![Hydrosphere: nine native previews](previews-001/pr34-contact-sheet.png)

These are host software renders, not LCD readbacks or photographs. Preserved
rendering approximations include 8-unit Kinetic occupancy, finite quantized
particles with dithered coverage, and Hydro's 120-row internal reflection
scratch. The final output is native resolution. Ordinary catch-up can still
multiply projection cost because these original classes use the resident
sequential batch fallback. Do not skip intermediate geometry, particle or
wave evolution: camera safety may depend on it.

## Shared import and installer review

The read-only [installer/integration audit](installer-integration-review-001.json)
passed all 24 imported source/header/test byte checks, five unchanged core
file checks, 16 negative baseline-identity mutations and three CLI admission
checks. The installer keeps the clean new package/full current source-tree
gate while binding the older installed baseline through its retained image,
manifest, receipt and live identity/VALID status. It preserves the retained
non-reset OTA transaction and first-frame self-test. No ROM/reset or
bootloader/full-system write was added.

The reviewed scene source is commit `7d9446c`, full firmware tree
`718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410`,
gated by `VISIONS_PR_SCENES_028_036` in
`cyd-serial-ota-pr-scenes-028-036`. Root subsequently reported a successful
first-frame/VALID installation; this review lane did not perform or claim
independent hardware qualification.

The [fixture correction addendum](installer-review-test-addendum-001.json)
confirms the two existing roster tests now add 24 only when the PR gate is
enabled. Normal expectations remain unchanged. That test-only diff changed
no renderer mathematics or firmware fingerprint. The retained first failing
suite and corrective shared test executions remain root-owned evidence.

## Optional Atlas / Strata / Volume batch patch

Independent source and test-design review of
[`agent-a/optional-batch-001`](../agent-a/optional-batch-001/README.md) passed
without a blocker. Each patch retains every supplied context and projects
once at the end. Camera evolution reads static world data, not the skipped
projection cache. Count zero is a no-op; the final executor joins before the
borrowed context/job data expire. The full native harness rebuilds a
consistent new virtual Scene hook across core, original and candidate rather
than mixing object ABIs. The no-`override` declaration also compiles with the
older donor header.

The reviewed author receipts report 5718 complete RGB565 pairs, 8742 full
state/cache pairs and 22494 preserved contexts, including count 0..4,
nonfinite/extreme controls, horizon changes, wraps, guards and unequal cache
poisoning. The matched same-API target comparison totals **+384 bytes** of
translation-unit text/literals; the earlier old-header comparison is not a
fair cost estimate. The linked cost can differ. Reviewed input hashes are
retained in `qualification-archive-001.json`. This peer review did not rerun
the frozen optional harness or target compile, and there is no physical
performance result for the optional patch.

## Remaining physical questions

Measure complete displayed intervals and tails, actual owner/worker stack
and heap margins, motion coherence and the cost of ordinary catch-up across
all presets. The depth-loop ceiling is 53440 visits before occupancy,
particle or reflection work. No minimum frame-rate claim follows from these
native previews, operation bounds or object probes. Keep optional quality
changes and future batch adaptations distinct from this original visual
baseline.
