@echo off
setlocal
set "REPO=%~dp0..\..\..\.."
pushd "%REPO%"
if errorlevel 1 exit /b 1
if not defined VSCMD_VER (
  call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >NUL
  if errorlevel 1 exit /b 1
)
set "LAB=experiments\voxel-worlds-003\prototype-dma-overlap-002"
set "OUT=%LAB%\integration-review-001\dma-build"
if not exist "%OUT%" mkdir "%OUT%"
cl.exe /nologo /std:c++17 /O2 /W4 /EHsc /DARDUINO_ARCH_ESP32 /I include /I tests\display\esp32_mock /I tests\display /Fo:%OUT%\ "%LAB%\tests\test_prepare.cpp" src\display\pipeline.cpp src\display\esp32.cpp src\display\byte_order.cpp tests\display\esp32_mock\freertos_mock.cpp /Fe:"%OUT%\actual-prepare-tests.exe"
if errorlevel 1 exit /b 1
"%OUT%\actual-prepare-tests.exe"
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
