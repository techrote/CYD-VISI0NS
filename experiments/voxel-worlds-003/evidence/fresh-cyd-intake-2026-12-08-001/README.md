# Fresh CYD intake — 8 December 2026

COM28 now identifies a new classic ESP32-D0WD-V3 rev3.1, MAC
`b4:a6:4a:7a:fd:a8`, with a 40 MHz crystal and 4 MiB flash (ID c4/6016).
This is distinct from the previous mission board `b8:bb:11:82:b2:24`.
Do not transfer old-board physical performance claims to this specimen.

The owner explicitly authorized **installation and startup qualification** after
the read-only identity, private backup and concrete installation plan were
prepared. Only root accessed COM28. Two Luna/max agents independently reviewed
package compatibility and the scoped bootstrap; neither accessed hardware.

## Preserved original state

The full 4,194,304-byte factory flash remains private outside Git:
`C:/Users/_/AppData/Local/CYD-private/fresh-cyd-b4a64a7afda8-20261208-001/full-flash-private.bin`.
SHA256: `28cc552e78e33db41fa58816cc28e2d04b01cb1458366f021a2e6750809acb5f`.
The read used esptool4.14.0, RAM stub and 460,800 baud, took99.6 seconds and
performed no flash write. The [intake receipt](intake-001.json) records identity,
backup hash and MD5-valid factory partition entries.

The factory map used1.25 MiB app slots at0x10000/0x150000 and SPIFFS at
0x290000/0x170000. The lab map uses1.5 MiB slots at0x10000/0x190000 and SPIFFS
at0x310000/0x0f0000. NVS and OTA metadata addresses match; the filesystem layout
does not. The existing migration whitelist correctly refused this layout and
remains unchanged. The private full backup is the recovery artifact for original
firmware and data; the old filesystem layout is not claimed to be preserved.

## Exact installed payload and guarded method

The [target-bound package](bootstrap-source244-001/README.md) reuses these
unchanged preserved firmware bytes:

| Component | Address | SHA256 |
| --- | --- | --- |
| Bootloader |0x1000|`3d234a7471f67b013686dabd4dee7c1fa915c9928463616a94bc9297acf1abf8`|
| Partition table |0x8000|`ab7a19ebb0ea19e684687802f2d8f199225a270c6b7dd72d73e8a8876f382e73`|
| OTA seed |0xe000|`f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0`|
| App,986112 B |0x10000|`a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da`|

Source `244194ff7912dbb7edfe845def887e81677a584f`, firmware-input tree
`ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`.
These are the existing appO3/dependenciesO2, native320×240, CPU240/LCD40 MHz
images. Old-board manifests and binaries were not edited. New target-MAC
metadata and explicit lineage were added to a separate full/app-only package;
the original manifest remains alongside it. No new-board qualification was
invented by copying the package.

[bootstrap.py](bootstrap.py) admits only this MAC, original table SHA, private
backup SHA, source/tree and payload hashes. Its execution is explicit, prints
the plan, binds software confirmation to MAC/app/backup/table/manifest/path,
rechecks live table/MAC and staged images, then writes only the four regions and
runs verify_flash. It uses the pinned PlatformIO esptool4.11.0 entry/hash;
imported modules are not individually hashed. No full-chip erase, eFuse change,
clock increase or broad legacy-guard exception was introduced.

Thirteen [offline tests](offline-admission-tests-002.log) pass under optimized
Python, including wrong identity/backup/table/source/payload/tool rejection and
execution gates. Explicit error checks stay active under `python -O`.

## Physical evidence and retained negative

- [install-001](install-001/receipt.json) stopped at software confirmation with
  stdin EOF, before any write. Root corrected terminal invocation and retained
  the failed attempt; no repeated physical BOOT request was needed.
- [install-002](install-002/receipt.json) writes and verifies all four images.
  This is flash verification, not application/panel qualification.
