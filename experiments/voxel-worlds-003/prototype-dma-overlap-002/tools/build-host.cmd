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
python "%LAB%\tools\make_candidate.py"
if errorlevel 1 exit /b 1
if not exist "%LAB%\build" mkdir "%LAB%\build"
cl.exe /nologo /std:c++17 /O2 /W4 /EHsc /DARDUINO_ARCH_ESP32 /I "%LAB%\candidate\include" /I include /I tests\display\esp32_mock /I tests\display /Fo:%LAB%\build\ "%LAB%\tests\test_prepare.cpp" "%LAB%\candidate\src\display\pipeline.cpp" "%LAB%\candidate\src\display\esp32.cpp" src\display\byte_order.cpp tests\display\esp32_mock\freertos_mock.cpp /Fe:"%LAB%\build\prepare-tests.exe"
if errorlevel 1 exit /b 1
"%LAB%\build\prepare-tests.exe"
if errorlevel 1 exit /b 1
cl.exe /nologo /std:c++17 /O2 /W4 /EHsc /DARDUINO_ARCH_ESP32 /I "%LAB%\candidate\include" /I include /I tests\display\esp32_mock /I tests\display /Fo:%LAB%\build\ tests\display\test_esp32_adapter.cpp "%LAB%\candidate\src\display\pipeline.cpp" "%LAB%\candidate\src\display\esp32.cpp" src\display\byte_order.cpp tests\display\esp32_mock\freertos_mock.cpp /Fe:"%LAB%\build\existing-adapter-tests.exe"
if errorlevel 1 exit /b 1
"%LAB%\build\existing-adapter-tests.exe"
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
