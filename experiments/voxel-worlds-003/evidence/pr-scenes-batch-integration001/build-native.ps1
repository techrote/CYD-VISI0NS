$ErrorActionPreference='Stop'
$labDir=$PSScriptRoot
$repoDir=$labDir
1..4 | ForEach-Object { $repoDir=Split-Path -Parent $repoDir }
$cmakeExe=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
$ctestExe=Join-Path (Split-Path -Parent $cmakeExe) 'ctest.exe'
foreach($name in @('configure','build','tests')){if(Test-Path "$labDir/native-$name-001.log"){throw 'Use fresh evidence directory/tag'}}
Push-Location $repoDir
try {
  & $cmakeExe -S . -B out/pr-scenes-batch-native001 -G 'Visual Studio 17 2022' -A x64 -DVISIONS_STORMGLASS_LMN_EXPERIMENT=ON -DVISIONS_AMBER003_EXPERIMENT=ON -DVISIONS_PR_SCENES_028_036=ON -DVISIONS_NATIVE_SOURCE_FINGERPRINT=ON *> "$labDir/native-configure-001.log"
  if($LASTEXITCODE -ne 0){throw 'Native configure failed'}
  & $cmakeExe --build out/pr-scenes-batch-native001 --config Release --parallel 4 --target visions visions_tests command_tests display_tests display_adapter_tests display_allocation_tests firmware_source_tests serial_ota_receiver_tests compute_integration_tests amber003_integration_tests amber003_boot_tests stormglass_lmn_tests atlas_voxel_tests strata_voxel_tests volume_voxel_tests kinetic_voxel_tests aether_voxel_tests hydro_voxel_tests nimbus_voxel_tests radiance_voxel_tests *> "$labDir/native-build-001.log"
  if($LASTEXITCODE -ne 0){throw 'Native build failed'}
  & $ctestExe --test-dir out/pr-scenes-batch-native001 -C Release --parallel 3 --output-on-failure -R '^(app_qualification|command_protocol|display_pipeline|display_allocations|display_esp32_adapter_model|serial_ota_receiver_native|compute_render_integration|firmware_source_.*|amber003_.*|stormglass_lmn_integration|atlas_voxel_qualification|strata_voxel_qualification|volume_voxel_qualification|kinetic_voxel_.*|aether_voxel_.*|hydro_voxel_.*|nimbus_voxel_.*|radiance_voxel_.*)$' *> "$labDir/native-tests-001.log"
  if($LASTEXITCODE -ne 0){throw 'Native qualification failed'}
  Write-Output 'PASS: integrated exact-batch native qualification'
} finally {Pop-Location}
