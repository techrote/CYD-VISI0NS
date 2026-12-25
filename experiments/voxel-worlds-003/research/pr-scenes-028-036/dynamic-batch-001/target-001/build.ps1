$ErrorActionPreference = 'Stop'
$SourceRoot = 'C:\cyd-diviner\CYD-VISI0NS-pr-batch-dynamic-001'
$Evidence = Join-Path $SourceRoot 'experiments\voxel-worlds-003\research\pr-scenes-028-036\dynamic-batch-001'
$Out = Join-Path $Evidence 'target-001'
$Bin = 'C:\Users\_\.platformio\packages\toolchain-xtensa-esp32\bin'
$Compiler = Join-Path $Bin 'xtensa-esp32-elf-g++.exe'
$Size = Join-Path $Bin 'xtensa-esp32-elf-size.exe'
$Nm = Join-Path $Bin 'xtensa-esp32-elf-nm.exe'
New-Item -ItemType Directory -Force -Path $Out | Out-Null
$Log = Join-Path $Evidence 'target-build-final.log'
"compiler=$(& $Compiler -dumpversion)" | Set-Content $Log
"flags=-std=gnu++17 -O3 -mlongcalls -mtext-section-literals -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -ffunction-sections -fdata-sections -DARDUINO=1 -DARDUINO_ARCH_ESP32=1 -DVISIONS_PR_SCENES_028_036=1" | Add-Content $Log
$Common = @('-c','-std=gnu++17','-O3','-mlongcalls','-mtext-section-literals','-MD','-fno-exceptions','-fno-rtti','-fno-threadsafe-statics','-fno-use-cxa-atexit','-ffunction-sections','-fdata-sections','-DARDUINO=1','-DARDUINO_ARCH_ESP32=1','-DVISIONS_PR_SCENES_028_036=1','-Iinclude')
$Packs = @(
  @{ name='kinetic'; source='src\population\kinetic_voxel.cpp'; ref='reference_kinetic.cpp' },
  @{ name='aether'; source='src\population\aether_voxel.cpp'; ref='reference_aether.cpp' },
  @{ name='hydro'; source='src\population\hydro_voxel.cpp'; ref='reference_hydro.cpp' },
  @{ name='nimbus'; source='src\population\nimbus_voxel.cpp'; ref='reference_nimbus.cpp' },
  @{ name='radiance'; source='src\population\radiance_voxel.cpp'; ref='reference_radiance.cpp' }
)
Push-Location $SourceRoot
try {
  foreach($Pack in $Packs) {
    foreach($Variant in @('candidate','original')) {
      if($Variant -eq 'candidate') { $Input = Join-Path $SourceRoot $Pack.source }
      else { $Input = Join-Path $Evidence $Pack.ref }
      $Object = Join-Path $Out "$($Pack.name)-$Variant.o"
      $Dep = Join-Path $Out "$($Pack.name)-$Variant.d"
      $Args = @($Common) + @('-MF',$Dep,'-MT',$Object,'-o',$Object,$Input)
      "COMMAND $Compiler $($Args -join ' ')" | Add-Content $Log
      & $Compiler @Args 2>&1 | Tee-Object -Append $Log
      if($LASTEXITCODE -ne 0) { throw "compile failed: $($Pack.name) $Variant" }
    }
  }
  "SECTION SIZES" | Add-Content $Log
  foreach($obj in Get-ChildItem $Out -Filter '*.o') {
    "OBJECT $($obj.Name)" | Add-Content $Log
    & $Size -A $obj.FullName 2>&1 | Tee-Object -Append $Log
  }
  "UPDATEBATCH SYMBOLS" | Add-Content $Log
  foreach($obj in Get-ChildItem $Out -Filter '*-candidate.o') {
    "OBJECT $($obj.Name)" | Add-Content $Log
    & $Nm -C --defined-only $obj.FullName 2>&1 | Select-String 'updateBatch' | Tee-Object -Append $Log
  }
}
finally { Pop-Location }
