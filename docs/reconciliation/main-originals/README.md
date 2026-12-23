# Main original evidence recovered, 23 December 2026

The original packet is retained on Main in the unchanged donor checkout at
`a46a895efeae2d02a403dcf4ffd0883e4450b692`. [Manifest](manifest.json) inventories
each retained file with a relative evidence path, byte count and SHA-256, and
names the reviewed files published here. Bulky source capsules, executable
archives, firmware, raw UART, OTA/return receipts and private host paths remain
local. The isolated recovery workspace is `reconcile-main-20261223`; no network
share is required. Redacted JSON has both original and published hashes.

## Identity and fresh offline checks

- All seven original handoff records match the recovery manifest:
  [handoff checks](handoff-checks.json).
- All 50 entries in the original Worlds packet checksum file match:
  [packet checks](packet-hash-checks.json).
- Both frozen source archives match their archive hashes and all 209 compact /
  210 phase inputs. Source `3e421b287d07fcf4fbac6575c4233b4d7c53262a` is explicitly
  dirty; the two tree fingerprints remain separate. These are historical O3
  inputs, not the integrated #44 O2 build.
- Fresh execution of the exact shipped compact and phase Windows references
  reproduces all 64 recorded endpoints (32 per arm), including frame/state
  hashes and all 153,600 RGB565 bytes at every endpoint.
- Eight B/C/C/B install/return hashes match the campaign record. All eight
  fixed4/trace result files bind to the correct arm's manifest/app and mission
  board `b4:a6:4a:7a:fd:a8`. This validates retained records, not current hardware.
- Fresh raw UART replay exactly reproduces all eight Worlds result sets:
  24 cohorts / 2,304 intervals, with all recorded summaries unchanged. The 24
  actual B/C/C/B endpoints also pass fresh shipped-oracle replay, separately
  from the 64 earlier reference endpoint checks.
- All nine original Radiance PNG/raw pairs match their manifest. Fresh execution
  of shipped oracle `bea0bc79…142d2b` reproduces all nine endpoints in both
  compute modes: 18/18 frame/state/raw checks. Native selected kernels match the
  combined target flags; unrelated optional scene registrations differ.
- Fresh execution of the original Radiance ABBA aggregator reproduces the
  entire retained aggregate exactly: 51 cohorts / 4,896 intervals, zero native
  endpoint mismatches. This is replay of historical telemetry, not a new run.

[Fresh replay receipt](replay-20261223.json) is separate from the original
hardware reports. No serial session, new hardware timing, flashing, LCD capture
or present-day restore is claimed. The original Radiance aggregate, cohort CSV
and paired plot, and Worlds audit, independent review and cohort CSV are in
`records/`; the manifest pins each to its retained original.

## Representative original frames

These six native references supplement the historical atlas. Worlds images are
lossless decodes of the original step-504 RGB565 archive; Radiance PNGs are the
original frame files. They are not photographs or panel readbacks. The original
hardware evidence consists of software endpoint hashes and interval telemetry.
The two nine-scene proposals remain **UNBUILT / NOT-RUN**.

### expedition / preset 2 / step 504

![expedition native reference](frames/expedition-2-step504.png)

lossless RGB565 decode of original native reference; not a panel capture. Source [`3e421b287d07`](https://github.com/techrote/CYD-VISI0NS/commit/3e421b287d07fcf4fbac6575c4233b4d7c53262a); tree `e4bf87547eb00d336dc088415f75d0972de63a2f899cd119f9396022edc1fd09`. RGB565 SHA-256 `10eb094ef61e948faf16bcfb7eadf3c49ebca37c5ac0549a1bdb4a42751f1415`; PNG SHA-256 `2b1989f18fdec2191822660b61b6656d69a18af47cc176f9b0f106a5a72c734f`.

### renaissance / preset 0 / step 504

![renaissance native reference](frames/renaissance-0-step504.png)

lossless RGB565 decode of original native reference; not a panel capture. Source [`3e421b287d07`](https://github.com/techrote/CYD-VISI0NS/commit/3e421b287d07fcf4fbac6575c4233b4d7c53262a); tree `e4bf87547eb00d336dc088415f75d0972de63a2f899cd119f9396022edc1fd09`. RGB565 SHA-256 `539c2443c6132f21ac0fd9862cc0260bf9deb79336ced0e5706933cd70b81f80`; PNG SHA-256 `f5cffcedad86280366830a6fba6604de6d5e871c12b25856f970452e1047234a`.

### voxelworld / preset 2 / step 504

![voxelworld native reference](frames/voxelworld-2-step504.png)

lossless RGB565 decode of original native reference; not a panel capture. Source [`3e421b287d07`](https://github.com/techrote/CYD-VISI0NS/commit/3e421b287d07fcf4fbac6575c4233b4d7c53262a); tree `e4bf87547eb00d336dc088415f75d0972de63a2f899cd119f9396022edc1fd09`. RGB565 SHA-256 `571f09b99ed60c183af79d291a8bfa82e5b7b024696c8658999c9654f916f670`; PNG SHA-256 `feeb22cf43c33f0228317981454df9fd0d9c6558a609fc95eeba24db2772617b`.

### radiance-polar / preset 0 / step 126

![radiance-polar native reference](frames/radiance-polar-p0-pal2-s1380009040-f126.png)

original native host oracle; not panel capture; optional catalog differs from target. Source [`0b630a1f5b36`](https://github.com/techrote/CYD-VISI0NS/commit/0b630a1f5b3614f489b61b36ed2f841cf809f811); tree `9b46c1921c5095f39b24d4eac64d9616be8eb378627faf84434e07327aafc185`. RGB565 SHA-256 `dbecb83fedce7af2997f6f70bd799decf62bc4ce145bb9c7411ff3de14a8ff61`; PNG SHA-256 `79fa875e3f8e7a767f354953e80a4270a5472d570a6fe4559baadabe7fae7043`.

### radiance-nebula / preset 0 / step 126

![radiance-nebula native reference](frames/radiance-nebula-p0-pal2-s1380009038-f126.png)

original native host oracle; not panel capture; optional catalog differs from target. Source [`0b630a1f5b36`](https://github.com/techrote/CYD-VISI0NS/commit/0b630a1f5b3614f489b61b36ed2f841cf809f811); tree `9b46c1921c5095f39b24d4eac64d9616be8eb378627faf84434e07327aafc185`. RGB565 SHA-256 `4fe2eb3b8e32acece9ec3c0fb46f48a8c45ebab9e301c155934d704d3c92e517`; PNG SHA-256 `3a78b75bd303ef361b309a37f21a87c506f0a319fa3ab0c8f382eb904be80e5c`.

### radiance-expeditions / preset 0 / step 126

![radiance-expeditions native reference](frames/radiance-expeditions-p0-pal2-s1380009029-f126.png)

original native host oracle; not panel capture; optional catalog differs from target. Source [`0b630a1f5b36`](https://github.com/techrote/CYD-VISI0NS/commit/0b630a1f5b3614f489b61b36ed2f841cf809f811); tree `9b46c1921c5095f39b24d4eac64d9616be8eb378627faf84434e07327aafc185`. RGB565 SHA-256 `bc1659a3550973d84b8271d6b8694dc3f335b085920a917d3493df187bc00102`; PNG SHA-256 `d3310486798f30c9802c0cf96e9d96324fdf6e5ff9bf8727d0c555d1cd23f780`.
