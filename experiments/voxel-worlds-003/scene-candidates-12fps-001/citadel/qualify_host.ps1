$ErrorActionPreference = 'Stop'
$source = $PSScriptRoot
$gallery = Join-Path $source 'gallery'
$logs = Join-Path $source 'qualification-logs'
New-Item -ItemType Directory -Force -Path $gallery,$logs | Out-Null
  & (Join-Path $source 'generate_gallery.ps1')
  if ($LASTEXITCODE -ne 0) { throw 'default-depth gallery generation failed' }

  $cmakeCommand = Get-Command cmake.exe -ErrorAction SilentlyContinue
  if ($cmakeCommand) { $cmake = $cmakeCommand.Source }
  else { $cmake = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' }
  foreach ($depth in @(56,48)) {
    $build = Join-Path $source "build-depth-$depth"
    & $cmake -S $source -B $build -G 'Visual Studio 17 2022' -A x64 "-DVISIONS_CITADEL_MAX_DEPTH=$depth"
    if ($LASTEXITCODE -ne 0) { throw "CMake configure failed for depth $depth" }
    & $cmake --build $build --config Release
    if ($LASTEXITCODE -ne 0) { throw "build failed for depth $depth" }
    $binary = Join-Path $build 'Release\citadel_capture.exe'
    & $binary --preset 0 --horizon 54 --eye 1 --speed 0.55 --frames 160 --output (Join-Path $gallery "depth-$depth-steeper-high-eye.ppm")
    if ($LASTEXITCODE -ne 0) { throw "view capture failed for depth $depth" }
    & $binary --preset 0 --horizon 54 --eye 1 --speed 0.55 --bench 3000 --output (Join-Path $gallery "benchmark-depth$depth.ppm")
    if ($LASTEXITCODE -ne 0) { throw "timing run failed for depth $depth" }
  }

  $defaultBinary = Join-Path $source 'build\Release\citadel_capture.exe'
  & $defaultBinary --preset 0 --horizon 32 --eye 0 --speed 0 --frames 12 --output (Join-Path $gallery 'edge-horizon32-eye0.ppm')
  if ($LASTEXITCODE -ne 0) { throw 'low horizon/eye boundary capture failed' }
  & $defaultBinary --preset 2 --horizon 144 --eye 1 --speed 1 --frames 12 --output (Join-Path $gallery 'edge-horizon144-eye1.ppm')
  if ($LASTEXITCODE -ne 0) { throw 'high horizon/eye boundary capture failed' }
  & $defaultBinary --preset 0 --horizon 76 --eye 0.5 --speed 0.55 --frames 160 --output (Join-Path $gallery 'motion-frame-160.ppm')
  if ($LASTEXITCODE -ne 0) { throw 'motion frame 160 capture failed' }
  & $defaultBinary --preset 0 --horizon 76 --eye 0.5 --speed 0.55 --frames 161 --output (Join-Path $gallery 'motion-frame-161.ppm')
  if ($LASTEXITCODE -ne 0) { throw 'edge/motion capture failed' }

  python (Join-Path $source 'analyze_gallery.py')
  if ($LASTEXITCODE -ne 0) { throw 'gallery analysis failed' }
  python -m py_compile (Join-Path $source 'analyze_gallery.py')
  if ($LASTEXITCODE -ne 0) { throw 'analysis script syntax check failed' }
