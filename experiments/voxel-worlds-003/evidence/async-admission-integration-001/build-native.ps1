param([string]$Tag='001', [string]$CMake='')
$ErrorActionPreference='Stop'
$amberLab=$PSScriptRoot
$amberRepo=$amberLab
1..4 | ForEach-Object { $amberRepo=Split-Path -Parent $amberRepo }
if (-not $CMake) {
  $amberCommand=Get-Command cmake -ErrorAction SilentlyContinue
  if ($amberCommand) { $CMake=$amberCommand.Source }
  else { $CMake=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe' }
}
if (-not (Test-Path -LiteralPath $CMake)) { throw 'Pass -CMake with the installed cmake.exe path' }
$amberCtest=Join-Path (Split-Path -Parent $CMake) 'ctest.exe'
foreach ($amberName in @('configure','build','tests')) {
  if (Test-Path -LiteralPath "$amberLab/native-$amberName-$Tag.log") { throw 'Use a fresh log tag' }
}
Push-Location $amberRepo
try {
  & $CMake -S . -B out/async-admission-native-001 -G 'Visual Studio 17 2022' -A x64 -DVISIONS_STORMGLASS_LMN_EXPERIMENT=ON -DVISIONS_AMBER003_EXPERIMENT=ON -DVISIONS_NATIVE_SOURCE_FINGERPRINT=ON *> "$amberLab/native-configure-$Tag.log"
  if ($LASTEXITCODE -ne 0) { throw 'Native configure failed; see retained log' }
  & $CMake --build out/async-admission-native-001 --config Release --parallel 4 --target visions visions_tests command_tests display_tests display_adapter_tests display_allocation_tests firmware_source_tests serial_ota_receiver_tests stormglass_lmn_tests compute_integration_tests amber003_integration_tests amber003_boot_tests *> "$amberLab/native-build-$Tag.log"
  if ($LASTEXITCODE -ne 0) { throw 'Native build failed; see retained log' }
  & $amberCtest --test-dir out/async-admission-native-001 -C Release --output-on-failure -R '^(app_qualification|command_protocol|display_pipeline|display_allocations|stormglass_lmn_integration|display_esp32_adapter_model|serial_ota_receiver_native|compute_render_integration|firmware_source_.*|amber003_.*)$' *> "$amberLab/native-tests-$Tag.log"
  if ($LASTEXITCODE -ne 0) { throw 'Focused native tests failed; see retained log' }
} finally { Pop-Location }
