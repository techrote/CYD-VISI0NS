# New-board operator guide — 8 December 2026

Read the [canonical live board record](../../../docs/CURRENT-STATE.md) and
[durable handover](LUNA-HANDOVER.md) first. They identify the currently selected
image. A compiled package or Git commit never establishes what is installed.

## Mission identity and ownership

- Root alone operates **COM28 / MAC `b4:a6:4a:7a:fd:a8`**, classic
  ESP32-D0WD-V3 rev3.1,4MiB flash,noPSRAM. Do not open other connected ports.
- The owner explicitly authorized the new specimen's installation/startup and
  resumed the graphics/external-project testing epic. Ordinary scoped resident
  development updates need no repeated owner confirmation or BOOT action.
- Use one serial owner. Set DTR=false and RTS=false **before** opening at115200
  baud. Keep the retained connection through COMMIT to capture first-boot output.
  Close it between operations. Subagents never access hardware.
- Normal resident uploads pause rendering, verify the complete inactive-slot
  app, then select it only on software COMMIT. Root supplies that confirmation.
  Neither stock PlatformIO upload nor donor four-image scripts are routine OTA.

## Qualified resident baseline

Source244194ff7912dbb7edfe845def887e81677a584f, firmware tree
`ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`,
app986112 B SHA256
`a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da`.
It uses `cyd-serial-ota-pr-scenes-028-036`: appO3/dependenciesO2,
CPU240/LCD40/flash40 MHz,native320x240,rotation5. Current Git HEAD contains
later evidence commits; the installed firmware's source commit remains244.
The root firmware inputs are still byte-clean at that tree.

New-MAC retained package:
`../evidence/fresh-cyd-intake-2026-12-08-001/bootstrap-source244-001/ota-app-only`.
The old default packager still pins a different MAC. Do not globally change
historical identity gates. Create fresh explicit board-bound manifests for new
images, preserving binary/source lineage and checking the matching checkout's
full fingerprint. Do not override the current-tree check to accept stale code.

The installed layout has1.5MiB App0 at0x10000 and App1 at0x190000, NVS0x9000,
OTA metadata0xe000, SPIFFS0x310000/0x0f0000. The one-time authorized bootstrap
is complete. Do not rewrite bootloader/table/OTA seed for scene iterations.
Both directions of normal source244 resident commits have first-frame PASS
and VALID receipts. Sequential receipts do not prove simultaneous metadata.

## Current experimental return paths

WANDERER side-chasm candidate002 is an independent source8a5cab+overlay build,
not source244. The [intake](../research/cyd-wanderer-intake-20261208-001/intake-and-build-qualification.md)
and archived full input tree identify it. It inherits the normal resident
receiver/first-frame confirmation. Its scoped install helper checks the actual
source244 App0 VALID plus exact HELLO App1 target before START. The paired
`restore_source244.py` requires the candidate App1 identity and successful
startup receipt, then sends exactA6 to App0 and captures first-frame/VALID.
Invoke helpers without physical flags for offline admission. Physical runs
require both `--physical --commit` and a fresh `--output` under that research
directory. Restore does not reflash a partition table or require a button.

WANDER is a different application and does not normally contain the resident
receiver. Its separately reviewed lab bridge must stay **PENDING_VERIFY** in
App1 for a one-shot audition, preserve validA6 App0, verify actual flash table
and the App0 digest, then return by invalid/rollback or one proven RTS reset.
Do not use the normal helper requiring foreign VALID. The opt-in secondary
`VISIONS_BUILD` token is only a receiver protocol compatibility token; its
`CYD_WANDER_BUILD` marker and full source inventory remain WANDER provenance.
The [first-frame/return trials](../research/cyd-wander-labbridge-20261208-001/PHYSICAL-RESULTS-001.md)
now pass both b and explicit100msRTS return on this board. This qualifies those
bounded pending-only operations, not gameplay or production confirmation.
Its manifest remains immutable and records its original untested package-time
state; physical receipts are separate. Preserve A6 App0 for later auditions.

The [later bounded software-control test](../research/cyd-wander-labbridge-20261208-001/FUNCTIONAL-RESULTS-003.md)
also passes movement, reverse, stop, ordinary saves and verified `b` return.
It created normal NVS saves (successful sequence1/2 acknowledgements). The
fresh-only helper's absent-save gate should therefore refuse a later fresh
journey test. Preserve these saves; do not erase NVS to force that gate. A
future continuation test needs an explicit saved-state expectation. Launch
boot-log-capable Python tools with `-X utf8 -B` on Windows; both earlier host
failures and their safe returns are retained in the report.

## Startup and evidence gates

For a normal resident application require expected MAC/board/clocks/resolution,
ready=true, full new source-tree fingerprint, selected=running=previousinactive,
captured `ota_self_test.pass=true` after the first frame, and final state2 VALID
with qualification_reject=false. A COMMIT ACK alone is insufficient. Preserve
strong `verifyRollbackLater()` deferral, END consumption and short ACK reads.
Use pending-only rules explicitly for the foreign WANDER audition instead.

Capture raw UART and exact host/tool/source/image/package identities. Require
fresh native references for any claimed image/state parity. Report interval
tails and actual context, not FPS inferred from status progression. Separate
fixedN1 work, ordinary accumulator/batched playback, host renders, panel/optical
measurements and owner visual approval. Preserve failed captures and all limits.

## Recovery limits

Resident software updates and a single RTS reset have worked on this board.
Automatic ROM entry **failed** read-only with boot mode0x13; do not assume it
works or repeatedly reset while a live updater owns COM28. Do not send ordinary
status text to a receiver waiting for COMMIT; its timeout starts again on input.
Let a lost session expire quietly, then preflight the actual resident app.

Factory backup stays private:
`C:/Users/_/AppData/Local/CYD-private/fresh-cyd-b4a64a7afda8-20261208-001/full-flash-private.bin`.
4MiB SHA256`28cc552e78e33db41fa58816cc28e2d04b01cb1458366f021a2e6750809acb5f`.
No owner button is expected for ordinary work. Request it only if a genuinely
unrecoverable state requires ROM entry, after tools/image/recovery are ready.

The live layout's derived4096-byte table expectation
`e119a55ad1b68a9988bb9c9e0f00fecfa25c4fb921b3376f08cb0c1b3fa5bcfa`
comes from3072 verified package bytes plus1024 FF padding; it is not a host
readback. App0's full.bin hashA6 differs from the verified embedded APP digest
`66a2d27215486c49320d4580208126d073acfeebd3d916f71e20ecc4141d5299`
returned by `esp_partition_get_sha256(APP)`. Never compare those hash domains
interchangeably or report generated table bytes as observed device bytes.
