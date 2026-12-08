# CYD-WANDERER intake and isolated qualification

Date: 2026-12-08

## Recommendation

Use `techrote/CYD-WANDERER` as a candidate source of scene/steering experiments, not as a ready-to-flash image for the fresh COM28 CYD. The reproducible source base is CYD-VISI0NS `8a5cab55e814993361ba0aa3724746eacaa110a4`, plus one explicit WANDERER overlay. The newest useful candidate for independent WANDERER work is the unPR'd Amber Rift side-canyon experiment at `69d3be9dae2cb960f6c99d2cdbf5acb4e69e5f3e`; it passes the documented native world witness and builds on the pinned classic ESP32 target here. It is not yet a qualified COM28 install.

For COM28 iteration, keep the current serial OTA/updater and dual-slot partition contract. In an isolated source worktree I added only a local env named `cyd-serial-ota-wanderer-rift`, inheriting `env:cyd-serial-ota-experimental` and adding the WANDERER/rift build flags. It compiles and fits its 1.5 MiB OTA slot. That is a viable **build recipe to rebase/recheck against the frozen current 244 source**, not permission or a package for COM28. Do not flash the stock/single-slot WANDERER env or one of the archived app-only binaries on the new board.

## Repository and source/head matrix

| Item | Exact commit/state | Review |
| --- | --- | --- |
| WANDERER `main` | `c6e517f8e944f3591f6745862ce76149a28e50f5` (`2026-12-06`) | Standalone early renderer and project history; README treats the unmodified VISI0NS native renderer as the newer direction. |
| Open PR #1 head (`feature/course-steering-005`) | `32f692c7a0603531149393045bf985794d2f3ec7` (`2026-12-06`) | Draft, open, base is main, 13 commits ahead/0 behind at intake. Body is stale: says 005/006 only, while the head also carries 007/008/010 artifacts. Patch candidates in this head are still artifacts based on VISI0NS `8a5cab55…`; the head is not a ready source integration branch. |
| Separate Amber Rift experiment | `69d3be9dae2cb960f6c99d2cdbf5acb4e69e5f3e` (`2026-12-06`) | No PR. Includes prior WANDERER records plus `amber-rift-chasms`, `amber-rift-throttle`, and `amber-rift-throttle-tuned`. For the first physical WANDERER test, select only the side-chasms overlay on top of the 008 steering overlay; do not stack the independent throttle experiments. |
| Pinned VISI0NS base used by these device records | `8a5cab55e814993361ba0aa3724746eacaa110a4` (`2026-12-05`) | Clean base named by PR/experiment README files. Both chosen overlays apply cleanly to it. Current root source `244frozenab` is newer/different; no claim that the old patches apply unchanged there. |
| Frozen current root source | `244frozenab` per owner task | Untouched. The old remote `lab29` branch, now at `7ef…` with Prism updates, was not merged, copied over, or used as the test base. |

Connected GitHub review found no open issues, no CI/workflow files, and no GitHub status checks on the reviewed heads. A local `C:\cyd-diviner\CYD-WANDERER` was absent, so the work was materialized under `C:\cyd-diviner\reviews\cyd-wanderer-intake-20261208-001`; no remote refs or comments were changed.

## Build target and compatibility facts

- All selected device overlays target the classic ESP32 `esp32dev`: Espressif32 PlatformIO platform `7.1.3`, Arduino framework `4.20017.260907+sha.dcc1105b`, Xtensa GCC `8.4.0+2021r2-patch5`, 240 MHz, 40 MHz flash, DIO, 4 MiB flash, 320x240 ILI9341 CYD, no PSRAM dependency. The tested app links LovyanGFX `1.2.32` and XPT2046 at commit `d57f64c8b5f2bc5b8d10d121550806eeff7b06d9`.
- WANDERER's regular `cyd-wanderer` and `cyd-wanderer-rift-chasms` extend `env:cyd`. The pinned base `partitions.csv` has one 0x300000 app partition at 0x10000 and SPIFFS; it is not the dual-app resident OTA layout. The source's explicit `cyd-serial-ota-experimental` environment selects `experiments/voxel-worlds-003/serial-ota-prototype/partitions-dual-ota.csv`: app0 `0x10000/0x180000`, app1 `0x190000/0x180000`, SPIFFS `0x310000/0x0F0000`.
- Local optional bridge inherits the serial-OTA experimental env and adds only `VISIONS_WANDERER=1` and `VISIONS_RIFT_SIDE_CHASMS=1`. The existing OTA/updater source and table were not modified. On pinned 8a the resulting binary is 710,928 bytes, below a 1,572,864-byte app slot. This compile confirms code/slot-size compatibility only. It does not prove the current COM28 partition table, source244 app, loader policy, MAC authorization, OTA self-test, or physical runtime behavior.
- WANDERER's standalone `src/board.h` uses LCD SPI2 SCLK14/MOSI13/MISO12/DC2/CS15/backlight21, touch CS33 and VSPI 25/39/32, native 320x240. Its main loop uses an internal-DMA 320x8 RGB565 strip (5,120 bytes), not PSRAM. This standalone source is older and is not what the chosen source overlays build.

