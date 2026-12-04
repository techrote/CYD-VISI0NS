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

## Physical state

**Candidate 004 has not been installed or physically qualified.** The
mission CYD at COM28 remains on candidate 002. On installation, the guarded
tool will confirm MAC `b8:bb:11:82:b2:24`, verify flash and partition identity,
save a private full-flash backup outside the repository, then write and
read-back only this application at `0x10000`. No eFuse, bootloader or
partition-table write is admitted. COM16 and COM27 remain untouched.

After boot and read-only identity verification, capture:

```powershell
python tools/evaluate.py capture --port COM28 --expected-mac b8:bb:11:82:b2:24 `
  --expected-source fc94a4bf5f509d559140cfeb0292db1b50d0bd2b `
  --out experiments/voxel-worlds-001/evidence/camera-route-004/physical-tidelock-001 `
  --plan tidelock --samples 96
```

Then repeat the matched three-world route plan with `--plan voxelworld`. Both
plans use 96-frame windows. Capture output includes exact frame/state hashes,
heap and largest-block minima, stack high-water, submitted pixels,
p50/p95 timing and telemetry-drop counts. The Tidelock plan compares serial
and dual-core projection for all three presets with the measured 16-row,
parallel-span display path.

Record board startup memory and CPU/SPI clock, run a sustained scene tour,
inspect the canyon route and transition behavior on the actual LCD, and obtain
owner visual acceptance before claiming physical qualification. The current
disposition remains **DRAFT/HOLD**.
