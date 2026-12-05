$ErrorActionPreference = 'Stop'
$SourceRoot = 'C:\cyd-diviner\CYD-VISI0NS-pr-batch-dynamic-001'
$Evidence = Join-Path $SourceRoot 'experiments\voxel-worlds-003\research\pr-scenes-028-036\dynamic-batch-001'
$Build = Join-Path $SourceRoot 'build-dynamic-batch-002'
$CMake = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$Inject = Join-Path $Evidence 'cmake-inject.cmake'
& $CMake -S $SourceRoot -B $Build -G 'Visual Studio 17 2022' -DVISIONS_BUILD_TESTS=OFF -DVISIONS_PR_SCENES_028_036=ON "-DCMAKE_PROJECT_INCLUDE=$Inject" 2>&1 | Tee-Object (Join-Path $Evidence 'native-configure-final.log')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $CMake --build $Build --config Release --target dynamic_batch_exact -- /m:4 2>&1 | Tee-Object (Join-Path $Evidence 'native-build-final.log')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
$Exe = Join-Path $Build 'Release\dynamic_batch_exact.exe'
& $Exe (Join-Path $Evidence 'native-input-contexts.csv') (Join-Path $Evidence 'native-output-hashes.csv') 2>&1 | Tee-Object (Join-Path $Evidence 'native-tests-final.log')
exit $LASTEXITCODE
