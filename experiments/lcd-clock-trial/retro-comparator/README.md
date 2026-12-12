# Exact-donor Retro Catalog LCD comparator

**Draft / HOLD; software-only until first physical installation is approved.**
This is the side-by-side test for the original 32-FPS effects, not their
replacement with the [resident proxy effects](../evidence/com14-light-fx-dual-ab-20261212/).

- Authenticates [Retro Catalog Candidate #18's archived source](../../physical-envelope-001/evidence/retro-catalog-candidate-002/source-snapshot.zip)
  by SHA-256 before unpacking. Current integrated Retro dispatch/main have
  diverged from this snapshot, so neither is substituted. The dispatch and
  every effect file are extracted and kept byte-for-byte. Only the firmware
  harness, pinned build configuration and generated source identity are
  altered. The transport keeps the original 16-row RGB565, single-window,
  cross-frame DMA PIPE1; the effect math and resolution are unchanged.
- Same selectable worker in both 40 and 80 MHz trials. With CORE 0, original
  serial row synthesis stays on the ESP32's loop core. CORE 1 divides each
  tile into disjoint halves with one pinned worker on core 0 and a completion
  barrier before byte-swapping or DMA. Hardware SPI and its owner stay
  on the original path.
- Exact authenticated catalog cases: `aurora-sweep` (017),
  `retro32-shattered-halo` (133) and `retro32-redshift` (135). HQ #191
  belongs to a **different** archived image and is deliberately not in this
  comparator. `BENCHONE` also accepts the other retained catalog IDs.
- Starts at 40 MHz, with 4 MHz GRAM readback. Three full reference patterns
  must match before three 80 MHz temporary write checks. A final 40 MHz
  pattern must match before an 80 MHz lease can be requested. An individual
  lease is 90 seconds; clock changes always drain/close DMA first. Long
  bulk benchmark commands are refused during a lease. If a bounded cohort
  outlives its lease it is discarded, not reported as matched.

## Build

Run this on a clean source checkout using the normal pinned CYD toolchain.
Output directory must not exist and must be outside the Git checkout.

~~~sh
python3 tools/prepare_retro_lcd_trial.py /tmp/retro-comparator
pio run -d /tmp/retro-comparator -e cyd-retro-lcd-trial
g++ -O3 -std=c++17 -pthread -DVLAB_RETRO_CATALOG=1 -I/tmp/retro-comparator/src \
  experiments/lcd-clock-trial/retro-comparator/test_row_split.cpp \
  /tmp/retro-comparator/src/{retro_showcase_dispatch,retro24_fields,retro24_masks,retro30_pack,retro18_pack,retro26_pack,retro32_pack}.cpp \
  -o /tmp/retro-split-check && /tmp/retro-split-check
~~~

Use only `firmware.bin` as an app-only artifact. Child build files
(bootloader/partition image, seed) are not installable parts of this assay.

## Proposed COM14 activation and return

1. Do not use the old 3 MiB raw Retro image, write fixed flash addresses by
   hand, or touch the existing partition table. At the confirmed checkout
   app1 (0x150000) held resident `31d39fd`, the running and selected VALID
   app. app0 (0x10000), the 0x140000-byte inactive slot, held the prior
   resident baseline. Confirm its exact app-only archive before writing
   anything. Stage the source-bound comparator against the actual inactive
   slot with the guarded resident uploader. Only explicitly approved
   COMMIT selects it and software-restarts; **no ROM BOOT mode is required**
   for that resident transfer. First-boot qualification checks the still
   untouched app1's exact app SHA-256 and a 40 MHz full GRAM pattern before
   confirming the image; failed first boot rolls back to valid app1.
2. On the comparator's serial console (115200, DTR/RTS disabled after startup),
   require `RETRO_OTA_SELFTEST,PASS` and issue `RESIDENT CHECK` first. Verify
   `LCD STATUS` shows 40 MHz, 16 rows, stream, PIPE1 and dual rows off. Run
   `LCD PROBE`; examine the exact result before advancing.
3. For each candidate, run `CORE 0`, `BENCHONE retro32-shattered-halo` at 40,
   `LCD 80`, same bounded benchmark, then `LCD 40` and repeat. Repeat with
   `CORE 1`, and then the other two scenes. Start every cohort from the same
   legacy animation ticks and identical transport settings. Retain p50/p95
   and exactness receipts; all mode/clock outputs must match the old serial
   frame-17 software oracle. The comparator preserves the historical timing
   method so this measures frame service, not optical LCD refresh. Watch
   for panel glitches without touching the display during the timed windows.
4. Use `LCD 40`, then `RESIDENT RESTORE` to software-reboot into the exact
   original app. This selects the other slot only if its partition geometry,
   VALID state, and SHA-256 over all 933,328 app bytes match resident
   `31d39fd`. It updates boot selection only; the resident app bytes, fixed
   partition table and NVS are untouched. A general `upload 1` inside the
   comparator is rejected to protect the sole remaining rollback image from
   an inactive-slot write. The resident uploader is available unchanged
   after returning, and can stage an exact app0 backup to app0 if authorized.

Do not infer physical qualification from host RGB565 checks or a build.
Hardware validation, condition-by-condition FPS, panel image and hardware
rollback/return on this candidate remain **NOT RUN**.
