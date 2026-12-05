# Shared-source batch and interactive trace regression

This standalone test project compiles the **current repository `src` and
`include`**, including actual ESP32 orchestration, command parser and display
adapter under the existing narrow firmware/RTOS doubles. It never compiles the
prototype's candidate firmware copies. The normal application build is unchanged.

Three tests reuse reviewed assertions without editing frozen evidence:

- `batch_api_exact`: the [batch001 API test](../../experiments/voxel-worlds-003/prototype-voxel-update-batch-001/tests/test_batch.cpp),
  with 3,072 full native frame/state comparisons and exact supplied contexts.
- `batch_live_protocol`: the [batch002 live test](../../experiments/voxel-worlds-003/prototype-voxel-update-batch-002/tests/test_live.cpp),
  covering fixed N=1…4, live batch modes, traces, ordinary cap/clamp/drop paths,
  pause/stop/busy behavior, quiet collection and bounded dump backpressure.
- `batch_legacy_main`: the existing [firmware regression](../firmware/test_main.cpp)
  with its default benchmark, touch, workers, kernels and failure checks.

CMake materializes the live and legacy test translation units in the build
directory, changing only their `main.cpp` include to the absolute current shared
source path. LMN registration and projection instrumentation are enabled only
for this isolated test core. The model's build marker is expanded to full OTA
length for telemetry checks; its synthetic identity is not an installed image
identity, and OTA itself is neither enabled nor exercised.

From the repository root on Linux:

```sh
cmake -S tests/batch_trace -B build-batch -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DVISIONS_SANITIZERS=ON
cmake --build build-batch --parallel 4
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --test-dir build-batch --output-on-failure
```

On Windows:

```powershell
cmake -S tests/batch_trace -B build-batch -G "Visual Studio 17 2022" -A x64
cmake --build build-batch --config Release --parallel 4
ctest --test-dir build-batch -C Release --output-on-failure
```

`VISIONS_SANITIZERS` defaults off; when enabled under GCC/Clang, sanitizer and
frame-pointer flags propagate publicly through the test core to every model
and executable, and sanitizer runtime flags propagate to their final links.
The Linux native qualification job builds and runs this project with ASan,
UBSan, float-cast-overflow checks and LeakSanitizer enabled.
CI copies its test log into the existing `build/` artifact tree while preserving
the CTest exit status; downstream gallery artifact paths remain unchanged.

Results establish source-level regression behavior under synthetic boundaries.
They do not establish ESP32 speed, stack/heap headroom, SPI timing, panel output,
OTA operation or physical acceptance. Keep complete target/physical qualification
separate and retain `build-batch/Testing/Temporary/LastTest.log` for diagnostics.
