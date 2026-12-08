# Luna handover: voxel graphics and physical testing

## Current pointer — 8 December 2026, 21:38 UTC

**Latest hardware milestone:** WANDER helper003/session **98255** is terminal0,
`FUNCTIONAL_SMOKE_PASS_RETURNED_TO_A6`, output `functional-smoke-003/physical-run-003`.
Forward/reverse/stop, frame progression, two normal saves and verified `b`
return pass;10 persisted quiet windows have zero host TX, final input/package
freeze and rollback checks pass. Nine offline regressions passed; helper SHA
`e33baa127892d9e0a3f6c6ca0680f0946b95e76efec7c39b830d4556aafb149b`.
Root restored advancing Aurora afterward; audition session **35608** is terminal0,
COM28 closed. Use the latest audition receipt below. NVS now has successful
game saves seq1/2; the fresh-only helper must not be rerun assuming empty saves.
Do not erase NVS or edit frozen helper003 inputs / negative run002 fixtures.

Read this pointer, [CURRENT-STATE.md](../../../docs/CURRENT-STATE.md) and the
[new-board operator guide](NEW-BOARD-OPERATOR-20261208.md) after every
compaction/restart. Update the pointer at milestones. The archive below is
historical and never overrides this pointer.

The unlimited graphics epic remains active. Continue voxel implementation,
optimization, auditions and physical qualification, and support the independently
developed CYD-WANDER and CYD-WANDERER projects. Keep donor branches unchanged.
The owner now accepts a **10 FPS hard floor**, with **12 FPS or higher** as the
optimization target where plausible. Preserve the accepted visuals; keep
quality cuts optional. Report observed maxima and both 100,000 us / 83,333 us
deadline counts. Finite captures do not establish an all-time guarantee.

## Hardware and current runtime

- Root alone owns **COM28 / MAC `b4:a6:4a:7a:fd:a8`**, ESP32-D0WD-V3 rev3.1,
  dual core, 4 MiB/no PSRAM, CPU 240/LCD 40/flash 40 MHz, native 320x240,
  rotation 5. Other ports are untouched. December 5 results and old MAC
  `b8:bb:11:82:b2:24` belong to another board.
- Set DTR=RTS=false **before opening**, 115200 baud, one retained connection
  through COMMIT and first boot. Subagents never open hardware. Existing owner
  authorization covers ordinary resident development updates; Root supplies
  software COMMIT tokens without asking for another owner button/confirmation.
- **Current: exact A6/source244 in selected/running App0 0x10000 VALID.**
  Source `244194ff7912dbb7edfe845def887e81677a584f`; firmware-input fingerprint
  `ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`;
  986112 B full app SHA256
  `a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da`.
  Embedded app digest is separately
  `66a2d27215486c49320d4580208126d073acfeebd3d916f71e20ecc4141d5299`.
- Aurora Fjords (`atlas-celestial` P0/palette2) is configured and advancing,
  HUD/damage off, window16, compute/parallel/prepare/batch1, cap30, benchsteps1,
  params(.5,.5), horizon auto. Receipt:
  `../evidence/fresh-cyd-intake-2026-12-08-001/audition-after-functional-smoke-003/receipt.json`.
  Session35608 is terminal0; COM28 is closed. Owner accepted the visible image
  and animation. This audition is liveness/appearance evidence, not an FPS test.
- Boot defaults differ from this configured runtime: Amber003 worker,
  prepare/batch/parallel off. Configure explicitly before comparing workloads.
  Automatic ROM entry failed read-only on this board; ordinary resident
  updates are the qualified path. Never run stock four-image flash scripts.

Worktree: `C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001`, branch
`lab/fresh-cyd-20261208-001`, Draft/HOLD PR41. Root history includes startup
checkpoint a3a5296 and subsequent closed-evidence publication; use `git log`
and `git status` for its exact current publication boundary.
Root compiled inputs still equal clean ab697dc6. Newer mainline/Prism work on
the older lab branch is not imported into this source-pinned checkout.

## Radiance exact comparison — physical captures closed

Frozen source is in `C:/cyd-diviner/_radiance-exact-hotpath-20261208-001`, clean
commit `0b630a1f5b3614f489b61b36ed2f841cf809f811`, firmware-input fingerprint
`9b46c1921c5095f39b24d4eac64d9616be8eb378627faf84434e07327aafc185`.
The exact branch `lab/radiance-exact-hotpath-20261208-001` is pushed and verified.
It adds optional prepared-ray/depth-prefix and reconstruction-map kernels;
default output/detail/clocks remain unchanged. Combined arena99,584 versus
99,328 B; full BIN grows704 B. Source/native proof includes2016 whole-scene
RGB565/state/audit pairs per mode. Native and target catalogs differ in
unrelated optional scenes; the Radiance kernels/oracles are explicitly pinned.

Evidence: `../evidence/radiance-exact-physical-20261208-001/`.
Baseline BIN `0a872f7e9834570918f663c272db0e4345fa6d390e96758b81a15217faea6f06`;
combined BIN `2203c13334caeb5328282ed577c32ba798d5d1550c914b6d849f0e00f121e27d`.
The matched-source installer admits these separately despite shared source
markers, chains actual retained receipts and verifies selected slots/first
frame/VALID. Sequence A1 reference App1 -> B1 combined App0 -> B2 same install
-> A2 reference App1 -> exact A6 App0 is complete.

All11 captures closed PASS: **51 cohorts /4,896 measured frames**, each with
30 warmups +96 samples at fixed N1, all final software/native image-state
checks and host freezes passing. All nine matrix cases improve about3–5 ms
in B1/B2; A2 returns to A1 within a few microseconds. Stellar representative
p50 is92.007 ->88.993 ->92.002 ms. Main saving is simulation/projection,
58.545 ->54.786 ms; display present remains about32.4 ms. Phase timers overlap
and must not be summed.

Root independently recomputed matrix-only values in
`analysis/root-matrix-check-001.json`. Baseline2496 samples: max93.081 ms,
0 misses at10 FPS,2494 misses at12 FPS. Combined2400 samples: max89.154 ms,
0 misses at10 FPS,1910 misses at12 FPS. Candidate worst observed margin to
10 FPS is10.846 ms. These are bounded firmware timings, not optical scanout.
The final independent report/snapshot is closed, and Root reran its full
aggregate to an exactly matching `analysis/abba-fixed-n1-001/root-replay-final-001.json`.
Report SHA df541b487137854f80b3bfbc85c498015caf798d4a6ac59b817141eb52ce621f.
The final matrix-only label is corrected; mixed-mode Stellar statistics remain
explicitly identified in detailed JSON. Preserve earlier partial snapshots.
Negative stellar-baseline-a1-001 remains an actual
setup failure with its original host snapshot; corrected capture SHA is
ce271542a568330e8ac3ad9e225041852944b2f8f639514297712993f5e88fd8.

## External project trials and current harness issue

WANDERER packet: `../research/cyd-wanderer-intake-20261208-001/`.
Candidate002 startup and ordinary motion002 passed on the new board. The
independent source8a5cab +steering/side-chasm overlay has dirty input tree
3b753333 and appb3d1c615 (710928 B), not source244. Rift/forest/ocean short
status-bracketed mean completion rates are20.405/24.164/21.719 Hz; maxima
49.849/42.258/47.076 ms over299 reported intervals. Steering/release/reverse
checks pass. These are not fixed-N1 percentiles, optical rates or physical
touch tests. Only7 of11 reported no-TX window bounds persisted; independent
replay covers those7. Keep that limitation and failed raw-audit run001.
The normal resident return to A6 App0 also passed.

