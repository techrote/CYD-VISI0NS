# Run from the repository root. Set $nativeCompiler to a native C++17 compiler.
# The recorded run used clang22's g++ driver targeting x86_64 Windows GNU.
$nativeCompiler = 'C:/cyd-diviner/cyd-diviner/.pio/vlc-sdk/llvm-mingw-20260602-msvcrt-x86_64/bin/g++.exe'
$env:PATH = (Split-Path -Parent $nativeCompiler) + ';' + $env:PATH
$experiment = 'experiments/physical-envelope-001'
$lineupOutput = "$experiment/evidence/richer-effects-001/lineup-host"
$lineupExecutable = "$experiment/.work/richer-lineup-check.exe"
$sources = @(
    "$experiment/tools/richer_lineup_check.cpp",
    "$experiment/src/richer_dispatch.cpp",
    "$experiment/src/richer_fields.cpp",
    "$experiment/src/richer_surfaces.cpp",
    "$experiment/src/hq30_pack.cpp",
    "$experiment/src/hq16_pack.cpp",
    "$experiment/src/hq32_pack.cpp",
    "$experiment/src/hq_tables.cpp"
)
New-Item -ItemType Directory -Force "$experiment/.work", $lineupOutput | Out-Null
& $nativeCompiler --version | Tee-Object "$lineupOutput/compiler-version.txt"
& $nativeCompiler -std=c++17 -O3 -Wall -Wextra -Werror -DVLAB_RICHER_EFFECTS=1 @sources -o $lineupExecutable
if ($LASTEXITCODE -ne 0) { throw 'Native integration build failed' }
& $lineupExecutable $lineupOutput | Tee-Object "$lineupOutput/host-o3.log"
if ($LASTEXITCODE -ne 0) { throw 'Native integration validation failed' }
python "$experiment/tools/richer_atlas.py" $lineupOutput
if ($LASTEXITCODE -ne 0) { throw 'Host atlas generation failed' }
