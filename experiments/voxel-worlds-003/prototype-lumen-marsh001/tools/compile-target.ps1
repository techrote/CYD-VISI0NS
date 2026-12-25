param([string]$RunId='001')
$ErrorActionPreference='Stop'
if($RunId -notmatch '^\d{3}$'){throw 'RunId must be exactly three digits'}
$lumenLab=Split-Path $PSScriptRoot -Parent
$lumenCompiler="$env:USERPROFILE/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-g++.exe"
$lumenSize="$env:USERPROFILE/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-size.exe"
$lumenNm="$env:USERPROFILE/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-nm.exe"
$lumenDump="$env:USERPROFILE/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-objdump.exe"
$lumenTarget="$lumenLab/build/target-$RunId"
New-Item -ItemType Directory -Path $lumenTarget -Force | Out-Null
foreach($lumenSource in @(@('src/lumen_marsh.cpp','lumen'),@('frozen/sine.cpp','sine'),@('target/size_probe.cpp','size-probe'))) {
 & $lumenCompiler -std=gnu++17 -O3 -fno-rtti -fno-exceptions -fstack-usage -DARDUINO=10819 -DARDUINO_ARCH_ESP32=1 -DVISIONS_ESP32=1 -I "$lumenLab/include" -I "$lumenLab/frozen/include" -Wall -Wextra -c "$lumenLab/$($lumenSource[0])" -o "$lumenTarget/$($lumenSource[1]).o"
 if($LASTEXITCODE -ne 0){throw "Target compile failed: $($lumenSource[0])"}
}
& $lumenCompiler --version
& $lumenSize "$lumenTarget/lumen.o" "$lumenTarget/sine.o"
if($LASTEXITCODE -ne 0){throw 'Target object size failed'}
& $lumenNm -S --size-sort "$lumenTarget/size-probe.o" | Select-String 'Lumen.*SizeProbe'
& $lumenNm -C -S "$lumenTarget/lumen.o" | Set-Content "$lumenLab/evidence/target-symbols-$RunId.txt"
& $lumenDump -dr -C "$lumenTarget/lumen.o" | Set-Content "$lumenLab/evidence/target-disassembly-$RunId.txt"
Write-Output 'PASS classic LX6 O3 objects + ABI/stack metadata. No firmware link, runtime, hardware or FPS result.'
