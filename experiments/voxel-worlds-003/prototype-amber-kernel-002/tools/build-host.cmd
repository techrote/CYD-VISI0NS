@echo off
setlocal
set "REPO=%~dp0..\..\..\.."
pushd "%REPO%"
if errorlevel 1 exit /b 1
if not defined VSCMD_VER call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >NUL
python experiments\voxel-worlds-003\prototype-amber-kernel-002\tools\make_candidate.py
if errorlevel 1 exit /b 1
cl.exe /nologo /std:c++17 /O2 /W4 /EHsc /fp:precise /I include /Fo:experiments\voxel-worlds-003\prototype-amber-kernel-002\build\ experiments\voxel-worlds-003\prototype-amber-kernel-002\test_amber.cpp experiments\voxel-worlds-003\prototype-amber-kernel-002\frozen\stormglass_v2m.cpp experiments\voxel-worlds-003\prototype-amber-kernel-002\candidate\amber002.cpp src\population\sine.cpp src\app\palette.cpp /Fe:experiments\voxel-worlds-003\prototype-amber-kernel-002\build\test-amber.exe
if errorlevel 1 exit /b 1
experiments\voxel-worlds-003\prototype-amber-kernel-002\build\test-amber.exe
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
