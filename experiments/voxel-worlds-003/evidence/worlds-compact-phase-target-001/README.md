> Historical supporting note restored for context. Workstation and board identifiers are omitted. This is not a new hardware run.

# Compact Worlds phase-table comparison

**The matched O3 comparison is complete on the mission CYD.** The compact control reproduced the application **and ELF** from the physical batching campaign byte for byte. Phase C adds 160 bytes of linked flash, keeps static RAM unchanged, and passes the full native image and state checks. The guarded B/C/C/B campaign captured 2,304 physical intervals across 24 cohorts, with zero samples over 100 ms and all cohort medians at or below 83.333 ms. The campaign finished on clean A6 in App0 at `0x10000`, state `VALID`. [Physical results and raw evidence](../worlds-compact-phase-target-physical-001/README.md)

| Package | App bytes | OTA slot headroom | App SHA-256 |
| --- | ---: | ---: | --- |
| Compact B, measured control (original evidence not included in this branch) | 975,888 | 596,976 | `8991dda33a729dbcfaf18af756e5b6d3345b37902d816a6fbcef832c1af35a0e` |
| Phase C, offline candidate (original evidence not included in this branch) | 976,048 | 596,816 | `d1ede046444c53b0a591ccad133bb2a429e2fb26df6963e20a00005724a7384b` |

## What changed

At the shading step for Spectral Dunes sand and Crystal Floodlands river spans, two read-only maps recover the exact signed result of the existing interpolated sine divided by 2,048 and 5,000 respectively. The two maps occupy 192 bytes. Both builds use final-only projection within a simulation batch, scalar material lookup, O3 project sources, native 320×240 RGB565, 16-row windows and the 40 MHz display configuration. The combined patch contains the new header. The only changed firmware inputs are `src/population/worlds.cpp` and `src/population/phase_tables.h`. Combined patch (original evidence not included in this branch) · [Independent signed-arithmetic review](../../research/worlds-phase-cross-review-001/README.md) · Resolved settings (original evidence not included in this branch)

## Image and scene-state checks

| Check | Result |
| --- | --- |
| Direct full-frame comparison between compact B and phase C | 5,436 checkpoints across all 9 presets, 2 seeds and serial/dual workers. Matched the entire 101,376-byte arena, state hash and every RGB565 pixel, with irregular span boundaries, moving controls, horizon changes and arena reinitialization. |
| Compiled scalar sine versus both maps | 655,360 calls spanning all low 16-bit phases and five upper-word patterns, including values near unsigned wrap. |
| Normal App and mixed simulation contexts | 6,156 grouped-versus-sequential checkpoints per arm across all nine presets. Exercise includes zero/paused/invalid App batches, per-step parameters and horizon, and different executors within one group. |
| Earlier physical evidence | Both native executables matched all 32 unique logical endpoints from 138 historical cohorts across 22 physical capture files, including the latest compact campaign. State and frame FNV match the device records. All 153,600 native bytes per endpoint reproduce the retained reference SHA-256. |
| Fixed-four reference frames | Three complete host-rendered RGB565 frames at step 504 are included for Spectral Dunes, Crystal Floodlands and the Lumenopolis control. |

The replay checks execute the new binaries on the host. Each endpoint receipt names its source capture. [Native receipts and source hashes](../../../../docs/reconciliation/main-originals/records/worlds-compact-phase-target-001/native-evidence.json) · Full-frame parity rows (original evidence not included in this branch) · Step-504 reference frames (original evidence not included in this branch) · Exact Windows reference executables (original evidence not included in this branch)

## Linked target resources

| Classic ESP32 O3 | Compact B | Phase C | Change |
| --- | ---: | ---: | ---: |
| Linked flash text | 727,363 B | 727,331 B | −32 B |
| Linked flash read-only data | 168,140 B | 168,332 B | +192 B |
| PlatformIO flash usage | 975,521 B | 975,681 B | +160 B |
| IRAM text | 61,387 B | 61,387 B | 0 |
| Static RAM | 42,876 B | 42,876 B | 0 |
| Scene arena | 101,376 B | 101,376 B | 0 |
| `riftTangent` compiler stack frame | 64 B | 80 B | +16 B |

Before linking, the Worlds object grew by 167 allocated bytes. The actual build objects match the independently reconstructed Xtensa objects in every allocated section and normalized relocation. All 822 named source-level stack records were compared. Only `riftTangent` changed. The two tables appear in the linked flash-mapped data region as 128 and 64 bytes. The subsequent physical campaign measured loop stack HWM at 4,028–4,060 B and worker HWM at 3,452 B. Resource and compiler receipts (original evidence not included in this branch) · Phase ELF, map, object, disassembly and stack reports (original evidence not included in this branch) · Matching control diagnostics (original evidence not included in this branch) · [Physical stack and heap results](../worlds-compact-phase-target-physical-001/README.md)

## Package provenance

