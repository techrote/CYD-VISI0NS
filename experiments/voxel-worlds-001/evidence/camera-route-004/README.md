# Camera route 004 and Tidelock candidate

## Exact build

Candidate 004 contains the three-preset Tidelock scene, seam-safe Rift travel,
Cloudsea altitude recovery, and the low-end Rift eye-height correction. The
accepted Lumenopolis ring route is unchanged. Candidate 003 remains preserved
as a separate uninstalled package; candidate 004 raises the minimum Rift eye
above the river surface while leaving the Y=1 eye unchanged.

| Artifact | Value |
|---|---|
| Source commit | `fc94a4bf5f509d559140cfeb0292db1b50d0bd2b` |
| Optimization / clock | O2; 240 MHz CPU / 40 MHz LCD SPI |
| Application image | `firmware-o2.bin`, 543,440 bytes |
| SHA-256 | `af1cab167a2faf3abeb3e1fbe6d6e0829e07a89233f3d65346ec5f70df5836c3` |
| Flash offset | `0x10000` |
| Static RAM | 40,732 / 327,680 bytes |
| Program flash | 543,077 / 3,145,728 bytes |
| Independent rebuild | Pass; all five firmware artifacts byte-identical |
| Arena | 101,376 bytes; no PSRAM |

The package manifest, resource report, and independent rebuild receipt are
included here. The verified installer package is staged under the ignored
local path `out/voxel-worlds-004-package/`; it admits an app-only write and
retains the installed bootloader and partition table.

## Native camera review

[`camera-audit-004.md`](../../research/camera-audit-004.md) documents the
Rift eye mapping and exact host cohorts. These are native 320×240 C++ renders,
not screenshots from the CYD.

![Rift at water-skimming Y=0 on startup](rift-y0-start-host.png)

![Rift after 180 frames at Y=0](rift-y0-frame180-host.png)

![Default Y=0.5 canyon view after 180 frames](rift-default-frame180-host.png)

![Y=1 canyon view after 180 frames](rift-y1-frame180-host.png)

Y=0 deliberately skims the river surface: the first frame is dominated by
water, while the route opens into a clear canyon corridor as it advances. The
default boot parameter remains Y=0.5.

## Physical install and capture

Candidate 004 was installed on the mission CYD at COM28 on 2026-12-04 after
the guarded installer matched MAC `b8:bb:11:82:b2:24`, verified the 4 MiB
flash and partition table, and made a full 4 MiB backup. The backup SHA-256 is
`c51fff20e139e7bbcb169e8395421105a85b5ebf5b2d756694d70a6f67f0ba32`; the
private backup remains under the ignored `out/voxel-worlds-004-install/`
folder and is not part of the repository. The installer wrote only the app
image at `0x10000`; both esptool write hash and read-back verification passed.
No eFuse, bootloader or partition-table write was admitted. COM16 and COM27
were untouched.

The 2026-12-04 physical captures each completed six 96-frame windows with
`PASS` status and no incomplete windows. Reproduce them with:

```powershell
python tools/evaluate.py capture --port COM28 --expected-mac b8:bb:11:82:b2:24 `
  --expected-source fc94a4bf5f509d559140cfeb0292db1b50d0bd2b `
  --out experiments/voxel-worlds-001/evidence/camera-route-004/physical-tidelock-001 `
  --plan tidelock --samples 96

python tools/evaluate.py capture --port COM28 --expected-mac b8:bb:11:82:b2:24 `
  --expected-source fc94a4bf5f509d559140cfeb0292db1b50d0bd2b `
  --out experiments/voxel-worlds-001/evidence/camera-route-004/physical-voxelworld-001 `
  --plan voxelworld --samples 96
```

The two plans deliberately retain their configured display paths: Tidelock
uses 16-row strips with parallel-span rendering; the three existing voxel
worlds use 8-row strips with serial-span rendering. They are useful separate
qualification cohorts, not a direct row-for-row comparison. Every window
submitted the expected 7,372,800 full-screen pixels. Minimum free heap was
129,756 bytes for Tidelock and 129,744 bytes for voxelworld, with an 86,004
byte largest block in both cohorts. The detailed timing, stack, frame/state
hash and CPU-tick data are in the raw capture files and
[`physical-qualification-004.md`](../../research/physical-qualification-004.md).

All benchmark windows passed, but the software completion and accepted-pixel
measurements do not verify panel scanout or visual output. The lower Tidelock
camera route and new presets still need owner review on the LCD. The PR remains
**DRAFT/HOLD**.
