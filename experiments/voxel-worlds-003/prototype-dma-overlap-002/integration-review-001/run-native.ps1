$ErrorActionPreference='Stop'
$dmaReview=$PSScriptRoot
$dmaRepo=Split-Path -Parent (Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $dmaReview)))
$dmaCmake=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
$dmaCtest=Join-Path (Split-Path -Parent $dmaCmake) 'ctest.exe'
Push-Location $dmaRepo
try {
  if (-not (Select-String -LiteralPath src/platform/esp32/main.cpp -Pattern 'CommandKind::Prepare' -Quiet)) {throw 'Root has not applied live prepare source yet'}
  & $dmaCmake -S $dmaRepo -B "$dmaReview/build" -A x64 -DVISIONS_STORMGLASS_LMN_EXPERIMENT=ON -DCMAKE_OBJECT_PATH_MAX=180 *> "$dmaReview/configure.log"
  if ($LASTEXITCODE -ne 0) {throw 'Native configure failed'}
  & $dmaCmake --build "$dmaReview/build" --config Release --parallel 4 --target command_tests display_tests display_adapter_tests display_allocation_tests firmware_source_tests serial_ota_receiver_tests stormglass_lmn_tests compute_integration_tests *> "$dmaReview/build.log"
  if ($LASTEXITCODE -ne 0) {throw 'Native build failed'}
  & $dmaCtest --test-dir "$dmaReview/build" -C Release --output-on-failure -R '^(command_protocol|display_pipeline|display_esp32_adapter_model|display_allocations|firmware_source_(normal|lcd-fail|heap-fail|touch-fail)|serial_ota_receiver_native|stormglass_lmn_integration|compute_render_integration)$' *> "$dmaReview/ctest.log"
  if ($LASTEXITCODE -ne 0) {throw 'Focused CTest failed'}
  python tests/display/check_telemetry_capacity.py *> "$dmaReview/telemetry-capacity.json"
  if ($LASTEXITCODE -ne 0) {throw 'Actual-source capacity failed'}
} finally {Pop-Location}
