param([string]$CMake = 'cmake', [string]$CTest = 'ctest')
$ErrorActionPreference = 'Stop'
$lab = Split-Path $PSScriptRoot -Parent
$repo = Split-Path (Split-Path (Split-Path $lab -Parent) -Parent) -Parent
Push-Location $repo
try {
  python "$lab/tools/make_candidate.py"
  if ($LASTEXITCODE -ne 0) { throw 'Candidate generation failed' }
  & $CMake -S $lab -B "$lab/build" -G 'Visual Studio 17 2022' -A x64
  if ($LASTEXITCODE -ne 0) { throw 'Configure failed' }
  & $CMake --build "$lab/build" --config Release --parallel 4
  if ($LASTEXITCODE -ne 0) { throw 'Native build failed' }
  & $CTest --test-dir "$lab/build" -C Release --output-on-failure
  if ($LASTEXITCODE -ne 0) { throw 'Native tests failed' }
  git apply --check "$lab/update-batch.patch"
  if ($LASTEXITCODE -ne 0) { throw 'Patch does not match current shared source' }
} finally { Pop-Location }
