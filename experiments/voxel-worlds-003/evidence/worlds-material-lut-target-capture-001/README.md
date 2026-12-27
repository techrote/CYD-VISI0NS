> Historical supporting note restored for context. Workstation and board identifiers are omitted. This is not a new hardware run.

# Worlds material lookup | Target capture and replay

The sole COM28 operator can use this packet to compare the scalar and material lookup builds across nine Worlds presets. Offline qualification passed 14 tests, including a complete simulated installer, fixed capture, persisted replay and independent audit. Both native executables reproduced the expected RGB565 and scene state at step 126. They also agreed at steps 0, 222 and 504 for every preset. **The packet contains software qualification only.** Tests (original evidence not included in this branch) · 36 native endpoint pairs (original evidence not included in this branch) · Application build evidence (original evidence not included in this branch)

## What each capture measures

Each cohort resets through the firmware's benchmark entry point, warms up for 30 frames and times 96 native 320×240 RGB565 presents. Fixed work advances one simulation step per present and ends at step 126. Ordinary playback advances through the interactive accumulator. The adapter checks its step counts, clamping and dropped steps, then runs the matching native executable at the reported final step and checks state and pixels. It reports the median, p95, p99, maximum, slowest observed FPS, count over 100,000 µs and the 83,333 µs median aim. The intervals measure software presentation. Capture implementation (original evidence not included in this branch) · Endpoint implementation (original evidence not included in this branch)

| Scene ID | Presets 0, 1, 2 | Seed | Palettes |
| --- | --- | ---: | --- |
| `voxelworld` | Cloudsea Archipelago, The Amber Rift, Lumenopolis | 1464816204 | 2, 1, 0 |
| `renaissance` | Crystal Floodlands, Basalt Cathedral, Mycelial Expanse | 1380273729 | 2, 6, 7 |
| `expedition` | Cloudfall Gorge, Obsidian Metropolis, Spectral Dunes | 1163415621 | 4, 0, 5 |

Every selected Worlds preset must report a 101,376-byte arena. The harness fixes X/Y at 0.5, AUTO horizon, HUD off, cap off, 16-row window transfers, damage off, compute and raster workers on, prepare-before-wait on and batch updates on. Preset selection checks the family seed returned by the device. Each timed frame must contain 76,800 generated and transmitted pixels, 15 submissions and zero skipped tiles. Fixed frame references (original evidence not included in this branch)

## Run offline

Run these commands from this directory on the Windows lab host. A moved checkout can reconstruct the firmware input tree and operator scripts using the prepared source packet. The plans and UART replays verify the package against that private checkout. The two Windows x64 oracle executables are included under `native/`.

```powershell
python -X utf8 -B capture.py plan --arm baseline --scope lumenopolis --workload fixed
python -X utf8 -B capture.py plan --arm candidate --scope matrix --workload trace
python -X utf8 -B verify_oracles.py
python -X utf8 -B -m unittest -v test_capture
```

The tests use a simulated serial device. They cover incorrect images and receipt hashes, missing END verification, wrong slot or clock, UNDEFINED A6, exact timing bounds, truncated UART, playback update accounting, a wrong native endpoint and a missing or altered saved replay. The strict installer also passed its offline package check against the retained post-Glow A6 receipt. Independently reviewed source and packages (original evidence not included in this branch)

## Operator sequence

1. Use the latest root-held A6 receipt and its recorded digest. The historical post-Glow A6 return at 10:17:42 UTC on 9 December has receipt SHA-256 `b1e2b6bb0f793b44f0c4278875c75d3698a1bc8aef451be355d79cd452e333d7`. Use the latest return receipt if other work has since run. The owner of COM28 retains the port through the campaign. Historical A6 receipt (original evidence not included in this branch)
2. Run the installer once without `--install` to validate the pinned image and prior receipt. Adding `--install` enables the resident OTA operation. The wrapper requires fresh status from the actual guarded preflight with selected/running VALID A6 in App0 and an inactive 1.5 MiB App1 before outbound transfers. The installer then checks live binary HELLO, mission MAC `[board identifier omitted]`, exact source tree and inactive slot. The A6 return enforces the reverse predecessor and slot checks. Neither step needs the ROM loader. Strict root operator entry point (original evidence not included in this branch)
3. Use the new install receipt to capture Lumenopolis first. Then repeat with `--scope matrix` for fixed and trace, each in a fresh output directory. Audit each new capture. Return A6 between installations. The matched A–B–B–A schedule produces eight matrix captures, 6,912 timed intervals in total, plus any separately labelled smoke captures.

For example, these PowerShell variables select the archived predecessor for offline rehearsal. Before a live run substitute the latest root-held predecessor and verified digest. `$out` names a new physical campaign directory outside this immutable adapter packet.

