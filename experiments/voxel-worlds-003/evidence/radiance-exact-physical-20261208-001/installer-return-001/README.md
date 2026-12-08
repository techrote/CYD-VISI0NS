# Radiance paired-image physical helper packet

This packet is an offline host-side installer and return path for the exact Radiance baseline/combined pair on the new CYD. No serial connection, upload, flash operation, source edit, or target rebuild has been performed while preparing it.

The candidate packages remain `HOLD_BUILD_EVIDENCE_ONLY`. The root operator runs this sequence under the existing owner authorization. The helper only sends one app image through the resident uploader into the currently inactive OTA slot. It has no full-flash, partition-table, bootloader, NVS, eFuse, clock-setting, or fingerprint-override path.

## Frozen inputs

| Variant | PlatformIO environment | App bytes | App SHA-256 | Manifest SHA-256 |
| --- | --- | ---: | --- | --- |
| Baseline A1/A2 | `cyd-serial-ota-pr-scenes-028-036` | 986,112 | `0a872f7e9834570918f663c272db0e4345fa6d390e96758b81a15217faea6f06` | `8c6c553e6fe4eab8e5aba0bcc158fd02af6e05bb32b3a3463bc57e3b3cfdb407` |
| Combined B1/B2 | `cyd-serial-ota-pr-scenes-radexact-combined` | 986,816 | `2203c13334caeb5328282ed577c32ba798d5d1550c914b6d849f0e00f121e27d` | `2ddf033885dd7ae30d11720fd602c0525ad50919a234331d0a26c02e333ec93b` |
| Return A6 | Source244 qualified app-only package | 986,112 | `a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da` | `322e5e2199ae74f768356f1f4cce8dc2d98fc843ea2ad6b8b5fe039ab8d1927a` |

The two Radiance variants share source commit `0b630a1f5b3614f489b61b36ed2f841cf809f811` and firmware-input tree `9b46c1921c5095f39b24d4eac64d9616be8eb378627faf84434e07327aafc185`; their exact environment, manifest bytes, and image SHA therefore remain separate admission keys. Physical uploads use the immutable copies at `experiments/voxel-worlds-003/evidence/radiance-exact-physical-20261208-001/packages/{baseline,combined}`. Their source admission still uses the matching checkout `C:\cyd-diviner\_radiance-exact-hotpath-20261208-001` and its unchanged `qualify.py`/`uploader.py`; this makes capture receipts name the same archived package paths. The return image is admitted through the main `CYD-VISI0NS-voxel-worlds-001` checkout's unchanged uploader.

The package manifest's `installation_images` entry at `0x10000` is the uploader's logical app entry. The actual OTA target is always the inactive slot from the resident's live HELLO and is checked as `0x10000` or `0x190000` for every stage.

The initial A6 receipt is pinned to `experiments/voxel-worlds-003/research/cyd-wanderer-intake-20261208-001/return-source244-001/receipt.json`, SHA-256 `107ccb1fa8692651605c01f70bf1638ea6db0c8c77957c88a87964d6a7bd658b`. Its retained first-frame test passed and its final snapshot has source244 selected/running VALID in App0 (`0x10000`). The live profile preflight checks MAC `b4:a6:4a:7a:fd:a8`, ESP32-D0WD-V3, 2 cores, 240 MHz, 4 MiB flash at 40 MHz, no PSRAM, 320×240 display at 40 MHz, touch-ready, clean marker, correct source/tree, selected/running VALID slot, and the expected active/inactive offsets.

## Offline review

From PowerShell:

```powershell
python C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\evidence\radiance-exact-physical-20261208-001\installer-return-001\radiance_pair.py plan
python -B -m unittest C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\evidence\radiance-exact-physical-20261208-001\installer-return-001\tests\test_radiance_pair.py -v
```

The plan checks the pinned checkout, exact manifest and app hashes, package metadata, and initial return receipt. It does not import PySerial or open COM28. The tests are offline admission and adverse-input checks.

## Owner-run sequence after review

The root operator runs these commands under the existing owner authorization when COM28 is available. Each install requires both `--physical --commit` and a stage/MAC/image confirmation token from `offline-plan.json`; it then reads status, requires the expected prior receipt and live slot/source/profile, validates receiver HELLO against the exact inactive offset and current source/tree, and uses the matching checkout's unchanged uploader and retained first-frame/VALID qualification. A fresh receipt directory is required per install.

1. Baseline A1 into App1 (`0x190000`) from the pinned A6 App0 receipt:

   ```powershell
   python C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\evidence\radiance-exact-physical-20261208-001\installer-return-001\radiance_pair.py run --stage baseline-a1 --physical --commit --port COM28 --out-dir C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\evidence\radiance-exact-physical-20261208-001\installer-return-001\receipts\baseline-a1-001 --confirm baseline-a1:b4a64a7afda8:0a872f7e
   ```

2. Combined B1 into App0 (`0x10000`) from the A1 receipt:

   ```powershell
   python C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\evidence\radiance-exact-physical-20261208-001\installer-return-001\radiance_pair.py run --stage combined-b1 --prior C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\evidence\radiance-exact-physical-20261208-001\installer-return-001\receipts\baseline-a1-001\receipt.json --physical --commit --port COM28 --out-dir C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\evidence\radiance-exact-physical-20261208-001\installer-return-001\receipts\combined-b1-001 --confirm combined-b1:b4a64a7afda8:2203c133
   ```

3. Run the existing B1/B2 measurement on the one combined installation. B2 is the same combined image and must not trigger another upload.

4. Baseline A2 into App1 (`0x190000`) from the combined B1 receipt:

   ```powershell
   python C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\evidence\radiance-exact-physical-20261208-001\installer-return-001\radiance_pair.py run --stage baseline-a2 --prior C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\evidence\radiance-exact-physical-20261208-001\installer-return-001\receipts\combined-b1-001\receipt.json --physical --commit --port COM28 --out-dir C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\evidence\radiance-exact-physical-20261208-001\installer-return-001\receipts\baseline-a2-001 --confirm baseline-a2:b4a64a7afda8:0a872f7e
   ```

5. Return the exact qualified A6 package to App0 from the A2 receipt. The main checkout's uploader admission is used for this last step:

   ```powershell
   python C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\evidence\radiance-exact-physical-20261208-001\installer-return-001\radiance_pair.py run --stage a6-return --prior C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\evidence\radiance-exact-physical-20261208-001\installer-return-001\receipts\baseline-a2-001\receipt.json --physical --commit --port COM28 --out-dir C:\cyd-diviner\CYD-VISI0NS-voxel-worlds-001\experiments\voxel-worlds-003\evidence\radiance-exact-physical-20261208-001\installer-return-001\receipts\a6-return-001 --confirm a6-return:b4a64a7afda8:a6bd72c4
   ```

## Limits and evidence meaning

The resident status/HELLO protocol reports running source commit and source-input tree, but does not report a full image SHA or distinguish two builds made from the same tree. The helper therefore pins each manifest and BIN hash before sending and binds the next step to the immediately preceding successful receipt, exact slot, source/tree and live profile. Keep the ordered sequence intact; a different install between steps invalidates the receipt chain.

Each app commit must emit the retained first-frame self-test PASS and report the new selected/running slot VALID. `offline-plan.json` is planning evidence only. A package HOLD label is not changed by an offline pass, and no physical outcome should be reported until the per-image receipt exists.
