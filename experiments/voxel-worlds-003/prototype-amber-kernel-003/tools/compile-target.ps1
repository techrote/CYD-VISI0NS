$ErrorActionPreference='Stop'
$amberLab=Split-Path $PSScriptRoot -Parent
$amberRepo=Split-Path (Split-Path (Split-Path $amberLab -Parent) -Parent) -Parent
$amberCompiler="$env:USERPROFILE/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-g++.exe"
$amberSize="$env:USERPROFILE/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-size.exe"
$amberNm="$env:USERPROFILE/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-nm.exe"
New-Item -ItemType Directory -Path "$amberLab/build/target" -Force | Out-Null
Push-Location $amberRepo
try {
  foreach($amberPair in @(@('candidate/amber003.cpp','candidate'),@('reference/amber_reference.cpp','reference'),@('target/size_probe.cpp','size-probe'),@('target/reference_size_probe.cpp','reference-size-probe'))) {
    & $amberCompiler -std=gnu++17 -O3 -fno-rtti -fno-exceptions -fstack-usage -DARDUINO=10819 -DARDUINO_ARCH_ESP32=1 -DVISIONS_ESP32=1 -I include -I "$amberLab/include" -I "$amberLab/frozen" -Wall -Wextra -c "$amberLab/$($amberPair[0])" -o "$amberLab/build/target/$($amberPair[1]).o"
    if($LASTEXITCODE -ne 0){throw "Xtensa compile failed: $($amberPair[0])"}
  }
  & $amberSize "$amberLab/build/target/candidate.o" "$amberLab/build/target/reference.o"
  if($LASTEXITCODE -ne 0){throw 'Object size inspection failed'}
  & $amberNm -S --size-sort "$amberLab/build/target/size-probe.o" | Select-String 'Amber003.*SizeProbe'
  if($LASTEXITCODE -ne 0){throw 'ABI size-probe inspection failed'}
  & $amberNm -S --size-sort "$amberLab/build/target/reference-size-probe.o" | Select-String 'Amber003.*SizeProbe'
  if($LASTEXITCODE -ne 0){throw 'Reference ABI size-probe inspection failed'}
  Write-Output 'PASS classic ESP32 O3/no-RTTI/no-exceptions objects and ABI/stack metadata; no firmware link, execution or hardware.'
} finally {Pop-Location}
