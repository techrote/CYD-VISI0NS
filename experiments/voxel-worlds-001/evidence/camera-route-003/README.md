# Camera route 003 and Tidelock candidate

## Candidate build

This O2 application combines the seam-safe Rift route, bounded Cloudsea camera
recovery, and the three-preset Tidelock canyon scene. Lumenopolis retains the
accepted radius-29 boulevard route. The source commit is
`22734411d14cab52a85e0a2fe96e1881de8b1f8c`; the build uses the pinned classic
ESP32 toolchain at 240 MHz CPU and 40 MHz LCD SPI, with no overclocking or
PSRAM requirement.

| Artifact | Value |
|---|---|
| Application image | `firmware-o2.bin`, 543,392 bytes |
| SHA-256 | `195c41ad1a8392ce349feab6b105c72ef84f49d2ed5e2d1d7423d1b821e46f64` |
| Flash offset | `0x10000` |
| Static RAM | 40,732 / 327,680 bytes |
| Program flash | 543,021 / 3,145,728 bytes |
| Independent rebuild | Pass; all five firmware artifacts match byte-for-byte |

`package-manifest.json`, `resource-report.json`, and
`firmware-reproducibility.json` bind the image, platform packages and exact
rebuild. The install package is staged locally under
`out/voxel-worlds-003-package/` and admits an application-only write; the
bootloader and partition table are retained.

## Scene changes

- **The Amber Rift:** the camera follows the river's seam-periodic centerline
  and tangent at both altitude endpoints.
- **Cloudsea Archipelago:** altitude transitions ease by at most two world
  units per update; descent waits if it would enter blocking terrain, and
  blocked movement uses bounded recovery steps.
- **Lumenopolis:** the previously accepted city ring route is unchanged.
- **Tidelock:** Tidelock Chasm, Obsidian Fault and Amber Reach share the
  established 101,376-byte Arena and render at native 320×240 with no overlay.

The Tidelock centerline phase is checked against the firmware sine table by
`python render.py --check-embedded-centerline` from
[`prototype-canyon`](../../../voxel-worlds-002/prototype-canyon/). Its Python
preview remains a host-only guide; it is not an exact board screenshot or a
physical performance claim.

## Host evidence

[`camera-audit-003.md`](../../research/camera-audit-003.md) records the native
Release build and route cohorts: Rift at Y=0/1 and through the 128-cell seam;
Cloudsea at Y=0/1; and the unchanged city route at parameter extremes.
[`performance-roadmap-002.md`](../../research/performance-roadmap-002.md)
records the measured strip, parallel-span and transport results. The owner
confirmed the existing Lumenopolis route is spatially coherent.

## Physical status and next steps

**This candidate has not been installed or physically qualified yet.** The
currently installed candidate 002 remains the known-good firmware. Candidate
003 requires the mission CYD at COM28, MAC `b8:bb:11:82:b2:24`, in ROM download
mode. The guarded installer will verify identity, flash size and partition
table, save a private full-flash backup, then write and read back only the app
at `0x10000`. COM16 and COM27 remain untouched.

After boot, run the six-window `tidelock` capture plan with 96 samples per
window. It checks all three canyon presets with the display worker enabled,
comparing serial versus dual-core projection. Then repeat the existing
voxelworld plan for matched 96-frame Rift, Cloudsea and city results. Record
free heap, largest block, stacks, submitted pixels, p50/p95 interval, and
telemetry loss. Review the actual canyon and camera motion on the CYD before
calling any new scene physically accepted. The camera changes are not assumed
to be visually correct from host hashes alone.

The package disposition remains **DRAFT/HOLD** until installation, sustained
physical timing, and visual review are recorded.
