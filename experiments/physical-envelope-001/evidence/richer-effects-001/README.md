# Richer effects comparison build 001

108 scenes:36 new demonstrations and72 preserved Claude HQ scenes. Firmware
uses native320×240RGB565, classic ESP32 at240MHz,40MHzLCD SPI, no text overlay
or framebuffer scaling. The working gallery defaults to stream16/PIPE1.

**Qualification state:** O2/O3 targets built; native correctness, sanitizer,
108-scene integration checks passed. O3 was installed on mission COM28 after
MAC`b8:bb:11:82:b2:24`matched. Esptool verified the application write. Physical
campaign captures are being collected; consult completed receipts and the
generated physical report before making target-pass claims.

O3 image SHA-256:
`084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`.
Static RAM49,416B; target flash585,877B of3,145,728B. Image file586,240B.
See[build-manifest.json](build-manifest.json),[flash log](flash-o3-001.log),
[exact source archive](source-inputs.zip) and[checks](checks/).

Full controls, comparison design and reproduction:
[RICHER-EFFECTS-001](../../RICHER-EFFECTS-001.md).

Host atlas and108native RGB565 references:
[lineup-host](lineup-host/README.md). These are host renders, not LCD captures.
Original pack IDs140..211 become36..107 in this isolated app. All72renderers
are unchanged and byte-exact against their original functions at ticks17/120.

The root bench tool captures contiguous10..600-frame windows, with raw samples
printed after measurement and final DMA drain. During this serial evidence
export the display can hold its final frame; that pause is diagnostic overhead,
excluded from service percentiles. The automatic gallery renders without that
sample export. Measurements are task service intervals, not panel cadence.

The previous qualified PFX app remains at
[retro-pfx-lowwork-002/firmware-o3.bin](../retro-pfx-lowwork-002/firmware-o3.bin)
for guarded restoration. New PFX kernel paths are serial selectable; no
additional flash is needed for generic/incumbent/new comparisons.
