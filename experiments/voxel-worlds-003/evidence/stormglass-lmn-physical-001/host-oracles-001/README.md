# Exact native final-frame oracles

These host references match the firmware benchmark's final deterministic
software state after 30 warmup steps plus 96 measured steps. All seven IDs and
three presets have native 320×240 PNGs, raw little-endian RGB565, expected frame
and state hashes, and their actual native invocation records. No serial port
or live campaign output was accessed to generate them.

`startBench()` in `src/platform/esp32/main.cpp` reselects the current scene,
preset and seed, restores the requested parameters, and forces unpaused
operation. Every warmup and measured presentation then calls `App::step()`
exactly once. It stops advancing the scene when the 96th sample enters Dump.
The final state therefore follows **126 App steps**, with last
`FrameContext.frame=125` and final `App.frame=126`. Rendering during the steps
does not change scene state, as checked by native integration tests.

`dumpBench()` hashes all 240 rows from left to right using `hashBytes()`, with
FNV-1a64 offset 14695981039346656037 and prime 1099511628211. Both x64 Windows
and classic ESP32 use little-endian RGB565 words. The existing native evaluator
`render --frames 126` uses that same App sequence, pure render/overlay functions,
and hash algorithm. HUD is disabled; parameters are 0.5/0.5 and the horizon is
automatic. Selected palettes match the physical rig.

The native evaluator writes PPM channels as exact integer
`channel*255/channel_max`. The generator reverses those finite channel tables
and requires the reconstructed raw RGB565 hash to equal the evaluator's frame
hash. It rejects unsupported channel values or hash mismatch. This establishes
that the PNG/raw reference was recovered without an approximate color inverse.

All **42 native runs** (21 scene/preset rows × compute off/on) produced matching
frame/state hashes between compute modes. All 12 alias/preset pairs match their
corresponding primary scene, including exact raw RGB565 bytes. The manifest
records 21 rows with raw/PNG SHA-256s and expected 64-bit state/frame hashes.

The current firmware-input SHA-256 and dirty state were verified against the
exact installed app-only manifest before generation. The native binary carries
the same commit; its generic CMake dirty marker is true because that marker
includes documentation/evidence changes in the whole worktree. The separately
verified firmware-input fingerprint is unchanged and clean. Native executable
and generator SHA-256 values are retained in the manifest.

These are software oracles. Matching the CYD's final UART frame/state hashes
would establish source/algorithm parity for those benchmark states. It would
not establish LCD controller GRAM contents, panel scanout, animation quality,
physical FPS, or optical appearance. Root must compare only after the physical
run closes and its raw evidence passes campaign validation.

`audit_completed.py` accepts only a completed `outcome=MEASURED` results file.
It checks image/source identity, scene/preset/palette/default seed, fixed
controls, warmup/sample/step sequence, software-hash scope and both final hashes
against this manifest. It rejects invalid attempts, malformed rows, telemetry
loss and external commands. The report gives exact oracle coverage. It does not
replace the parent campaign analyzer's raw UART and profile completeness checks.
Its offline tests use synthetic fixtures derived from the host manifest and
never read a running campaign.

After the physical process ends and the raw campaign analysis passes:

```powershell
python experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/host-oracles-001/audit_completed.py --results COMPLETED_CAPTURE/results.json --out COMPLETED_CAPTURE/host-oracle-audit.json
```

Reproduce from the repository root after building the enabled native evaluator:

```powershell
python experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/host-oracles-001/generate.py --exe build-stormglass-lmn/Release/visions.exe --package experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/installed-image-001/ota-app-only
```

![Native final-state references, three scenes and three presets](primary-contact-sheet.png)

Every panel above is native 320×240. Text is part of this host navigation
artifact and is absent from the scene pixels and raw RGB565 files.