WANDER packet: `../research/cyd-wander-labbridge-20261208-001/`.
Clean local source d485ece6 based on donor main e376edd; app517904 B,
SHAe2d5cc0e…ef9d41. Its opt-in foreign app must stay **PENDING_VERIFY** in
App1 while A6 App0 stays VALID. Both initial `b` and explicit100msRTS return
trials pass; actual device-side4096-byte table hash e119a55a matches derived
expectation, not a host ROM readback. Exact raw33-input ZIP and Git bundle
preserve build provenance; seven Git/archive differences are line-ending only.

Functional helper002 has **two closed failures, no gameplay input/NVS writes**:
run001 host CP1252 boot-log printing; run002 tried `.decode()` on strings while
recording accepted startup diagnostics. Both sent one `b` and returned to
exact A6 App0 VALID; raw/input/source-package checks pass. Preserve all files.
**Functional-smoke-003** fixed the type boundary, passed nine regressions and
A's peer-review, then physically passed the bounded software-control run.
Use `python -X utf8 -B` for boot-log-capable launchers. Do not rerun helper002.
Fresh-save gate requires both ordered save0/save1 NOT_FOUND before LAB_READY;
missing diagnostics must prevent game keys. Root will supply the software
COMMIT token and retain the same port through startup, bounded game keys and
`b` return. Never mark this foreign app VALID.

## Parallel work and next concrete actions

1. F (`new_board_benchmark_adapter`): finish/helper003 regressions and freeze,
   then first-control audit/plan and publication audit. Owner observed FPS
   rising after first interaction: “Turning definitely worked, speed control
   might have worked.” Preliminary audit finds no explicit first-input FPS
   switch. Turning changes view; speed changes stride; transition/warmup and
   view-dependent work remain hypotheses. Test separately with matched pose,
   idle-only warmup control and fixed-N1 versus ordinary work distinguished.
2. A (`fresh_cyd_bootstrap_review`): peer-review helper003, then integrate a
   packed exact reconstruction candidate in a NEW worktree from frozen0b.
   Probe packet `../research/radiance-packed-reconstruct-001/` passes1,966,080
   exhaustive nibble/weight tuples,500k random quads and51 mapped rasters.
   Host-only wins and Xtensa object multiply reductions are promising, not
   physical gains. Original manifest remains frozen; erratum/addendum corrects
   a range heading and distinguishes Git tree8bdf from firmware fingerprint9b.
3. R (`radiance_exact_hotpath`): final ABBA report and hashed snapshot are
   closed. Independently review A's packed integration. Require full-scene parity
   before target builds, new source/package identities and root review before
   hardware. Keep default behavior unchanged; LUT variants compile-time gated.
4. Root: finish independent actual helper003 raw replay (F), then publish
   closed data/docs to PR41 with staged byte-equality audit. Aurora is restored.
   `../research/publication-20261208-003/audit_staged.py` is prepared. Exclude
   active agent files and generated caches. Keep raw negatives immutable.
   Remote heads003 at21:23 show WANDER main and selected WANDERER pins unchanged;
   specialist branches advance independently. Pin each later candidate anew.

Packed integration is in `C:/cyd-diviner/_radiance-packed-reconstruct-20261208-001`.
Draft f1efc482 used9-bit lanes despite its initial16-bit description. Its2016
native pairs passed, but it has no target build and its comparison CSV labels
were misleading. Preserve that distinct result and warning. A is making a NEW
true16-bit commit and correcting the CSV schema after R confirmed the source
safe to edit. Do not install or call f1 a16-bit/physically qualified image.
R will rerun full parity and matched combined/packed O3 builds after the new
source is frozen. A is preparing a separate paired physical rig; old0b inputs
and Root's compiled source remain untouched.

New subagents use `fork_turns:none`, model `gpt-6-luna`, effort `max` per owner.
No mainline merge, release, donor-branch modification or new partition writes.
Keep strong deferred rollback hook, END consumption and short ACK reads intact.
Factory4MiB backup stays private outside Git; public records contain its hash
and path only. All temporary hardware states require retained identity and
return evidence, not assumptions from a successful host build.

## Historical checkpoint archive — superseded operational pointers

Only the pointer above is operational. Everything below is historical, including present-tense installation/serial instructions.


### Archived pre-admission resumption pointer

