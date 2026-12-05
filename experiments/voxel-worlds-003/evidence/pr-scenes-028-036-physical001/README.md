# PR28/30–36 scene qualification

Owner-requested review, fixes, application-only resident update and physical
benchmarks of PRs 28, 30, 31, 32, 33, 34, 35 and 36. The stack adds 24 families
and 72 presets. This packet is in preparation; no physical result is claimed.

The baseline adopts original renderer arithmetic from cumulative tip
`594f8a2c6170f828c1e77f1887ea476d6157981c`. Exact heads, import hashes and
independent native reviews are in
[`../../research/pr-scenes-028-036/`](../../research/pr-scenes-028-036/).
Source files receive a compile gate only. Existing roster indices are
preserved; the 24 families are appended under `VISIONS_PR_SCENES_028_036`.

Build environment: `cyd-serial-ota-pr-scenes-028-036`, application O3,
dependencies O2, CPU 240 MHz, LCD 40 MHz, native 320×240, 16-row strips,
resident dual-slot updater. No async display/admission probe is enabled.
Only the nested `ota-app-only` package is eligible for installation.

Plan: clean source/native/target/package qualification; retained-session
COM28 identity and first-frame/VALID install proof; fixed-work timing across
every preset; ordinary playback/tails, resource checks and repeated transitions.
Any subsequent batch optimisation is a separately identified source/image.
