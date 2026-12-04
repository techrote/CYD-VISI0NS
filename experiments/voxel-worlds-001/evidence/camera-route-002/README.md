# City camera route candidate 002

This is the corrected inner-ring camera candidate for Lumenopolis. It follows a
10-cell civic boulevard at radius 29 around the central spire and looks along
its tangent. The city eye is 75 world units high at default `Y=0.5`; `X`
controls orbital pace from 16 to 32 phase units per frame. Collision remains a
height-aware safety check. The route requires no additional scene Arena.

## Firmware provenance

| Item | Value |
|---|---|
| Source commit | `8230fe14ee64f8f71447dedc64145faad7d25c5c` |
| Build | PlatformIO `cyd`, O2, classic ESP32, 240 MHz, 40 MHz LCD SPI |
| Firmware image | `firmware-o2.bin`, 533,440 bytes |
| SHA-256 | `184d3d0df8cea22dd19cb9135c4e08f82d56868e78b4d87d8b7dcd0118ffaf38` |
| Application offset | `0x10000` |
| Static RAM | 40,732 / 327,680 bytes |
| Program flash use | 533,077 / 3,145,728 bytes |
| Independent rebuild | Pass; all five firmware artifacts match byte-for-byte |

`candidate-manifest.json` binds the image and physical status. The independent
rebuild receipt, packaged resource report and full package manifest are
included. The application image is prepared for app-only installation. No
write has been made with this candidate yet; the currently installed compact
image remains in place pending MAC verification and hardware qualification.

## Native route evidence

`native-route-4000.csv` contains the raw 4,000-sample host run at seed
`1464816204`, palette 0, `X=0.5`, `Y=0.5`, with no warm-up. All 4,000 frame
hashes are unique and the longest run of adjacent identical frames is one.
Serial and dual-core projection match exactly at frame 4,000
(`acac57e91169d95d`, state `14d6f1db02f5a0ca`). `X=0` and `X=1` also produce
different 4,000-frame camera states. This is native software evidence only;
the host run does not measure LCD transfer, device cadence, SRAM fragmentation,
or visible image quality on the CYD.

![Native 320×240 Lumenopolis camera preview after 4,000 frames](../../previews/lumenopolis-street-camera-4000.png)

## Physical work still required

The firmware is built and byte-reproducible, but this route has not yet been
installed. On COM28, verify MAC `b8:bb:11:82:b2:24`, verify the existing
partition table, preserve the current private backup, then write only
`firmware-o2.bin` at `0x10000`. After boot, confirm Arena allocation, select
`voxelworld` preset 2 with palette 0, HUD off and no FPS cap, compare serial and
dual-core 96-frame trials, and capture a physical screen readback. Record the
camera appearance, any stalls, frame cadence and allocator status before
changing the route again.

The prior candidate 001 physical baseline is documented in
[`../physical-compact-001/README.md`](../physical-compact-001/README.md).