Read [the canonical current board record](../../../docs/CURRENT-STATE.md)
before the historical tables below. Worktree remains
`C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001`, now on
`lab/stormglass-v2ijk-001` (Draft PR #29). Older branch and dirty-source
descriptions below refer to historical milestones.

LATEST PHYSICAL MILESTONE: 3c8744f8eab50fea86a4654105c34ef2fd539aea admission image IS NOW INSTALLED, tree5360b3680b078a676d659f088a297d78ed2b74b7b37c3dd013fed15dca714e52, app847040 SHA7bd22c2c8891721c1080e01f7f727580acaa457929cee38e1715d72b6601e51e. Captured first-frame PASS and selected/running0x10000 VALID in `evidence/async-admission-integration-001/install-candidate-001/receipt.json`. Full quartet preflight PASS. One quiet probe and then3 repeats are CLOSED/strictPASS in `evidence/async-admission-physical001/{probe-001,repeats-003}` with analyses. Allallocate/job/stop/restoreframe0 pass; actor-activefree39648/largest14324, restoredfree126996/largest86004, producerHWM7416/owner3868. First lazy entry had a200B earlierheapdelta, do notclaimallprebootheapreclaimed. Current Apppausedframe0; COM28closed. Nextrootaction: gated10repeats using repeats-003 prior, then report/publish/resume audition. No asyncpreparedimage isdisplayed andnoFPSgainclaimed. Earlier D37/current/next-image wording below is now historical forinstallation; its measuredtimingresults remainvalidonlyforD37.

The Stormglass v2l/m/n integration uses the explicit
`VISIONS_STORMGLASS_LMN_EXPERIMENT` gate and resident-OTA environment
`cyd-serial-ota-stormglass-lmn`: O3 application sources, O2 framework/libraries,
16-row default strips. Snapshots are under `src/population/stormglass_lmn/`
so the firmware fingerprint covers them. The ordinary roster is unchanged.

CURRENT: Amber003 is installed, clean source
`d37ada07f373afb637caaf85b8f28df4fee2aa23`, full tree
`501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48`,
app803,856 B SHA256 `1abe1bbb7624fb444f15a450f81ab1736612aa851fed24d5bbfb34816bdd735b`,
linked flash803,493 B/static42,876 B. Resident install in
`evidence/amber003-physical-001/install-candidate-001/receipt.json` PASS captures
first-frame self-test and selected/running0x190000 VALID. Four-row preflight
confirms worker/compute ready, heap127276/largest86004, object308 and step2789.
Final shared native16/16 PASS, target build PASS, fresh eight-key native
compute0/1/cross-alias equality PASS. Fixed24 and trace24 are TERMINAL0,
handles25143/63531 closed. Both strict analyses PASS:48 cohorts/4,608 timed
presents,48 exact final native pairs. Five actual-step trace keys add to the
eight fixed keys. Fixed math medians improve5.37/5.38%, worker20.14/21.26%;
cache-only loses. Ordinary cap0 averages18.371 reference/18.217 cache/19.366
math/23.080 worker. Every ordinary measured drop/clamp delta is0. All4,608
intervals pass12FPS; none24/28. Full reports and raw evidence are in
`evidence/amber003-physical-001/PHYSICAL-RESULTS-001.md` plus fixed-report001
and trace-report001. D37 complete CI is SUCCESS. Selected-runtime001 confirms
worker p0/palette1, batch1/prepare1/window16/cap30/HUDoff, same VALID slot;
COM28 was closed after those profiles. Later selected-runtime002 at09:27:59UTC reconfirms same VALID/ready worker state, step54266, heap127276/largest86004 and zero input/telemetry drops; it also closed COM28. This is a sparse endpoint after intervening cohorts, not an endurance/FPS calculation. Source inputs remain clean/stable at501db7c.

FOLLOW-UP: same-image48-cohort capture3613 is TERMINAL0 and strict/native PASS
48/4608. Root COM28 owner closed. Arithmetic-only cache→math complete medians
improve5.38–5.58%; same worker compute0→1 improves15.46–16.69% across all three
presets,N1/4. Independent replay/arithmetic PASS; generated report is linked from its README. Data is in
`evidence/amber003-followup-001`:48 cohorts, cache→math compute0 and worker
compute0→1, all presets0/1/2,N1/4. Its24 fresh native keys already pass on the
unchanged D37 evaluator. Earlier Amber evidence/prototypes/docs are committed at74ad1ef; preserve that original follow-up64-file provenance checkpoint. Publish this closed follow-up with its independent review and update Draft/HOLD PR29. Next integrate the independently reviewed admission overlay, repeat full source/native/target/OTA gates, then measure actual allocator/task admission before any async display experiment. Offline signed-zero capacity proof is now1472/3292
(margin109); see CAPACITY-CORRECTION-002.md, no firmware change. No BOOT/RESET or new
firmware was required. Preserve
current source while generating image-bound references. The separate
`prototype-async-admission-001` overlay is compiled/model-tested but NOT
physically admitted; integrate/install only after its independent review and
new full source/host/target/OTA gates. Do not confuse its ET_REL/frozen002 or
shadow build evidence with a running displayed async renderer.

NEXT SOURCE INTEGRATION (not installed): admission overlay001 is applied under `cyd-serial-ota-async-admission`. Root evidence `evidence/async-admission-integration-001/README.md` records shared native16/16, controller67 restores/11 faults, main bounds1476/3296 (margin105), event bounds708/268/1125 PASS. Full target/package nowPASS: clean3c8744f8eab50fea86a4654105c34ef2fd539aea/tree5360b3680b078a676d659f088a297d78ed2b74b7b37c3dd013fed15dca714e52, BIN847040 SHA7bd22c2c8891721c1080e01f7f727580acaa457929cee38e1715d72b6601e51e, static42956/program846677. All168sourcebytes==HEAD; ELF/map/compiler hash retained; postfreeze native16/16 and nine installer guards PASS. Wait for frozen rig/peer-review handoff from `evidence/async-admission-physical001` before use. Nested package and installer are in `evidence/async-admission-integration-001`. OTA/real admission remain pending. D37 stays installed. Preserve its evaluator; new native output is `out/async-admission-native-001`. Root owns source freeze/hardware; separate agent rig/display work needs review.




Only the current resumption pointer above and its linked canonical board record
identify the present image and next action. The archive below retains each
older checkpoint's then-current observations and instructions. Its words
"current", "installed", "now" and "next" refer to that named historical image;
they do not select firmware, runtime controls, serial ownership or new work.
Use the current operator guide before hardware actions. Preserve old receipts.

The following paragraphs preserve prior checkpoints. The batching image was
clean source `6802b11316588576eb86d6a4c81a35572256b740`,
firmware tree `141fe681bd9f6e523c5728072998ceb5fb9de5349d63db30d355851fdf41145b`,
BIN 791,568 B SHA-256 `ee50fd49109900ae4a37311a1b57811aaf4f702e4519f55538edd73f2ed5845d`,
static RAM 42,876 B, selected/running `0x10000` VALID; retained first-frame
self-test PASS. Exact package, install and fresh native references are in
[`../evidence/voxel-update-batch-physical-001/`](../evidence/voxel-update-batch-physical-001/README.md).
Fixed48 is terminal and analyzed PASS: 48 cohorts / 4,608 frames, all final
native pairs match. N4 complete intervals L58.449→40.001 ms, M116.989→54.985 ms,
N69.739→42.786 ms (31.56/53.00/38.65% lower); N1 medians unchanged within1 µs.
Trace24 is also terminal and analyzed PASS, with six dynamically generated
native references covering its actual final App steps. Ordinary cap-0 average
FPS L18.74→25.00, M8.55→18.22, N14.25→23.40. Batched measured windows have
zero drops/clamping, versus M192 drops +1,631,297 µs clamp and N20 drops per
96-present control. All 72 cohort-final native pairs match. All3,456 batched
intervals pass12FPS, none of6,912 total samples meets28FPS. Capture handles
96044/41045 are terminal; COM28 has no owner. Selected-runtime-001 verifies
interleaved Breakwater p0/palette2/window, batch1+prepare1/cap30/HUDoff, step29922.
Selected-runtime-002 about16 minutes later confirms step87873, same VALID slot,
unchanged resources and no increase in cumulative drop/clamp counters; sparse
liveness only. Focused final native12/12 PASS in native-tests-004.log; preserve
the overbroad003 run and legacy window-marker refusal, explained in
NATIVE-VALIDATION-003.md.
Batch compiled default remains off; benchsteps defaults1. Owner visual/endurance
qualification remains separate. The completed PHYSICAL-RESULTS-001.md and both
plots were published in bb529746. The reviewed a869 Amber003 overlay was later
integrated and installed as identified above. New `install.py` requires explicit --physical --commit,
checks the actual running baseline before selection and preserves first-frame
PASS/VALID. Its four-row postinstall preflight checks actual worker capability.
Async double-index002 remains isolated pending independent review and target
admission; it contributes no performance claim to these images.

The following paragraphs preserve the previous completed DMA baseline.
The previous image was the DMA live-control comparison: clean source
`49c83777af2ee73328212418652139e9bf46d509`, tree
`ada9e83001b8318247756673571e0166b9e292f9daa20021c9c70983f5028b86`,
app SHA-256 `a367498ae8ff9e16342eb119681a10369a0ab78a28bfe078b70d154e6fb08bde`,
778,800 bytes, linked static RAM 42,820 B, running/selected `0x190000` VALID.
Retained-session install captured first-frame self-test PASS. See
[`../evidence/dma-prepare-physical-001/`](../evidence/dma-prepare-physical-001/README.md)
for the exact package, receipt, fresh native references and off/on/on/off rig.
`prepare 0/1` defaults off and is asserted in status and bench_begin. Its strict
analysis rejects raw UART cohort reordering as well as saved-plan changes.
The physical campaign completed 24 cohorts / 2,304 frames, all raw/mode/order/native audits PASS. Complete interval medians improve 2.053–3.058 ms (3.60–7.27%); all six P95/maxima improve. All pass 12 FPS, none 28 FPS. Sampled free heap/largest block 127,552/86,004 B. Keep compiled defaultoff and live `prepare 1` for qualified continued auditions; normal-playback smoke is a separate record. `playback-smoke-002` passes all
nine scene/preset transitions and final steps 57→209, with no input/telemetry
loss. Observed dropped steps 336 and clamped time 2,266,897 µs prevent any
smoothness/FPS conclusion. First smoke001 host receipt-write failure is
preserved; atomic host-write fix and fresh source/VALID preflight preceded
smoke002. Final continuing runtime is interleaved Breakwater p0/palette2,
stream, prepare1, cap30, HUD/damageoff, workers on, horizon auto. Port closed.

The following paragraph records the previous preserved l/m/n baseline, not the
currently installed image. New baseline physical work is in
[`../evidence/stormglass-lmn-physical-001/`](../evidence/stormglass-lmn-physical-001/).
Preflight and four repeated Renaissance/Tidelock preset-0 cohorts confirmed the
previous clean O3 image, source tree `722deee8…7bae`, VALID in slot `0x190000`.
The preserved clean l/m/n baseline app was installed: source commit
`9d3ce64d9933048e745a4977de1d61693929fc56`, tree
`5411fd31f6cf15d69abb43a873d3582860169853402e55e70c5b992665f32c45`,
app SHA-256 `86e07ef403fbd50ff064aaab3f3f4f505afc3040d5f81cd68b05303d9576dc72`,
777,472 bytes, running/selected `0x10000`, VALID. The retained-session
`install-candidate-001/receipt.json` captures first-frame self-test PASS.
The exact archived package is `installed-image-001/ota-app-only/` in that
campaign folder. Primary qualification completed 36 cohorts / 3,456 frames;
all pass 12 FPS, worst 59.119 ms, no 28 FPS samples. All final software hashes
match native oracles. Median FPS: l23.71, m17.53, n-serial 18.11. Read the new
physical report. Kernels-001 is also complete: 24 cohorts / 2,304 frames, raw
and native audits PASS. Bounded Lantern update is 5.802 ms vs direct8.069 ms with
the worker; visibility-only is no win. Breakwater interleaved update9.088 ms vs
serial 18.737 ms, total45.786 ms vs55.115 ms. Current audition: interleaved Breakwater,
preset 0, palette2, HUDoff, cap30, compute/rasterworkers on, advancing/VALID.
There is no active COM28 owner after selected-runtime-001 was recorded.

Shared source now includes reviewed batch002 and the opt-in native full-tree
identity feature; **the installed CYD is now the batch002 image identified above**. Batch002
adds default-off `batch`, default-one `benchsteps` and a bounded ordinary-loop
`trace` using the existing sample buffer. Complete shared native tests pass
12/12; the permanent actual-source regression passes 3/3. The completed physical
batching results are summarized above. The campaign directory is
[`../evidence/voxel-update-batch-physical-001/`](../evidence/voxel-update-batch-physical-001/README.md).
Its baseline preflight identifies the preserved older image; new-image-preflight
and selected-runtime receipts identify installed batch002. The operator contract,
strict rig and completed separate fixed/trace captures are there.

Publication checkpoint: `bb529746c993360b18d0c8721614df86a8acaa01` pushed both
completed profiles, raw evidence, reports, plots and reusable documentation to
Draft/HOLD PR29. Installed firmware remains source6802/tree141 above.
Next concrete action: review the isolated `prototype-amber-integration-001`
patch, then integrate/physically compare the independently qualified Amber003 variants;
keep double-index 001/002 separate pending FreeRTOS/storage/resource proof.
The native reference build requires `VISIONS_NATIVE_SOURCE_FINGERPRINT=ON`.
Amber003 rebases the earlier Amber002 caches/math onto the current batch API
and adds an exact optional column worker; no quotient LUT is selected. The
batch001 prototype's earlier retained-method probe is not a complete-app or
physical result. The rendering reference is
[docs/voxel-techniques](../../../docs/voxel-techniques/README.md).

After each update record exact package, image/tree hashes, first-frame self-test
and final VALID slot here and in `docs/CURRENT-STATE.md`. Existing authorization
covers resident COM28 updates. Subagents never open serial ports.

This is the durable resumption document. Read it after compaction or restart,
then read the linked evidence. Keep its current-state and next-action sections
up to date after each milestone. Preserve historical packages and receipts.

## Mission and working copy

Continue developing immersive, detailed, spatially coherent voxel worlds and
rendering experiments for the classic ESP32 CYD. Use the qualified resident
serial updater for native application changes and physical tests without
requiring the owner to press BOOT/RESET for ordinary iterations.

- Worktree: `C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001`.
- Branch: `lab/voxel-worlds-001`.
- HEAD at handover: `1671aa12eabf3c48362a38bd02579a01575ad5e7`.
- There is substantial uncommitted graphics and loader work. Inspect and
  preserve it; HEAD alone does not reproduce the installed image.
- Existing owner authorization covers firmware development and installation
  on the mission CYD. Do not repeatedly seek permission for ordinary resident
  updates within that scope. Request owner action only when genuinely needed,
  such as a physical reconnect or ROM recovery.
- Keep other mission branches independent. Mainline merge/release decisions
  remain separate from this development and physical testing work.

Use three subagents for useful independent scene development, performance
experiments and cross-review. Luna remains the sole COM28 owner: other agents
must not open serial ports or flash hardware. Serialize all board operations.

## Historical physical checkpoint: 2026-12-04 — Stormglass v2 O2

| Item | Value |
|---|---|
| Mission port | COM28 |
| Required MAC | `b8:bb:11:82:b2:24` |
| Chip | Classic ESP32-D0WD-V3, revision 3.1 |
| Flash | 4 MiB, no PSRAM required |
| Running/selected app | Stormglass v2 O2 candidate with `stormglass`, `verdantsink`, `citadelpass`, `stormglass-v2a`, `stormglass-v2b`; `0x190000`, VALID (`image_state=2`) |
| App SHA-256 | `0d65a6a28662344d7052d944742bc15d22e73be358cf75c6ae69a24bf91ea132` (669,504 bytes) |
| Source-tree fingerprint | `0ce3c10c0b5e04fa670dfd4504b71fa00b45d4f6a7b8e73fd951768e31bd7a51` at dirty commit `1671aa12eabf3c48362a38bd02579a01575ad5e7` |
| Build/package | O2, 240 MHz CPU, 40 MHz LCD; package `out/stormglass-v2-registered-001/ota-app-only/` |
| Active display state | Stormglass v2a preset 0, HUD off, 320×240, stream transport selected after matched A/B |
| Qualification | Window and stream: 36 cohorts / 3,456 samples, three presets × three repeats per scene per path; all met 12 FPS, worst 50,220 µs (19.91 FPS) |
| Runtime resources | Scene arena 101,376 B; lowest measured free internal heap 126,956 B; largest free block 86,004 B |
| Startup evidence | Image is selected, VALID and reports ready; one-shot `ota_self_test` was not captured during uploader installation and remains a separate evidence gap |
| Serial ownership | No active capture process; final status verified and root closed COM28 |
| UART | 115,200 baud; DTR and RTS false before open |
| Build | O2, 240 MHz CPU, DIO 40 MHz flash, 40 MHz LCD |

Each OTA slot is 1,572,864 bytes. The current package uses 669,504 bytes; static
linked RAM is 42,244 B of 327,680 B. Across the v2 stress run, the minimum
sampled free internal heap was 126,956 B (v2a) / 126,964 B (v2b), and the
minimum largest block was 86,004 B. Runtime allocator blocks are additional.
Exact identity/resource bundles and UART timings are retained in the physical
qualification directory below. The owner performed a normal reset after a
suspected title-click hang; subsequent status and all 36 benchmark cohorts
confirmed a ready, responsive app. The reset did not establish a crash.

These are saved identity/resource observations. No process owns COM28 now.
Before a new transfer, perform the usual non-resetting identity/status
preflight and verify the active source/image fingerprint; do not overlap
another serial owner.

## Authoritative documents and evidence

- [Current operator guide](QUALIFICATION.md).
- [Review and physical report](../research/serial-loader-review-001.md).
- [Current horizon-control physical report](../evidence/horizon-live-control-001/README.md).
- [Saltglass integration and physical smoke milestone](../evidence/voxel-scene-29fps-001/integration-progress-001.md).
- [Saltglass campaign adapter and status](../evidence/voxel-scene-29fps-001/README.md).
- [Current depth/horizon physical framing and comparison report](../evidence/voxel-scene-29fps-001/physical-framing-ab-001/README.md).
- [Historical Saltglass max-depth-72 app package](../evidence/voxel-scene-29fps-001/physical-framing-ab-001/candidates/depth-72/README.md).
- [Three-scene candidate pack and Stormglass v2 prototypes](../scene-candidates-12fps-001/README.md).
- [Corrected three-scene physical qualification](../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/analysis/PHYSICAL-RESULTS-001.md).
- [Stormglass v2a/v2b window qualification, raw UART and reproducible 12 FPS analysis](../evidence/voxel-scene-29fps-001/stormglass-v2-install-001/physical-qualification-001/PHYSICAL-RESULTS-001.md).
- [Window/stream A/B, hashes, peak/average FPS and raw UART](../evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/PHYSICAL-TRANSPORT-AB-001.md).
- [Verified current stream runtime selection](../evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/selected-runtime-configuration-001/status.json).
- [Stormglass v2 exact app package and manifest](../evidence/stormglass-v2-registered-001/ota-app-only/manifest.json); the archived binary is in the same directory.
- [Exact corrected app-only image, manifest, and checksums](../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/image-provenance-001/IMAGE-PROVENANCE.md).
- [Corrected post-reset status/raw UART](../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/after-owner-reset-uart.json).
- [Prototype documentation audit](../evidence/voxel-scene-29fps-001/prototype-audit-001.md).
- [Whole-day voxel work ledger](../evidence/voxel-day-20261204-001.md).
- [Historical Saltglass O2 image used for the original 180-cohort campaign](../evidence/voxel-scene-29fps-001/candidate-saltglass-o2/README.md).
- [Normal candidate 006](candidate-system-image-006/README.md), now retained in the alternate slot.
- [Full physical PASS receipt](../evidence/serial-loader-review-001/physical-full-003/receipt.json).
- [UART analysis](../evidence/serial-loader-review-001/physical-full-003-summary.json).
- [Frozen uncommitted source inventory](../evidence/serial-loader-review-001/source-inputs-qualified.json)
  and its companion `source-inputs-qualified.zip`.
- [Voxel iteration index](../README.md).
- [Physical voxel baseline and ocean projection A/B](../evidence/ocean-ab-001/README.md) and its [analysis](../research/ocean-ray-physical-ab-001.md).

Some older prototype documents and generated package READMEs describe their
pre-qualification state. The current operator guide and physical receipts
supersede those historical first-install claims. The current app is the
Stormglass v2 image recorded above. The corrected trio remains a prior physical
checkpoint, while Saltglass depth 72 and depth 48/56 remain older historical
images; each report remains bound to its own exact app hash.

## Routine native application update

Always use `cyd-serial-ota-experimental`. The default `cyd` target excludes the
resident loader and uses the old single-slot partition configuration.
The migration is finished; do not routinely repeat flash-full, ROM flashing,
PlatformIO upload, or BOOT/RESET entry.

From the worktree root, with a new unique package name:

```powershell
Set-Location C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001
$voxelOta = "experiments/voxel-worlds-003/serial-ota-prototype"
$voxelPacket = "out/voxel-iteration-007"

python -m platformio run -e cyd-serial-ota-experimental
if ($LASTEXITCODE -ne 0) { throw "Target build failed" }
python "$voxelOta/package_candidate.py" --output $voxelPacket
if ($LASTEXITCODE -ne 0) { throw "Packaging failed" }
python "$voxelOta/uploader.py" --package "$voxelPacket/ota-app-only" --port COM28 --expected-mac b8:bb:11:82:b2:24 --allow-dirty --commit
```

At the verified-image prompt, inspect the reported identity and image, then
enter `COMMIT`. This is a software operator confirmation that the agent can
provide under the owner's existing authorization; it is not a reason to ask
the owner for another physical action.

Upload only the nested `ota-app-only` package. The full-system parent bundle
is rejected by the resident uploader. This mechanism transfers the compiled
whole application, allowing new native scenes/kernels; it does not interpret
shader bytecode or dynamically link an individual function.

The current source is dirty, so use `--allow-dirty --commit`. For a clean build,
omit `--allow-dirty`. For complete verification followed by ABORT on a dirty
build, use the same invocation and decline the COMMIT prompt. Omitting
`--commit` with a dirty package is rejected before opening the port.

The package directory must be new. Rebuild and repackage after changes to
fingerprinted source/tool/configuration/contract inputs, commits, or clean/dirty
state. Do not edit those inputs between build, package and upload. Never bypass
a stale fingerprint gate. New evidence and package directories are excluded
from the fingerprint; consult `tools/source_tree_fingerprint.py` for the exact
allowlist. This handover is outside that allowlist.

## Acceptance after every new image

A COMMIT ACK establishes image selection, not complete qualification. Require:

1. Expected MAC, board profile, clocks and `status.ready=true`.
2. Full `ota_status.source_tree_sha256` equal to the new package manifest.
   Short Git SHA alone is insufficient for uncommitted iterations.
3. Running slot equal to the previously inactive slot, selected equal to running.
4. Captured `ota_self_test` with `pass=true` after first-frame checks.
5. Final `image_state=2`, `qualification_reject=false`, responsive serial and
   visibly/telemetrically advancing animation.

The plain CLI exits after the COMMIT ACK. Use the qualification harness's
retained serial connection and raw logging when recording first-boot evidence;
closing/reopening can lose early self-test messages. It preserves telemetry
coalesced with binary frames and captures software reboots without modem resets.

Rendering pauses during receive. Inactivity times out at 10 seconds during
transfer, or 120 seconds while awaiting a verified-image commit decision.
ABORT/error recovery restores the prior scene; retry with a complete upload.
The current application must be running for resident updates to work.

## Loader invariants

Preserve these corrections through graphics/startup refactoring:

- Receiver consumes END before returning Verified; the following COMMIT or
  ABORT must not reparse END. Verified is reported on state transition.
- Experimental firmware has a strong C-linkage hook:
  `extern "C" bool verifyRollbackLater(void) { return true; }`.
  Without it Arduino confirms pending firmware before setup/self-test.
- Confirmation follows scene allocation, touch readiness, successful first
  displayed frame and serial drain. LCD initialization failure rejects pending
  OTA before returning; queued rejection telemetry is drained before reboot.
- Keep the host's short ACK reads. ACKs are 25 bytes; `read(128)` previously
  paid a 200 ms timeout every chunk. Corrected spacing is about 101-102 ms,
  versus 311 ms in the retained partial pre-fix run.
- Keep fault images compile-gated and host-gated. The normal environment must
  not define `VISIONS_OTA_QUALIFICATION_REJECT`.

Physical-full-003 passed CRC rejection, interrupted timeout, complete
stage/abort, good commit, deliberate rejection/rollback, and final good commit
in the opposite direction. The strict self-test order was pass/reject/pass.
Use focused update/scene checks for routine FX iterations. Rerun the complete
normal/fault qualification campaign for loader, startup, SDK or partition
changes, using freshly built matching packages and the current guide's commands.

## Capturing voxel benchmarks

Open UART with DTR=RTS=false before opening. Query `status` and `ota_status`.
Do not use the ROM `evaluate.py identify` command as a resident status query.

**Existing `tools/evaluate.py capture` and `kernels` reject this OTA firmware:**
their legacy validator requires a clean-only marker, whereas the experimental
firmware embeds a tree fingerprint even when clean. Use the existing non-reset
`Link` transport/validation helpers with an OTA-aware manifest identity adapter,
or a separate compatible capture tool. Preserve the original clean release
qualification gates instead of simply removing identity validation.

Useful console commands, sent sequentially while awaiting acknowledgments:

```text
status
scene voxelworld
preset 2
scene tidelock
scene squallglass
hud 0
params 0.5 0.5
cap 0
damage 0
transport stream
pipeline 8
parallel 0
@100 bench 96
stop
```

Use unique nonzero request IDs for benchmarks. Collect matching bench_begin,
all samples and bench_end; send no intervening commands in the timed window.
Record image/source hashes, seed, preset, parameters, clock, strip size, core
mode, transport, simulation/raster/presentation timings, inter-present tails,
deadline misses, heap/largest block, frame/state hashes, and raw UART evidence.
Separate software frame hashes, host renders, LCD readbacks and owner visual
acceptance. Benchmark with the HUD off and native 320x240 output.

## Resume the graphics epic

Priorities are immersive spatial worlds, lower terrestrial camera angles,
measured performance headroom and higher optional visual fidelity. Keep native
320x240 output, no text/HUD overlays, and deterministic state/frame hashes.
The current owner-approved floor is at least 12 FPS in every timed sample:
maximum inter-present interval `<= 83,333 us` across repeated 96-frame runs.
Report median, p95 and maximum; a fast median alone does not pass. Earlier 20,
28 and 29 FPS targets are historical stretch goals, not current acceptance
criteria. Do not reduce quality by default.
Use optional quality levels to spend any confirmed timing headroom on richer
geometry, materials, filaments, sprites or extra layers.

The physical baseline for voxelworld, tidelock and squallglass is complete at
`../evidence/voxel-baseline-002/`. The exact 64-bit vs split32 Squallglass A/B is
complete at `../evidence/ocean-ab-001/`; output hashes match, but split32 did
not prove a speed gain. The additional 30-case Voxelworld strip/render-worker/
transport sweep is at `../evidence/voxel-pipeline-sweep-001/`.

The latest registered target also includes centered starless Solar Flux,
closer isometric Rift Causeway, lower-horizon Canopy Voxel, and Stormglass v2a
and v2b. Both Stormglass derivatives completed their repeated physical matrix;
the exact current-image report is linked above. The earlier corrected trio run
is still valid only for its own image; repeat it on the current image if all
five scenes are to be qualified together.

Keep existing Polar Aurora, Solar Flux hybrid, dense 8-band canopy and Echo
Caldera as separate prototypes until their memory/resource plans are measured.
The eight-band canopy estimate is 117,854 bytes: 16,478 bytes above the current
voxel scene budget of 101,376 bytes, but 29,602 bytes below the hard 144 KiB
application arena ceiling. Any target admission needs exact allocation accounting
and live internal-heap headroom. Preserve full routes/camera clearance for all
worlds; the cockpit is not the active roster.

## Recovery and evidence discipline

Private original flash backup:
`C:/Users/_/AppData/Local/CYD-private/serial-loader-20261204-001/full-flash-private.bin`.
Size 4,194,304 bytes, SHA-256
`f034ba0615f24072ea892f6d7eb76b15ff7c264c7dabb6d1602da5607ed1c1b4`.
Keep it outside Git. Initial migration is complete; ROM recovery may require
manual intervention if firmware cannot run its resident receiver.

Power-cut/cable-pull during erase, restoration of the original ROM backup and
unconfirmed-crash rollback were not exercised. The physical negative test used
deliberate ESP-IDF rejection after the first displayed frame.

Preserve all failed/stopped experiments. Store each new build/package/capture
under a unique name and distinguish host, target-build and physical findings.
Keep primary integration work independent and prepare reviewable commits/PRs
without merging another team's branch.

## Earlier physical baseline and optimization campaign: 2026-12-04

The read-only horizon-control preflight in
`../evidence/horizon-live-control-preflight-001/` reconfirmed that the board
is still on the prior qualified image: mission MAC matches, source tree is
`9ad0b629…e7a37`, candidate 006 runs selected at `0x190000`, and image state
is VALID. Display remains voxelworld preset 2; free heap is 128,184 bytes and
largest block is 86,004 bytes. The old image has no horizon status field or
live horizon command; no reboot or write occurred during the preflight.

A non-reset status check confirmed COM28 MAC `b8:bb:11:82:b2:24`, board profile,
240 MHz CPU, 40 MHz LCD, source tree `9ad0b629…e7a37`, and VALID candidate 006.
No other port was opened.

`../evidence/voxel-baseline-002/` contains 27 physical 96-frame captures for
voxelworld, tidelock and squallglass, across serial, parallel-row and
compute-worker modes. All presets and modes have matching final software frame
and state hashes; every run had 0 telemetry drops. Full frame interval, raster,
simulation, presentation and heap samples plus raw UART RX/TX are preserved.
Compute-worker mode reached 21.27 FPS on voxelworld preset 2, 20.00 FPS on
tidelock preset 1, and 13.52 FPS on squallglass preset 0.

`../evidence/voxel-pipeline-sweep-001/` adds 30 matched Voxelworld cases for
strip heights, row/compute workers and window/stream transport. With 16-row
parallel rendering and compute, presets 0 and 2 stayed below 50,000 us in all
96 samples (about 21.7 FPS median). Preset 1 remained around 54 ms and did not
pass in any tested mode. Parallel rows can reduce raster time to under 5 ms on
preset 1, but its full interval remains limited by simulation/presentation
work. At that earlier baseline, Voxelworld did not meet the all-preset 20 FPS gate.

`../evidence/ocean-ab-001/` records the exact projection A/B. Reference64
app SHA-256 is `99915050…736938`; split32 app SHA-256 is
`0e7e6710…1ff621d`; both builds use the same source tree, O2, 240 MHz CPU and
40 MHz LCD. Each of three matched 96-frame pairs had identical software state
and frame hashes. Median interval differences are −0.85%, −0.83% and −0.04%;
split32 raster medians were 1.3–1.5% slower. The exact 32-bit form remains a
correct portable implementation, but this physical campaign does not show a
useful speed gain. Q12 remains a separate approximation and was not physically
compared here.

Both apps were installed using the resident OTA loader and passed the retained
first-frame self-test. Current board state: split32 candidate 006 running and
VALID at `0x190000`; reference64 image remains valid in `0x10000`. Candidate 006
is therefore not in both slots after the controlled A/B. The displayed state is
voxelworld preset 2, native 320x240, HUD off, animated, with the normal 30 fps
cap restored. Current free heap is 132,768 bytes, largest block 86,004 bytes.

The first reference capture, whose `bench_begin` recorded HUD on, is retained
under `reference64/` and marked invalid; `reference64-002/` is the valid cohort.
`install-reference-001/` is marked aborted before transfer after a local
harness indexing mistake. Neither is counted as successful evidence.

Three isolated target-style scenes now have C++ implementations and native
host previews: Rift Causeway, Canopy Voxel and Solar Flux. None is registered
or physically measured yet. The shorter Rift trial (horizon row 66, depth 80)
was visually rejected; source and default renderer are restored to the
accepted row-72/depth-96 framing, and trial evidence remains preserved.
The owner visually accepted the forest framing: Canopy now uses row 54/depth
32 with tree cutoff 31, down from row 60/depth 36 and cutoff 35. This exposes
more ground and reduces some bounded host work. At that checkpoint Canopy was
host-only; it was later registered and physically timed as noted in the current
campaign. A light `horizon ROW|auto` live control was being added to the shared
context for camera-based voxel scenes; 2D scenes ignore it.
Solar Flux keeps its centered, forward-orbit default framing.
At this earlier baseline, the proposed floor was **20 FPS**, meaning every
post-warmup inter-present interval had to be at or below **50,000 µs**. The
owner later relaxed the active acceptance floor to **12 FPS / 83,333 µs**; see
the current resume section at the top. The shared app's optional live horizon
row is implemented: `horizon ROW` sets rows 32–144 and `horizon auto` returns
to each camera's default.

## Next action from the pre-horizon checkpoint (superseded)

Finish the isolated scene optimizations and horizon wiring, then integrate and
target-build the three new scenes while preserving stable existing scene IDs.
The source tree has
changed since the installed fingerprint; recompute the full OTA fingerprint
before packaging. Capture the deferred first-frame self-test before timing.
For each preset, collect repeated 96-frame physical runs and report median,
p95, maximum interval, frame/state hashes, heap, work mode and visible quality.
Keep the historical 20 FPS claim pending until every captured frame in every
claimed preset is at or below 50,000 µs. Preserve the currently installed candidate
and reference images until a new scene candidate passes. After each milestone
update this handover with actual hashes, receipts, source fingerprint,
limitations and next action.

## Prior installation checkpoint — horizon-control results: 2026-12-04

This checkpoint is superseded by the later Saltglass O2 install recorded at
the top of this handover. Details below describe the preceding image/campaign.

At that checkpoint the app was `horizon-lightweight-001`, running and selected VALID at
`0x010000`. Its exact full source-tree SHA-256 is
`d0612da90bd64d2d2f144da8958c3413113e0fc8c99bc5b4b7aa1cd34248f396`, and its
app SHA-256 is
`a3423e63d0ade5f23984313d0243b6e8be78a4042b2c08162d8b7d73eabe1b6b`.
Candidate 006 split32 O2 remains VALID in `0x190000`; the former reference64
image at `0x010000` has been overwritten. Full board identity, install records
and the final status are in `../evidence/horizon-live-control-001/README.md`.

The global `horizon ROW|auto` command is implemented and physically installed.
Rows 32–144 call the active scene's view-only reprojection hook; `auto` clears
the override to the scene default. Solar treats 88 as neutral vertical aim.
2D effects ignore it. The callback does not update simulation, route or orbit.
No new buffers, shared control framework, or per-pixel 2D work was added.

All 22 native CTest cases and the stored Python package/OTA/installation checks
passed. The target image was built for `cyd-serial-ota-experimental` at O2. The
linker reported 42,244/327,680 bytes static RAM and 615,513/1,572,864 bytes
flash; packaged app length is 615,872 bytes. After installation, the board
reported `ready=true`, the exact source tree, running and selected offset
65536, `state_result=0`, `image_state=2` (VALID), and
`qualification_reject=false`. The boot's one-shot `ota_self_test` line was not
captured: the uploader closed after the COMMIT ACK. Record this limitation; the
valid state and ready response do not provide the missing raw UART line.

Three paired 96-sample physical runs compared Canopy preset 0 at `horizon auto`
and explicit row 54. They used 30 warmups, native 320×240, 16-row strips,
parallel rows and compute, window transport, HUD off, and no cap during
measurement. All 576 samples stayed below the 50 ms project floor; worst was
43.205 ms (about 23.15 FPS). Per-pair median deltas were −21, −13 and −13 µs.
Software frame and state hashes matched in every pair. Physical paused
statuses held step 169 while changing from auto to row 32 and back. There is no
LCD GRAM readback path, so the campaign does not claim physical pixel parity or
visual inspection. Only Canopy preset 0 was timed: other scenes/presets remain
open.

The final board state is animated Canopy preset 0, HUD off, `horizon auto`,
cap 30, parallel and compute enabled. Final live heap was 126,160 bytes free,
86,004 bytes largest block, with minimum observed heap 116,520 bytes during
the subsequent multi-scene smoke pass; scene
arena 101,376 bytes and two 16-row display strips 20,480 bytes total.

Three independent prototype workstreams completed distinct native-only scenes
outside firmware fingerprint inputs:

| Prototype | Design/evidence | Bounds and checks | Qualification |
|---|---|---|---|
| [Skyreef / Cloudreef Run](../prototype-skyreef-performance-001/README.md) | v002 broadens floating mesas and adds an air gap above cloud decks; three native motion previews | 101,376 B arena; max 14,080 projection samples/update; deterministic replay, serial/four-thread parity and Xtensa compile checks | Native only; target integration and >28 FPS physical qualification remain open |
| [Saltglass Dunes](../prototype-saltglass-dunes-001/README.md) | Three-palette salt valley; route fields tile over 128 rows | 101,376 B arena; 11,520 visits at depth 72; direct seam captures and serial/four-thread parity | Integrated; at this earlier checkpoint the depth 72 O2 image was installed; the original 180-cohort >28 FPS matrix is complete and bound to its earlier image; depth and camera comparisons are complete at the 12 FPS floor |
| [Abyssal Archive](../prototype-abyssal-archive/README.md) | Low-camera flooded nave, aisle, piers and broken ribs; three palettes | 101,376 B arena; max 15,764 observed samples; Xtensa `-Os/-O2/-O3` checks | Native only; wrap-adjacent silhouette comparison pending; >28 FPS unproven |

Cross-review recommends Saltglass first, Skyreef second for stronger visual
identity at higher projected work, and Abyssal for a later interior audition
after capturing adjacent seam frames. The route-delta probe correction and
tighter seam assertion are complete in current source and native evidence.
Reviews found no confirmed Abyssal seam defect: its direct terrain edge of 11
is below ordinary edges reaching 41, but motif continuity is not compared by
its current harness. Saltglass was registered in the image at this earlier
checkpoint; Skyreef and Abyssal were not. The revised stretch target is strictly over 28 FPS in every
timed sample, with a maximum integer interval of 35,714 us. Keep the existing
20 FPS project floor separately.

The OTA-aware physical scene capture adapter is at
`../evidence/voxel-scene-29fps-001/`. It is fixed to COM28, validates the
expected MAC/board/slot/source fingerprint before commands, records repeated
96-frame cohorts, sweeps both LCD transports and normalized parameter points,
and uses the revised >28 FPS threshold. CLI and compile checks pass. Saltglass
was used for the initial Saltglass smoke and 180-cohort parameter/transport
matrix. At that original checkpoint the matrix was still running; the final
report and later source-matched depth/camera comparisons are linked at the top
of this handover. Skyreef and Abyssal remain unintegrated and unmeasured.

After the benchmark, a physical command smoke pass checked all seven
camera/projection scenes plus the 2D `gate`: explicit row 54 persisted on
selection; rows 32 and 144 were accepted; `auto` returned the status override
to `-1`. The first attempt had a harness error: it sent `horizon auto` before
the next scene selection, then incorrectly expected row 54 to persist. The
round-2 test set row 54 immediately before each select and passed. This checks
the command/status path only; visual behavior remains native-only for the 2D
no-op because there is no LCD GRAM readback. The firmware was left on Canopy,
auto horizon, unpaused with cap 30.

An install lesson: while the resident receiver is at its 120-second Verified
COMMIT prompt, bytes from ordinary status commands are treated as OTA protocol
input and restart the inactivity window. If a host session is lost, send no
more UART traffic until the timeout has elapsed, then verify the old app before
retrying. The first two attempts stopped without COMMIT; the third succeeded
after identity, app SHA and tree fingerprint matched.

## Historical Saltglass integration checkpoint — 2026-12-04 (superseded)

At this historical checkpoint, the source worktree was integrated and built through `cyd-serial-ota-experimental`
at O2. Native CTest passed **22/22**. The package is 622,736 bytes; static
linked RAM is 42,244 B, linker text/data/BSS are 460,633/161,988/24,673 B,
and the scene uses its 101,376-byte arena. Mission CYD COM28 (MAC
`b8:bb:11:82:b2:24`) reports source tree SHA-256
`463d618337ee76dae45b0cf6e92d451705076c8563bbebf2bc2d3e7d6e73eb1d`, app
SHA-256 `ffb3af56f7e594b4643d53b69488b45b03b1e3b43104cd4d36dca3abca7e9110`,
running and selected slot `0x190000`, `image_state=2`, `state_result=0`, and
`qualification_reject=false`. Horizon-lightweight-001 remains valid at
`0x010000`. Exact post-install and package evidence are linked above.

The one completed corrected smoke cohort measured Saltglass preset 0 at
parameters `(0.5, 0.5)`, window transport, 16-row strips, parallel+compute,
240 MHz CPU and 40 MHz LCD. Across 96 timed frames, median/p95/max intervals
were **38,032/38,099/38,132 µs**; every sample missed the strict >28 FPS limit
of 35,714 µs. Median simulation/raster/present was 2,073/4,078/34,155 µs;
free heap was 126,036 B and largest block 86,004 B. All 76,800 pixels were
generated and transmitted in 15 submissions. This is UART timing evidence;
there is no panel GRAM readback or visual acceptance record for this cohort.
The startup `ota_self_test` event was not captured, so record it as an evidence
gap, not a pass or failure.

The full physical campaign is currently running through the sole COM28 owner:
three presets × five parameter points × two transports × six repeated cohorts,
with 96 measured frames and 30 warmups per cohort (180 cohorts, 17,280 timed
samples). Its output is being written under
`../evidence/voxel-scene-29fps-001/physical-saltglass-full-001/`. Do not open
COM28 concurrently or read/parse the live `results.json` until the runner has
finished. Its final status, repeatability, telemetry, heap and hashes still
need review before updating the campaign conclusion.

The first attempted capture is retained as `FAILED_CAPTURE`: the harness sent
unsupported `model default` and the firmware replied “numerical model
unavailable for selected scene”. The corrected adapter no longer sends this
command and detects untagged firmware errors promptly. The adapter is at
`../evidence/voxel-scene-29fps-001/capture_scene_matrix.py`; its README then
documented the registered Saltglass package/scene. The newer three-scene O2
image and Stormglass derivatives are described in the current-state section at
the top of this handover.

Subagent documentation/review work is recorded in the interim milestone,
prototype audit and [integrated optimization review](../prototype-skyreef-performance-001/cross-review/saltglass-integrated-optimization-review-001.md).
The current top quality-neutral optimization hypothesis is to prepare/byte-swap
the next free RGB565 strip before draining the preceding DMA, potentially
hiding around 2.6–2.8 ms of conversion. It is not implemented or physically
validated. Keep the measured stream comparison and the 32-row buffer option
for subsequent A/B tests; maintain 240/40 MHz clocks and avoid quality cuts.

### Camera/framing pass (completed 2026-12-04)

The installed Saltglass scene has live horizon rows 32–144 and its `y`
parameter controls eye height 27–39. Max draw depth is selected at compile
time. Three matched O2 images at max depth 48/56/72 were measured with the
same route, high eye, horizon, transport and pipeline. Their median complete
frame intervals were 37.010/37.001/37.000 ms; fewer projection visits did not
materially increase full-frame cadence, so depth 72 stays the quality default.

The combined physical camera sweep covers Voxel Worlds, Tidelock, Rift
Causeway, Canopy, Saltglass and Solar Flux: 99 cohorts / 9,504 samples, pooled
median/p95/max 41.751/52.974/56.059 ms. Every sample passes the requested
12 FPS interval limit. Auto/42/32 horizon settings changed software frame
hashes in all 33 tested groups. The camera height cost varies by route; the
highest Amber Rift case reached about 55 ms median, still within the 12 FPS
limit. The physical framing report contains raw UART, hashes, manifests and
analyzers; there is no LCD GRAM readback.

## Historical next action — Stormglass v2 O2 (superseded)

At this earlier checkpoint, the three original 12 FPS-floor candidates were
integrated and physically measured. The corrected scene fix aligns tree sprites
and terrain to one curved route center and applies a shared Q8 projection
scale; all 864 Verdant samples passed the 83,333 µs limit. The newer v2 image
and exact v2 measurement are recorded at the top.

Three independent artists/reviewers produced and cross-checked Stormglass v2a
(breached basalt sea wall) and v2b (crossed-swell open-ocean trough). They are
now registered together in the current image and both completed the repeated
18-cohort physical qualification linked above. V2a's pooled window median is
46.082 ms; v2b's is 48.988 ms. The window-run averages/peaks were 21.562/22.556
FPS for v2a and 20.443/21.179 FPS for v2b. Matched stream runs retained
identical preset seed/frame/state hashes and improved median, p95 and max in
all six scene/preset groups. Stream averages/peaks were 21.890/22.729 FPS for
v2a and 20.682/20.922 FPS for v2b. The app is now left on v2a with stream
transport. The owner praised the Stormglass look; the timing capture does not
read back LCD GRAM.

Next, continue quality-neutral performance work against the measured workload:
stream reduces median present time by about 0.6 ms, while scene simulation is
around 9.6 ms for v2a and 12.9 ms for v2b. Profile single-core/dual-core and
pipeline options on this same image before spending headroom on optional detail.
If retaining the original three scenes in the routine lineup, requalify them on
this exact image. Run longer thermal and power-cycle stability after the next
selected configuration. Subagents must not access COM28. Update this handover
after each exact image, physical result and remaining evidence gap.
