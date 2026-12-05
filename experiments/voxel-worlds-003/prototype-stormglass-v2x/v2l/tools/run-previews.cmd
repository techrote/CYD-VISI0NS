@echo off
setlocal
set "REPO=%~dp0..\..\..\..\.."
pushd "%REPO%"
if errorlevel 1 exit /b 1
call experiments\voxel-worlds-003\prototype-stormglass-v2x\v2l\tools\build-host.cmd
if errorlevel 1 (popd & exit /b 1)
python experiments\voxel-worlds-003\prototype-stormglass-v2x\v2l\tools\preview.py
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