```powershell
$prior = '../radiance-glow-target-physical-001/restore-a6-after-g2/receipt.json'
$priorSha = 'b1e2b6bb0f793b44f0c4278875c75d3698a1bc8aef451be355d79cd452e333d7'
$out = '../worlds-material-lut-target-physical-001'
python -X utf8 -B root_install.py --arm baseline --predecessor-receipt $prior --predecessor-receipt-sha256 $priorSha --out-dir "$out/install-a1"
```

For the actual transfer, append `--install` to that command. After a successful first-frame and VALID receipt, use its SHA-256 in the remaining commands.

```powershell
$install = "$out/install-a1/receipt.json"
$installSha = (Get-FileHash -Algorithm SHA256 -LiteralPath $install).Hash.ToLowerInvariant()
python -X utf8 -B capture.py capture --physical --arm baseline --scope lumenopolis --workload fixed --install-receipt $install --install-receipt-sha256 $installSha --output "$out/a1-smoke-fixed"
python -X utf8 -B analyze.py "$out/a1-smoke-fixed"
python -X utf8 -B capture.py capture --physical --arm baseline --scope matrix --workload fixed --install-receipt $install --install-receipt-sha256 $installSha --output "$out/a1-matrix-fixed"
python -X utf8 -B capture.py capture --physical --arm baseline --scope matrix --workload trace --install-receipt $install --install-receipt-sha256 $installSha --output "$out/a1-matrix-trace"
python -X utf8 -B analyze.py "$out/a1-matrix-fixed"
python -X utf8 -B analyze.py "$out/a1-matrix-trace"
python -X utf8 -B root_install.py --arm return-a6 --predecessor-receipt $install --predecessor-receipt-sha256 $installSha --out-dir "$out/return-after-a1" --install
```

`root_install.py` supplies these arguments to the pinned installer. An optional `--source-root` locates the same checkout on another host. The receiver writes the inactive slot reported by HELLO. The 0x10000 manifest origin applies to the package format.

| Direction | Source root and nested package | Required predecessor arguments |
| --- | --- | --- |
| A6 → scalar or lookup | Prepared `.work/s`, `packages/baseline/ota-app-only` or `packages/candidate/ota-app-only`, `--allow-dirty` | `--expect-prev-source-commit 244194ff7912dbb7edfe845def887e81677a584f --expect-prev-source-tree ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b --expect-prev-offset 0x10000` |
| Worlds → clean A6 | `<local checkout>`, `fresh-cyd-intake-2026-12-08-001/bootstrap-source244-001/ota-app-only` | `--expect-prev-source-commit 3e421b287d07fcf4fbac6575c4233b4d7c53262a --expect-prev-source-tree 84be0bbb23169892641e365b0512e6826fea91ef4e5c50def1eded7b3673cdca --expect-prev-offset 0x190000` |

The two Worlds images share a firmware build marker. The adapter distinguishes them by the operator-pinned install receipt, exact manifest and image SHA-256, and a byte-for-byte replay of the upload frames, verified END, COMMIT and first-frame/VALID response. The first command of a capture checks live status before any settings change. The port must stay under one operator's control because ordinary status cannot disambiguate these two running binaries after an out-of-band install. Full image, slot and board pins (original evidence not included in this branch)

## Durable evidence

On success each capture contains `uart.jsonl`, `replay.json` and `results.json`. The adapter replays raw UART independently, compares all fields other than timestamps, then atomically replaces each report. It publishes the final audited results only after writing the replay and computing its digest. An interrupted capture retains its raw stream and incomplete receipt. The analyzer requires all three files and repeats the UART and native endpoint checks from disk. It also accepts a relocated, byte-identical install receipt with its logs via `--install-receipt`. Analyzer (original evidence not included in this branch)

An analyzer `PASS` means the evidence replayed. Read `hard_floor_misses` independently for the 10 FPS floor and `target_medians_met` for the 12 FPS aim. Standalone replay prints one JSON document without opening a port. Use `analyze.py` for the check of the persisted files.

```powershell
python -X utf8 -B capture.py replay --arm baseline --scope matrix --workload trace --install-receipt $install --install-receipt-sha256 $installSha --uart "$out/a1-matrix-trace/uart.jsonl"
```

## Rebuild the native reference

The two executables link the repository's native `render --frames` CLI and the exact scalar or lookup Worlds implementation from the prepared private tree. The stored builds used MSVC 19.38.33145, x64 Release and precise floating point. Rebuilding in another path or toolchain can produce different executable bytes. Retain the supplied binaries for replay of this packet. CMake project (original evidence not included in this branch) · Build log (original evidence not included in this branch) · Packet checksums (original evidence not included in this branch)

```powershell
cmake -S . -B .work/build -G "Visual Studio 17 2022" -A x64
cmake --build .work/build --config Release --target worlds_baseline worlds_candidate --parallel 4
```
