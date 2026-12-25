@echo off
setlocal
set "REPO=%~dp0..\..\..\..\.."
pushd "%REPO%"
if errorlevel 1 exit /b 1
set "CXX=%USERPROFILE%\.platformio\packages\toolchain-xtensa-esp-elf\bin\xtensa-esp32-elf-g++.exe"
if not exist "%CXX%" (
  echo Missing classic ESP32 Xtensa compiler: %CXX%
  popd
  exit /b 2
)
if not exist "experiments\voxel-worlds-003\prototype-stormglass-v2x\v2i\build" mkdir "experiments\voxel-worlds-003\prototype-stormglass-v2x\v2i\build"
"%CXX%" -std=gnu++17 -O3 -Wall -Wextra -I include -c experiments\voxel-worlds-003\prototype-stormglass-v2x\v2i\src\stormglass_v2i.cpp -o experiments\voxel-worlds-003\prototype-stormglass-v2x\v2i\build\stormglass_v2i_xtensa.o
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
