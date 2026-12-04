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
included. On 2026-12-04, the image was installed on the mission CYD at COM28
after confirming MAC `b8:bb:11:82:b2:24`, 4 MiB flash, and a matching
partition table. Only the application at `0x10000` was written. The write-time
hash and a separate flash readback verification both passed. The private full
flash backup is kept outside the repository; its SHA-256 is recorded in
`physical-installation.json`.

The app booted with source `8230fe14ee64`, `ready=true`, 240 MHz CPU, 40 MHz
LCD SPI, and the full 101,376-byte Arena. The largest free heap block remained
86,004 bytes. The raw read-only boot status is retained as
`physical-boot-status.raw.log`.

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

## Physical qualification

Two repeat campaigns passed, each with six 96-frame windows: serial and
dual-core compute for all three worlds. The image hashes matched exactly
between serial and compute for every preset, and no telemetry records were
dropped. The second campaign reproduced median frame intervals within 23 µs.
Raw serial logs, individual samples and analysis summaries are in
`physical-campaign-001/` and `physical-campaign-002/`.

| World | Serial FPS | Compute FPS | Serial / compute median interval | Serial / compute p95 interval |
|---|---:|---:|---:|---:|
| Cloudsea Archipelago | 17.20 | 19.61 | 58.024 / 51.005 ms | 59.009 / 51.082 ms |
| The Amber Rift | 14.93 | 18.87 | 67.000 / 53.000 ms | 67.089 / 53.062 ms |
| Lumenopolis | 17.89 | 21.00 | 56.004 / 47.922 ms | 56.187 / 48.104 ms |

Compute reduced the median simulation time from 16.435 to 9.410 ms in
Cloudsea, 30.394 to 16.559 ms in the Rift, and 19.302 to 10.958 ms in
Lumenopolis. It improved displayed throughput by 14–27%; panel presentation
and transfer remain a large part of total frame time, so none of the worlds
reached 24 FPS in this full-screen workload.

The minimum free heap during the campaigns was 129,760 bytes and the minimum
largest block was 86,004 bytes. The scene uses its full 101,376-byte Arena;
the compute worker high-water mark was 3,500 bytes. The owner reviewed the
running CYD and confirmed that the revised route looks spatially coherent.
These software timings do not replace an LCD GRAM readback or
contact-to-photon measurement.

## Display pipeline experiments

An 18-window strip sweep compared 4, 8 and 16 rows with serial and compute
projection. The firmware reserves two 16-row DMA buffers even when configured
for 8 rows, so the row-size change did not add heap use. Four-row strips
regressed across all worlds; sixteen rows reduced submissions from 30 to 15
and gave a small gain without changing the image:

| World | Compute FPS at 4 / 8 / 16 rows | Median interval at 8 / 16 rows |
|---|---:|---:|
| Cloudsea Archipelago | 18.87 / 19.61 / 19.62 | 51.003 / 51.000 ms |
| The Amber Rift | 18.52 / 18.87 / 18.87 | 53.000 / 53.000 ms |
| Lumenopolis | 20.67 / 20.99 / 21.25 | 47.946 / 47.028 ms |

Two repeated six-window experiments compared serial RGB565 span expansion
with `parallel=1`, using `compute=1` and 16-row strips. Results were stable to
about 1 µs for median intervals. Cloudsea gained 9.5%, from 19.62 to 21.48
FPS, as median raster time fell from 25.727 to 14.082 ms. The Rift's raster
time fell from 9.349 to 4.975 ms and Lumenopolis from 9.326 to 4.960 ms, but
their displayed FPS barely changed because their update or panel phases still
dominate. All serial and parallel frame/state hashes matched exactly. Heap
minimum was 129,748 bytes and the worker stack high-water mark was 3,500 bytes.

A pair of complete six-window window-versus-stream sweeps used the best
measured CPU settings (`compute=1`, `parallel=1`, 16 rows). Stream gains were
small but repeatable, with its per-frame submission time about 0.5 ms lower:

| World | Window → stream FPS, sweep 001 | Window → stream FPS, sweep 003 | Submit p50 window → stream, sweep 003 |
|---|---:|---:|---:|
| Cloudsea Archipelago | 21.55 → 21.74 | 21.49 → 21.74 | 3.238 → 2.680 ms |
| The Amber Rift | 18.97 → 19.23 | 18.97 → 19.23 | 3.212 → 2.673 ms |
| Lumenopolis | 21.28 → 21.50 | 21.28 → 21.50 | 3.263 → 2.683 ms |

Median intervals for sweep 003 were 46.976 → 46.004 ms in Cloudsea,
52.994 → 52.001 ms in the Rift and 47.007 → 46.817 ms in Lumenopolis.
Both transports still submitted all 76,800 RGB565 pixels per frame; stream
sets the address window once and does not reduce the SPI payload. Frame and
state hashes matched exactly in all six window/stream pairs in both complete
sweeps. A separate repeat capture (sweep 002) was aborted at sample 22 of its
second window after one malformed serial JSON record; the raw log and partial
analysis are retained and are not counted as a repeat pass.

Across the best observed quality-preserving settings, peak throughput was
21.74 FPS for Cloudsea, 19.23 for the Rift and 21.50 for Lumenopolis. None
reached 24 FPS. The most promising remaining software work is reducing voxel
projection time while retaining exact output; the near-35 ms full-screen
presentation floor limits what CPU-only changes can recover. Raw captures and
summaries for the strip, parallel and transport sweeps, including the failed
partial sweep, are retained in their respective `physical-*-sweep-*`
directories.

The prior candidate 001 physical baseline is documented in
[`../physical-compact-001/README.md`](../physical-compact-001/README.md).
