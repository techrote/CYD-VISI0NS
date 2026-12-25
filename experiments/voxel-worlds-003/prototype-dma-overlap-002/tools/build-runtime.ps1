$ErrorActionPreference='Stop'
$runtimeLab=Split-Path -Parent $PSScriptRoot
$runtimeRepo=Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $runtimeLab))
$runtimeCmake=Get-Command cmake -ErrorAction SilentlyContinue
if ($runtimeCmake) {
  $runtimeCmakePath=$runtimeCmake.Source
} else {
  $runtimeCmakePath=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
}
if (-not (Test-Path -LiteralPath $runtimeCmakePath)) {throw 'CMake was not found'}
$runtimeCtestPath=Join-Path (Split-Path -Parent $runtimeCmakePath) 'ctest.exe'
Push-Location $runtimeRepo
try {
  python "$PSScriptRoot/make_runtime_candidate.py"
  if ($LASTEXITCODE -ne 0) {throw 'Runtime candidate generation failed'}
  & $runtimeCmakePath -S $runtimeLab -B "$runtimeLab/runtime-build" -A x64
  if ($LASTEXITCODE -ne 0) {throw 'Runtime CMake configuration failed'}
  & $runtimeCmakePath --build "$runtimeLab/runtime-build" --config Release --parallel 4
  if ($LASTEXITCODE -ne 0) {throw 'Runtime model build failed'}
  & $runtimeCtestPath --test-dir "$runtimeLab/runtime-build" -C Release --output-on-failure
  if ($LASTEXITCODE -ne 0) {throw 'Runtime model tests failed'}
  python "$PSScriptRoot/check_runtime_capacity.py"
  if ($LASTEXITCODE -ne 0) {throw 'Runtime telemetry capacity failed'}
} finally {Pop-Location}
