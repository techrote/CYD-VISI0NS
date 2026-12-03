# Richer effects comparison build 001

108 scenes: 36 new demonstrations and 72 preserved Claude HQ scenes. Firmware
uses native 320×240 RGB565, classic ESP32 at 240 MHz, 40 MHz LCD SPI, no text overlay
or framebuffer scaling. The working gallery defaults to stream16/PIPE1.

**Qualification state:** O2/O3 targets built; native correctness, sanitizer,
108-scene integration checks passed. O3 was installed on mission COM28 after
MAC `b8:bb:11:82:b2:24` matched. Esptool verified the application write. The
108-scene baseline screen and both PFX comparison cohorts are complete. Consult
the [physical results](PHYSICAL-RESULTS-001.md) and completed raw capture receipts
for each measured target pass or miss. Longer qualification is a separate stage.

The subsequent SRAM comparison is retained separately in
[candidate 002](../richer-effects-002/README.md). This package preserves candidate
001's binary, source archive, references, and baseline measurements.

O3 image SHA-256:
`084e5fcb9af41ba1bd23cbdf9cfb356ca4e414342cf0a16e67f830a12d8fe13d`.
Static RAM: 49,416 B; target flash: 585,877 B of 3,145,728 B. Image file: 586,240 B.
See [build-manifest.json](build-manifest.json), [flash log](flash-o3-001.log),
[exact source archive](source-inputs.zip), and [checks](checks/).

Full controls, comparison design and reproduction:
[RICHER-EFFECTS-001](../../RICHER-EFFECTS-001.md).

Host atlas and 108 native RGB565 references:
[lineup-host](lineup-host/README.md). These are host renders, not LCD captures.
Original pack IDs 140..211 become 36..107 in this isolated app. All 72 renderers
are unchanged and byte-exact against their original functions at ticks 17/120.

The root bench tool captures contiguous 10..600-frame windows, with raw samples
printed after measurement and final DMA drain. During this serial evidence
export the display can hold its final frame; that pause is diagnostic overhead,
excluded from service percentiles. The automatic gallery renders without that
sample export. Measurements are task service intervals, not panel cadence.

The previous qualified PFX app remains at
[retro-pfx-lowwork-002/firmware-o3.bin](../retro-pfx-lowwork-002/firmware-o3.bin)
for guarded restoration. New PFX kernel paths are serial selectable; no
additional flash is needed for generic/incumbent/new comparisons.
