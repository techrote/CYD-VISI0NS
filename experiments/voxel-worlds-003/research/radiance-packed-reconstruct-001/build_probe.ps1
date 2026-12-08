param(
    [string]$ClangPath = 'C:\Program Files\LLVM\bin\clang++.exe',
    [string]$XtensaBin = 'C:\Users\_\.platformio\packages\toolchain-xtensa-esp32\bin'
)

$ErrorActionPreference = 'Stop'
$probeRoot = $PSScriptRoot
$sourcePath = Join-Path $probeRoot 'reconstruct_probe.cpp'
$nativePath = Join-Path $probeRoot 'reconstruct_probe.exe'
$targetPath = Join-Path $probeRoot 'reconstruct_probe_xtensa.o'

if (-not (Test-Path -LiteralPath $ClangPath)) { throw "Missing clang++: $ClangPath" }
foreach ($toolName in @('xtensa-esp32-elf-g++.exe', 'xtensa-esp32-elf-size.exe',
                        'xtensa-esp32-elf-objdump.exe', 'xtensa-esp32-elf-nm.exe')) {
    if (-not (Test-Path -LiteralPath (Join-Path $XtensaBin $toolName))) {
        throw "Missing Xtensa tool: $toolName under $XtensaBin"
    }
}

python (Join-Path $probeRoot 'generate_probe.py') *> (Join-Path $probeRoot 'generation.log')
if ($LASTEXITCODE -ne 0) { throw 'Probe generation failed' }

$nativeBuild = @('-std=c++17', '-O3', '-DNDEBUG', '-march=native', $sourcePath, '-o', $nativePath)
& $ClangPath @nativeBuild *> (Join-Path $probeRoot 'native-build.log')
if ($LASTEXITCODE -ne 0) { throw 'Native clang build failed' }
& $nativePath *> (Join-Path $probeRoot 'native-results.log')
if ($LASTEXITCODE -ne 0) { throw 'Native exactness or benchmark run failed' }
for ($repeat = 1; $repeat -le 7; $repeat++) {
    $repeatName = 'native-repeat-{0:D3}.log' -f $repeat
    & $nativePath *> (Join-Path $probeRoot $repeatName)
    if ($LASTEXITCODE -ne 0) { throw "Independent native timing run $repeat failed" }
}

$xtensaCompiler = Join-Path $XtensaBin 'xtensa-esp32-elf-g++.exe'
$targetBuild = @('-std=gnu++17', '-O3', '-DNDEBUG', '-DPROBE_TARGET_OBJECT=1',
                 '-fno-exceptions', '-fno-rtti', '-ffunction-sections', '-fdata-sections',
                 '-fstack-usage', '-fno-lto', '-c', $sourcePath, '-o', $targetPath)
& $xtensaCompiler @targetBuild *> (Join-Path $probeRoot 'xtensa-build.log')
if ($LASTEXITCODE -ne 0) { throw 'Xtensa GCC 8.4 object build failed' }

$objdump = Join-Path $XtensaBin 'xtensa-esp32-elf-objdump.exe'
$nm = Join-Path $XtensaBin 'xtensa-esp32-elf-nm.exe'
$size = Join-Path $XtensaBin 'xtensa-esp32-elf-size.exe'
& $objdump -d -C $targetPath | Out-File -LiteralPath (Join-Path $probeRoot 'reconstruct_probe_xtensa.asm') -Encoding ascii
if ($LASTEXITCODE -ne 0) { throw 'Xtensa objdump failed' }
& $nm -S --size-sort -C $targetPath | Out-File -LiteralPath (Join-Path $probeRoot 'xtensa-symbol-sizes.txt') -Encoding ascii
if ($LASTEXITCODE -ne 0) { throw 'Xtensa nm failed' }
& $size -A $targetPath | Out-File -LiteralPath (Join-Path $probeRoot 'xtensa-section-sizes.txt') -Encoding ascii
if ($LASTEXITCODE -ne 0) { throw 'Xtensa size failed' }

$commands = @(
    'Native: clang++ -std=c++17 -O3 -DNDEBUG -march=native reconstruct_probe.cpp -o reconstruct_probe.exe',
    'Target: xtensa-esp32-elf-g++ -std=gnu++17 -O3 -DNDEBUG -DPROBE_TARGET_OBJECT=1 -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -fstack-usage -fno-lto -c reconstruct_probe.cpp -o reconstruct_probe_xtensa.o',
    'Target inspect: xtensa-esp32-elf-objdump -d -C; xtensa-esp32-elf-nm -S --size-sort -C; xtensa-esp32-elf-size -A'
)
$commands | Set-Content -LiteralPath (Join-Path $probeRoot 'build-commands.txt') -Encoding ascii
Write-Output 'PASS: generated source, native exactness/timing run, and Xtensa GCC 8.4 object/assembly reports.'
