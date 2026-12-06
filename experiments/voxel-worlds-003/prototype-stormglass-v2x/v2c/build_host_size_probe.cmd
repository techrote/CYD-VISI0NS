@echo off
setlocal
set "VSROOT=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
set "OUT=experiments\voxel-worlds-003\prototype-stormglass-v2x\v2c\build-size"
if not exist "%OUT%" mkdir "%OUT%"
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
"%VSROOT%\VC\Tools\MSVC\14.38.33130\bin\Hostx64\x64\cl.exe" /nologo /O2 /std:c++17 /EHsc /Iinclude /Fo"%OUT%\\" /Fe:"%OUT%\stormglass_v2c_size.exe" experiments\voxel-worlds-003\prototype-stormglass-v2x\v2c\size_probe.cpp experiments\voxel-worlds-003\prototype-stormglass-v2x\src\stormglass_v2c.cpp src\population\sine.cpp
exit /b %errorlevel%
