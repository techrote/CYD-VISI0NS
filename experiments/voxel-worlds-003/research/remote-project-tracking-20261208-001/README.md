# Remote graphics project test tracking

The owner resumed voxel research and requested testing/support for CYD-WANDER
and CYD-WANDERER while remote agents continue developing them. This is a live
investigation workflow, not a scheduled automation or a claim of qualification.

[Initial exact remote heads](heads-001.json) preserve the observed refs. WANDER
main is e376edd; new Lantern Atlas and specialist branches have appeared.
WANDERER main is c6e517f, course-steering PR1 is32f692c and the side-chasm
experiment is69d3be9. Branch names and PR descriptions are not source identity.
The agent's earlier only-main observation was superseded by the live snapshot.

For each candidate:

1. Read current refs and pin the complete SHA before checking out/building.
2. Keep upstream branches unchanged; prepare optional lab adaptations in
   isolated checkouts and retain their exact patch/compiled input fingerprint.
3. Inspect target pins, SDK, flash/partition assumptions, memory, licenses and
   source attribution. A binary fitting an OTA slot does not prove receiver,
   rollback or return-path compatibility.
4. Preserve the qualified resident app and partition map on new COM28/MAC
   b4:a6:4a:7a:fd:a8. Review a no-button return path before a foreign app.
   Never run a project's four-image flash script against the resident layout.
5. Capture board, source/patch/image/toolchain hashes, runtime controls, raw
   serial evidence, native references and actual timings. Keep HUD off and
   native output. Separate visual acceptance from software checks.
6. Finish each pinned run even if a remote head changes; retain its evidence
   and queue the new head separately. Do not relabel an old binary as new.
7. Return reproducible findings and focused fixes without merging or overwriting
   the remote agents' active branches.

Old December5 VISIONS timings belong to its previous board. New-board onboarding
proves installation, self-test/VALID and visible animation, without a new FPS
claim. The current source244 baseline and external-project tests stay separate.

## Later observed heads and CI failures

[Heads002](heads-002.json) is a read-only19:18UTC snapshot. Main WANDER and the
selected WANDERER side-chasm source stayed unchanged, while specialist/research
branches advanced. This is observation, not a scheduling or auto-merge rule.

- WANDER worlds f65a5bc: [run48137015306](https://github.com/techrote/CYD-WANDER/actions/runs/48137015306)
  fails native campaign bounds (`preset<3,palette<8`) and the Chromium
  two-complete-journal-record assertion. Full CLI failed-job log and SHA receipt
  are `wander-ci-48137015306.log/.json`. Do not simply widen expectations
  without reconciling the content/save format contract.
- WANDER embedded abb3dbc: [run48140224570](https://github.com/techrote/CYD-WANDER/actions/runs/48140224570)
  fails firmware compilation on missing `wander/journal_transfer.h`; the web
  bridge references legacy/continuation APIs absent from its current headers.
  The Firefox job also lacks Playwright. Full CLI failed-job log and SHA receipt
  are `wander-ci-48140224570.log/.json`. Native campaign/game checks earlier in
  that log pass; this is not a claim that every native check failed.

Newer heads appeared during this review. Preserve each run's SHA and do not
attribute these failures to main e376edd or to later commits. The first physical
WANDER bridge stays pinned to main e376edd; the WANDERER trial is independent
base8a5cab plus its archived overlay. No donor branch or issue was modified.
