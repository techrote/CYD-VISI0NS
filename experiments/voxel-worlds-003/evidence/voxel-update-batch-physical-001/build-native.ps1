param([string]$Tag='002', [string]$CMake='')
$ErrorActionPreference='Stop'
$batchLab=$PSScriptRoot
$batchRepo=$batchLab
1..4 | ForEach-Object { $batchRepo=Split-Path -Parent $batchRepo }
if (-not $CMake) {
  $batchCommand=Get-Command cmake -ErrorAction SilentlyContinue
  if ($batchCommand) { $CMake=$batchCommand.Source }
  else { $CMake=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe' }
}
if (-not (Test-Path -LiteralPath $CMake)) { throw 'Pass -CMake with the installed cmake.exe path' }
Push-Location $batchRepo
try {
  & $CMake -S . -B out/voxel-batch-native-001 -G 'Visual Studio 17 2022' -A x64 -DVISIONS_STORMGLASS_LMN_EXPERIMENT=ON -DVISIONS_NATIVE_SOURCE_FINGERPRINT=ON *> "$batchLab/native-configure-$Tag.log"
  if ($LASTEXITCODE -ne 0) { throw 'Native configure failed; see retained log' }
  & $CMake --build out/voxel-batch-native-001 --config Release --parallel 4 --target visions visions_tests command_tests display_tests display_adapter_tests display_allocation_tests firmware_source_tests serial_ota_receiver_tests stormglass_lmn_tests compute_integration_tests *> "$batchLab/native-build-$Tag.log"
  if ($LASTEXITCODE -ne 0) { throw 'Native build failed; see retained log' }
} finally { Pop-Location }
