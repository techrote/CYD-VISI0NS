$ErrorActionPreference = "Stop"
Set-Location (Resolve-Path "$PSScriptRoot/../../../..")
$amberLab = "experiments/voxel-worlds-003/prototype-amber-kernel-002"
$amberCompiler = "$env:USERPROFILE/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-g++.exe"
$amberSize = "$env:USERPROFILE/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-size.exe"
foreach ($amberPair in @(@("candidate/amber002.cpp", "amber002-xtensa-o3.o"), @("frozen/stormglass_v2m.cpp", "frozen-xtensa-o3.o"))) {
    & $amberCompiler -std=gnu++17 -O3 -DARDUINO=10819 -DARDUINO_ARCH_ESP32=1 -DVISIONS_ESP32=1 -I include -Wall -Wextra -c "$amberLab/$($amberPair[0])" -o "$amberLab/build/$($amberPair[1])"
    if ($LASTEXITCODE -ne 0) { throw "Xtensa translation-unit compile failed" }
}
& $amberSize "$amberLab/build/amber002-xtensa-o3.o" "$amberLab/build/frozen-xtensa-o3.o"
if ($LASTEXITCODE -ne 0) { throw "Xtensa size inspection failed" }
Write-Output "PASS: translation-unit objects only; no complete firmware link, board or FPS test."