- [startup-001](startup-001/receipt.json) captures one RTS reset on COM28 with
  DTR false, exact live source/tree/new MAC/320×240/4MiB/240MHz/40MHz profile,
  successful allocation and advancing App steps. A fresh ROM bootstrap has
  undefined OTA state until the first resident commit; it is not called a
  pending-OTA self-test PASS.
- [Resident qualification](resident-qualification-001/receipt.json) performs one
  normal same-image update into the other slot using the existing retained-UART
  qualification helper. Its terminal receipt is authoritative for self-test and
  VALID status. No intentional fault/rollback or performance campaign is part
  of this onboarding scope.

Firmware self-tests and reported board profiles do not independently identify
the physical LCD controller or prove optical cadence. Owner observation is
recorded separately when available. Original 5 December benchmarks and atlases
remain source- and old-board-specific.

## Continued operation

Once resident qualification passes, normal application updates use this
new-MAC app-only manifest and expected MAC `b4:a6:4a:7a:fd:a8`, without ROM
flashing or BOOT/RESET. The existing packager and old benchmark rigs still pin
the previous board; do not silently replace their historical identity checks.
Prepare explicitly scoped new-board packages/adapters for future builds and
measurements. Read the durable handover before resuming the broader campaign.

## Terminal onboarding result

**PASS:** ROM images verified; initial startup/identity/liveness pass; one
normal resident update into0x190000 captures `ota_self_test.pass=true` and
selected/running VALID state2. App source/tree are unchanged. The original
bootstrap app remains at0x10000; both banks are not claimed to have VALID
metadata. No button press was needed for startup or the resident update.

[Audition receipt](audition-001/receipt.json) confirms Aurora Fjords P0/palette2,
window16/compute1/parallel1/prepare1/batch1/cap30,HUDoff/damageoff,parameters(.5,.5),
auto horizon and advancing App steps. COM28 closed at the end of each operation.
Owner image acceptance is recorded below; no FPS, optical, physical touch
latency, intentional rollback or long-endurance claim belongs to this intake.

Owner visual acceptance: **“Image and animation look amazing.”** This confirms the displayed audition was visible and accepted; it is not a physical touch-latency or optical FPS measurement.

The old lab branch has advanced remotely with mainline/Prism reconciliation. This intact source244 lab work is recorded on isolated `lab/fresh-cyd-20261208-001`; those remote changes are not overwritten or merged into the measured source.

## Later baseline protection and recovery probe

The separate [new-board baseline](../new-board-baseline-20261208-001/analysis-capture-002/report.md)
is closed and does not change the scope of the original onboarding receipts.
Its timing capture used App1. A subsequent
[second resident commit](resident-baseline-slot0-001/receipt.json) captures the
normal first-frame PASS and selects/runs **App0 0x10000 VALID** as the protected
baseline for foreign-app experiments. The
[restored Aurora receipt](audition-after-baseline-001/receipt.json) confirms
the original no-HUD controls, advancing animation and the same App0 identity.
COM28 was closed after that operation.

The [read-only automatic ROM probe](automatic-rom-recovery-readback-001.log)
failed with wrong boot mode0x13. It did not produce a partition readback and
performed no flash write. An ensuing non-reset query timed out
([negative](after-auto-rom-001/receipt.json)); a single scoped RTS reset then
[recovered the normal VALID app](after-auto-rom-002/receipt.json).
No owner button was requested. Automatic ROM entry is **not qualified**.

The ESP image-info [record](resident-image-info-001.log) distinguishes the
full-file app SHA `a6bd72…d380da` from embedded APP digest
`66a2d27215486c49320d4580208126d073acfeebd3d916f71e20ecc4141d5299`.
The latter is the value returned by `esp_partition_get_sha256(APP)` and used
by the proposed foreign-app return guard. A derived expected4096-byte table
SHA (3072 verified package bytes plus1024 erased FF bytes) is
`e119a55ad1b68a9988bb9c9e0f00fecfa25c4fb921b3376f08cb0c1b3fa5bcfa`;
it is **not a host readback**. Future lab firmware must compare actual flash
bytes on device before calling its table guard passed.
