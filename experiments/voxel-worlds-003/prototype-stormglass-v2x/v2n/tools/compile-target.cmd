@echo off
setlocal
pushd "%~dp0..\..\..\..\.."
if errorlevel 1 exit /b 1
python -m platformio run -d . -c experiments\voxel-worlds-003\prototype-stormglass-v2x\v2n\platformio.v2n-probe.ini -e v2n-probe
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
