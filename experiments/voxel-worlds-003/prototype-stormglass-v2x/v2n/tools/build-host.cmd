@echo off
setlocal
set "REPO=%~dp0..\..\..\..\.."
pushd "%REPO%"
if errorlevel 1 exit /b 1
if not defined VSCMD_VER (
  call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >NUL
  if errorlevel 1 exit /b 1
)
if not exist "experiments\voxel-worlds-003\prototype-stormglass-v2x\v2n\build" mkdir "experiments\voxel-worlds-003\prototype-stormglass-v2x\v2n\build"
cl.exe /nologo /std:c++17 /O2 /W4 /EHsc /fp:precise /I include /Fo:experiments\voxel-worlds-003\prototype-stormglass-v2x\v2n\build\ experiments\voxel-worlds-003\prototype-stormglass-v2x\v2n\tools\render_preview.cpp experiments\voxel-worlds-003\prototype-stormglass-v2x\v2n\src\stormglass_v2n.cpp src\population\sine.cpp src\app\palette.cpp src\display\native_rows.cpp src\display\pipeline.cpp /Fe:experiments\voxel-worlds-003\prototype-stormglass-v2x\v2n\build\stormglass_v2n_preview.exe
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
