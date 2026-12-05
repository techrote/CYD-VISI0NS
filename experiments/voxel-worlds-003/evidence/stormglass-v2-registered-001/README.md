# Stormglass v2 registered image — physical record

This folder preserves the exact app-only payload used for the Stormglass v2
physical campaigns. The retained package is copied byte-for-byte from the
working `out/` package; the manifest and firmware SHA-256 are unchanged.

- Target: mission ESP32-2432S028R / ILI9341 CYD, MAC `b8:bb:11:82:b2:24`.
- App image SHA-256: `0d65a6a28662344d7052d944742bc15d22e73be358cf75c6ae69a24bf91ea132`.
- App length: 669,504 bytes; app offset: `0x10000`; OTA slot size: 1,572,864 bytes.
- Source commit: `1671aa12eabf3c48362a38bd02579a01575ad5e7` plus dirty source,
  identified by source-tree SHA-256
  `0ce3c10c0b5e04fa670dfd4504b71fa00b45d4f6a7b8e73fd951768e31bd7a51`.
- This is an experimental HOLD image. The retained package is evidence, not a
  general-purpose release installer.

The same image completed the window and stream physical matrices. See the
[window qualification](../voxel-scene-29fps-001/stormglass-v2-install-001/physical-qualification-001/PHYSICAL-RESULTS-001.md)
and [matched transport comparison](../voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/PHYSICAL-TRANSPORT-AB-001.md).
The selected post-campaign runtime setting was v2a with stream transport.

Package structure:

```text
ota-app-only/
  manifest.json
  README.md
  firmware/firmware.bin
```

`ota-app-only/manifest.json` retains the original package metadata and image
hash. `SHA256SUMS.txt` covers the archived files in this evidence directory.