Both arms use source commit `3e421b287d07fcf4fbac6575c4233b4d7c53262a` with their own fully inventoried working-tree inputs. Both manifests correctly declare `source_dirty=true`. The archives include the exact firmware and resident updater inputs. Rehydrating them recomputes their tree fingerprints, and the control's app and ELF are identical to the physically qualified build. [Input inventory](../../../../docs/reconciliation/main-originals/records/worlds-compact-phase-target-001/source.json) · [Pinned driver sources](../../../../docs/reconciliation/main-originals/records/worlds-compact-phase-target-001/dependency-pins.json)

| Arm | Complete source tree | Manifest SHA-256 |
| --- | --- | --- |
| Compact B, 209 inputs (original evidence not included in this branch) | `848d8cdc45356fea210b2ea8966281b30fab08eb4ef290d53af5fb6b55c8de8c` | `8220d7bf6674ad4ddfb1679c3c582975c669a59373c0600d034a2d9bc3ed2822` |
| Phase C, 210 inputs (original evidence not included in this branch) | `e4bf87547eb00d336dc088415f75d0972de63a2f899cd119f9396022edc1fd09` | `b316ac1fa6019cad28b596bcad6f11f371d1d651aa1efc41fae5263f6af3b30a` |

The repository uploader independently validated each app-only package against the matching private checkout, including its source marker, ELF descriptor SHA, app digest, mission MAC `[board identifier omitted]` and both 1.5 MiB OTA slots. Both protocol streams reconstructed the application byte for byte in 956 frames. The private source roots are this packet's `.work/compact` and `.work/phase`. A future board operator must bind each package to its corresponding checkout and manifest when reusing the existing capture tools. This packet sends no serial commands. Package verification (original evidence not included in this branch)

## Physical result

The campaign runner checks all three packages offline before offering an explicit physical mode. It restores clean A6 between every compact or phase install and supports independent raw replay and interrupted-run recovery. Physical operator guide (original evidence not included in this branch)

Each value below is the mean of the two installs in B/C/C/B order. Fixed-four runs end at logical step 504. Trace runs compare frame and state hashes at the observed endpoint.

| Workload | Scene | B → C frame p50 (ms) | B → C simulation p50 (ms) | p50 change | Worst interval B → C (ms) |
| --- | --- | ---: | ---: | ---: | ---: |
| Fixed4 | Spectral Dunes | 51.001 → 50.004 | 16.287 → 16.013 | 1.95% faster | 51.108 → 51.050 |
| Fixed4 | Crystal Floodlands | 50.002 → 50.000 | 15.869 → 15.719 | 0.95% faster | 51.075 → 50.313 |
| Fixed4 | Lumenopolis control | 40.193 → 40.767 | 7.147 → 7.375 | 1.43% slower | 42.190 → 42.182 |
| Ordinary trace | Spectral Dunes | 50.999 → 50.001 | 16.283 → 15.977 | 1.96% faster | 51.038 → 50.215 |
| Ordinary trace | Crystal Floodlands | 50.006 → 49.999 | 16.018 → 15.869 | 0.94% faster | 51.077 → 51.072 |
| Ordinary trace | Lumenopolis control | 40.906 → 40.941 | 7.633 → 7.872 | 0.08% slower | 42.135 → 42.152 |

All 24 cohorts passed the per-sample **100 ms / 10 FPS hard floor**, and all 24 cohort medians met the **83.333 ms / 12 FPS aim**. No quality setting changed. Full RGB565 and state matched the exact native endpoint for all fixed-four and ordinary-trace cohorts. The minimum sampled free heap was 127,288 B; minimum largest block was 86,004 B. Recorded loop stack remaining ranged from 4,028 to 4,060 B, and worker stack remaining was 3,452 B.

The phase maps give a repeatable roughly **1 ms full-frame gain on Spectral Dunes** and about **1% lower simulation time** on both table-using scenes. Crystal's end-to-end interval is already near its 50 ms presentation quantum, so the compute improvement barely moves its frame p50. Lumenopolis, the layout control, is slower in fixed-four by 0.575 ms and about 3.2% in its simulation component, but only 0.035 ms slower in ordinary trace. Keep this as a small, exact, scene-targeted option while investigating the fixed-work layout regression before enabling it as the unconditional default. [Raw campaign, probe replay and paired analysis](../worlds-compact-phase-target-physical-001/README.md) · Machine-readable comparison plan (original evidence not included in this branch)

## Reproduce offline

Run from this packet. Use installed Visual Studio 2022 CMake and the pinned classic ESP32 PlatformIO tools. The frozen archive option restores the tested source pair without relying on a shared graphics worktree. `prepare.py prepare` can independently regenerate both snapshots from the earlier source and the two reviewed patches.

```powershell
python -B prepare.py hydrate
python -B build.py
cmake -S . -B .work/native -G "Visual Studio 17 2022" -A x64
cmake --build .work/native --config Release --parallel 3
python -B native.py
python -B package.py
python -B resources.py
python -B finalize.py
python -B endpoint.py phase expedition 2 504
```

For a saved trace, pass both `--state` and `--frame` to the endpoint command. It verifies the executable's fingerprint and checks both reported hashes against the specified logical step. [Packet hashes](../../../../docs/reconciliation/main-originals/records/worlds-compact-phase-target-001/SHA256SUMS)