## Isolated native/build results

The isolated builds were made from three detached local worktrees at VISI0NS `8a5cab55…`. No source in the frozen root worktree was edited. PlatformIO 6.2.0 and MSVC 19.38 were used. Output images remain in the review directory; they were not flashed.

| Candidate | Exact overlay sequence / command | Result |
| --- | --- | --- |
| PR #1 WANDERER 010 forest candidate | `forest-010.patch` only, from PR head `32f692c7…`; `pio run -e cyd-wanderer` | PASS. Binary 702,800 bytes, SHA-256 `befcb352c6ee24bbc8f4cbc15e8745793ddac205ea92cefab3656e37647d5145`. PIO reported 702,429 bytes text/data and 40,796 bytes RAM. |
| Amber Rift #55 | Apply `wanderer-008/stock-heading-trials.patch`, then `amber-rift-chasms/rift-chasms.patch`, both from `69d3be9…`; `pio run -e cyd-wanderer-rift-chasms` | PASS. Binary 702,768 bytes, SHA-256 `ee3145d78fa941d15e0b8fa7c49e268e55e3da546c996cf4a4c3c274eb5c598f`. PIO reported 702,405 bytes text/data and 40,796 bytes RAM. |
| Local OTA bridge prototype | Same 008 + rift overlay, plus isolated `cyd-serial-ota-wanderer-rift` env extending `cyd-serial-ota-experimental`; `pio run -e cyd-serial-ota-wanderer-rift` | PASS. Binary 710,928 bytes, SHA-256 `b3d1c6150de5d8d716b009e31b24fcef4c80c5b12e6b45f55769395fc16fe4f2`. PIO reported 710,561 bytes text/data (45.2% of one 0x180000 slot) and 42,292 bytes RAM. Only the isolated review worktree has this new env. |

The published WANDERER 010 and Amber Rift binaries have the same lengths as our independent builds but different SHA-256 values (`c242db83…` and `11457d72…`). Byte comparison found only a 32-byte difference at offset 176 and the final 33-byte image checksum: all other bytes matched. The ESP app embeds the VISI0NS source-tree fingerprint; this Windows worktree has a different fingerprint despite the same pinned commit/overlay. Use the local build hash if qualifying this rebuild and keep each binary with its own source-tree identity. Do not substitute one binary for another based only on matching length.

Exact native reproduction commands used (the commands run against the isolated paths above):

```powershell
# Amber Rift witness: from native-rift, after prepare-witness.py generated
# worlds_probe.inc and registry-subset.cpp there.
python prepare-witness.py C:\cyd-diviner\reviews\cyd-wanderer-intake-20261208-001\exp-amber-rift
cl /nologo /std:c++17 /EHsc /O2 /DVISIONS_RIFT_SIDE_CHASMS=1 /I C:\cyd-diviner\reviews\cyd-wanderer-intake-20261208-001\exp-amber-rift\include witness.cpp registry-subset.cpp C:\cyd-diviner\reviews\cyd-wanderer-intake-20261208-001\exp-amber-rift\src\population\sine.cpp C:\cyd-diviner\reviews\cyd-wanderer-intake-20261208-001\exp-amber-rift\src\kernels\sine_table.cpp C:\cyd-diviner\reviews\cyd-wanderer-intake-20261208-001\exp-amber-rift\src\app\palette.cpp /Fe:rift-witness.exe
.\rift-witness.exe

# Forest-010 witness: from native-010. canopy008_factory.cpp defines
# makeCanopyVoxel008 and includes the canopy source from the isolated 8a+008 tree.
cl /nologo /std:c++17 /EHsc /O2 /DVISIONS_WANDERER=1 /I C:\cyd-diviner\reviews\cyd-wanderer-intake-20261208-001\pr1-wanderer-010\include /I C:\cyd-diviner\reviews\cyd-wanderer-intake-20261208-001\exp-amber-rift\src\population witness.cpp canopy008_factory.cpp C:\cyd-diviner\reviews\cyd-wanderer-intake-20261208-001\pr1-wanderer-010\src\population\canopy_voxel.cpp C:\cyd-diviner\reviews\cyd-wanderer-intake-20261208-001\pr1-wanderer-010\src\population\sine.cpp C:\cyd-diviner\reviews\cyd-wanderer-intake-20261208-001\pr1-wanderer-010\src\kernels\sine_table.cpp /Fe:010-witness.exe
.\010-witness.exe
```

Both compiler invocations were run after `call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"`; MSVC was version 19.38.33145. The PlatformIO build commands in the result table were run unchanged from their corresponding worktree directories.
Native witnesses both passed:

- Amber Rift host witness: 64 seeds, six side mouths/seed, all 3,496–4,191 new passable cells connected, river core preserved, arena remains 101,376 bytes; canonical 6-step steering enters with held heading while stock stops. Reproduction files are in `native-rift/` and use the checked-in `prepare-witness.py` plus `cl /std:c++17` against the patched tree.
- Forest 010 host witness: 12 exact stock comparisons, terrain heights unchanged, 429 dry-floor replacements with other materials preserved, half-speed ratio 50.00%, heading retained after release, sky rows uniform. The WANDERER witness source expects a `makeCanopyVoxel008` factory not present in the 010-only patch; the isolated harness supplied that baseline by compiling the 008 canopy overlay from the separate 8a+008 test worktree with the factory renamed. No root code change was needed.

