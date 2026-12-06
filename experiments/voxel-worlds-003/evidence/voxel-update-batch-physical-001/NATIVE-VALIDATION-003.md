# Final source native checks and an overbroad invocation

The clean 6802 source build in `native-build-003.log` embeds the full firmware
tree used by the physical oracle generator. The helper builds the evaluator
and focused app/command/display/adapter/allocation/LMN/compute/firmware/OTA
targets, rather than every optional repository test executable.

An unfiltered CTest invocation is preserved in `native-tests-003.log`:
12 built tests pass; 12 other registered tests cannot run because their
executables were not built. The Windows window qualifier also rejects the
extended source-tree marker (`Native list build marker is inconsistent`).
That legacy adapter is intentionally not used for this image's fresh native
oracles. Its marker limitation is not bypassed or weakened.

The corrected focused invocation in `native-tests-004.log` selects only the
helper's intended 12 tests. **12/12 PASS** in 14.52 seconds. The complete API,
interactive-source and phase/protocol evidence is retained separately; actual
source regression 3/3 and source-commit CI both pass. This document does not
claim a full 25-test local pass. The successful image-bound native generator
validates the extended marker, full tree and exact RGB565/state outputs.

From the repository root, after the focused helper build:

```powershell
$batchCtest = 'C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/ctest.exe'
& $batchCtest --test-dir out/voxel-batch-native-001 -C Release --output-on-failure -R '^(app_qualification|command_protocol|display_pipeline|display_allocations|stormglass_lmn_integration|display_esp32_adapter_model|serial_ota_receiver_native|compute_render_integration|firmware_source_.*)$'
```
