@echo off
setlocal
set "REPO=%~dp0..\..\..\..\.."
pushd "%REPO%"
if errorlevel 1 exit /b 1
if not defined VSCMD_VER (
  call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >NUL
  if errorlevel 1 exit /b 1
)
if not exist "experiments\voxel-worlds-003\prototype-stormglass-v2x\v2j\build" mkdir "experiments\voxel-worlds-003\prototype-stormglass-v2x\v2j\build"
cl.exe /nologo /std:c++17 /O2 /W4 /EHsc /fp:precise /I include /Fo:experiments\voxel-worlds-003\prototype-stormglass-v2x\v2j\build\ experiments\voxel-worlds-003\prototype-stormglass-v2x\v2j\tools\render_preview.cpp experiments\voxel-worlds-003\prototype-stormglass-v2x\v2j\src\stormglass_v2j.cpp src\population\sine.cpp src\app\palette.cpp /Fe:experiments\voxel-worlds-003\prototype-stormglass-v2x\v2j\build\stormglass_v2j_preview.exe
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
