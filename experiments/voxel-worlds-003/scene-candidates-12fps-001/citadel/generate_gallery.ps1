$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path
$build = Join-Path $PSScriptRoot 'build'
$gallery = Join-Path $PSScriptRoot 'gallery'
New-Item -ItemType Directory -Force -Path $build,$gallery | Out-Null

$cmake = Get-Command cmake.exe -ErrorAction SilentlyContinue
if ($cmake) { $cmakePath = $cmake.Source }
else { $cmakePath = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' }
if (-not (Test-Path $cmakePath)) { throw 'CMake 3.20+ was not found; use a configured CMake/Visual Studio environment.' }
& $cmakePath -S $PSScriptRoot -B $build -G 'Visual Studio 17 2022' -A x64
if ($LASTEXITCODE -ne 0) { throw 'native CMake configure failed' }
& $cmakePath --build $build --config Release
if ($LASTEXITCODE -ne 0) { throw 'native compilation failed' }
$binary = Join-Path $build 'Release\citadel_capture.exe'

$cases = @(
  @{p=0;h=76;e='0.50';tag='brass-default'},
  @{p=0;h=54;e='0.50';tag='brass-steeper'},
  @{p=0;h=54;e='1.00';tag='brass-steeper-high-eye'},
  @{p=1;h=76;e='0.50';tag='cyan-default'},
  @{p=2;h=76;e='0.50';tag='verdigris-default'}
)
foreach ($case in $cases) {
  $out = Join-Path $gallery ($case.tag + '.ppm')
  & $binary --preset $case.p --horizon $case.h --eye $case.e --speed 0.55 --frames 160 --output $out
  if ($LASTEXITCODE -ne 0) { throw "capture failed: $($case.tag)" }
}
& $binary --preset 0 --horizon 54 --eye 1 --speed 0.55 --bench 3000 --output (Join-Path $gallery 'benchmark-final.ppm')
if ($LASTEXITCODE -ne 0) { throw 'bounded host timing run failed' }
