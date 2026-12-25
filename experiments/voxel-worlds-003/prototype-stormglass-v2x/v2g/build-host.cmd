@echo off
setlocal
set "VSROOT=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
set "OUT=experiments\voxel-worlds-003\prototype-stormglass-v2x\v2g\build"
if not exist "%OUT%" mkdir "%OUT%"
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl.exe /nologo /O2 /std:c++17 /EHsc /fp:precise /W4 /D_CRT_SECURE_NO_WARNINGS /DVISIONS_STORMGLASS_V2G_HOST_METRICS /Iinclude /Fo"%OUT%\\" /Fe:"%OUT%\stormglass_v2g_host.exe" experiments\voxel-worlds-003\prototype-stormglass-v2x\v2g\tools\stormglass_v2g_host.cpp experiments\voxel-worlds-003\prototype-stormglass-v2x\v2g\src\stormglass_v2g.cpp src\population\sine.cpp src\app\palette.cpp
exit /b %errorlevel%