## Candidate test sequence and exact commands

For a reproducible local candidate, clone/fetch these pinned repos and keep changes in an isolated worktree. On the approved test base, apply exactly one overlay chain:

```powershell
# Amber Rift device candidate, pinned old source base
$base = '8a5cab55e814993361ba0aa3724746eacaa110a4'
git worktree add --detach ..\wanderer-rift $base
git -C ..\wanderer-rift apply ..\CYD-WANDERER\wanderer-008\stock-heading-trials.patch
git -C ..\wanderer-rift apply ..\CYD-WANDERER\amber-rift-chasms\rift-chasms.patch
pio run -e cyd-wanderer-rift-chasms
```

For resident OTA in an isolated current-source onboarding branch, add an env which extends the already-qualified dual-slot serial-OTA env and carries the WANDERER/rift flags, then check its effective partition CSV and size before preparing any board-bound package. Do not reset the default environment or modify the updater. Rebase/apply the patch only after checking the exact diff against root `244frozenab`; the overlay files were made for 8a and need explicit compatibility review.

## Physical qualification gate for COM28

Only the hardware owner should operate COM28. After the root's baseline/onboarding record confirms the new MAC `b4:a6:4a:7a:fd:a8`, exact source/build identity, actual dual-slot partition table and loader status, and `ota_self_test: PASS/VALID`, qualify a WANDERER candidate in this order:

1. Use a newly rebuilt **current-source** OTA candidate bound to the observed new MAC and the active slot/table; retain the exact previous known-good OTA target as rollback. Never write a full image or partition map as part of routine scene iteration.
2. Confirm boot reports exact identity and `ready`, renderer/touch initialization, 4 MiB/classic ESP32 profile, 240 MHz, and no PSRAM dependence. Keep the WANDERER/VOXEL app as the application payload; do not install the stock WANDERER env.
3. Smoke-test #55 from the documented reference seed `1464816204`: menu isolation, scene entry/exit, travel start/stop, left/right physical touch, center reverse, release/heading hold, boundary wall stop/slide, and return to the menu. Serial-injected steering is not a substitute for the physical touchscreen check.
4. Capture raw loader/boot status and touch input events. Record visual owner acceptance separately. Only afterward collect matched cadence windows in stationary and moving states, with touch test inputs identified as physical or injected. Compare within COM28; make no performance transfer claim from COM9/13/14 or claim a new-board FPS result from these software builds.
5. Run the loader's normal pending-slot self-test/acceptance and rollback check only under the root's approved migration protocol. This report does not grant install authority.

The existing WANDERER records belong to other boards: COM13 MAC suffix `da:40`, COM14 MAC `b4:a6:4a:7c:15:b4`, COM9 earlier standalone work. None matches COM28 `b4:a6:4a:7a:fd:a8`. Historical physical evidence is useful context, not new-board qualification: #010 reports COM14 23.58–24.08 FPS with steering stimulus through the normal app handler via serial diagnostic, not physical-touch latency; #55 reports COM14 straight-travel windows 20.409–20.808 FPS with no injected touch. Neither is a COM28 performance claim or a guarantee for turning/exploration.

## Collaboration and blockers

- Treat PR #1 as a draft evidence/patch bundle until its head list, body, base SHA, and source integration are reconciled. It is 13 commits ahead and contains 005/006/007/008/010; do not assume the PR body describes the complete head. Use separate patch stacks per candidate, no cross-stack cherry-picks.
- Compare Amber Rift to the nearest independent candidate with matched scene, seed, camera, steering state, and measurement window. At the code level, 008 steering is inherited; the #55 terrain pass is the only new visual change. Qualify the fork first, then consider throttle variants separately so map and input changes remain attributable.
- No remote comments, pushes, flashing, serial sessions, or hardware access were performed. No CI result exists. Physical touchscreen behavior and current-source244 rebasing remain unqualified.
- WANDERER contains no `LICENSE`, `AGENTS.md`, or `docs/PROVENANCE.md` in the reviewed heads; source refers to that missing provenance path. CYD-VISI0NS has `LICENSE_STATUS.md` documenting the absence of a blanket public license for its source. Internal/private qualification is allowed by task direction; preserve source/dependency attribution and do not imply public redistribution permission.

## Isolated review artifacts

- Root: `C:\cyd-diviner\reviews\cyd-wanderer-intake-20261208-001`
- PR #1 / 010 test worktree: `pr1-wanderer-010`
- Amber Rift app-only test worktree: `exp-amber-rift`
- Amber Rift optional OTA env prototype: `exp-amber-rift-ota`
- Native witnesses: `native-010` and `native-rift`
- Binary outputs: each worktree's `.pio\build\<environment>\firmware.bin`; hashes above
- Source clones: `CYD-WANDERER` and `CYD-VISI0NS`
