@echo off
setlocal
set "OUT=experiments\voxel-worlds-003\prototype-stormglass-v2x\v2g\build"
set "EVID=experiments\voxel-worlds-003\prototype-stormglass-v2x\v2g\evidence\host-audition-001"
if not exist "%OUT%\stormglass_v2g_host.exe" (
  echo Build the host audition first with v2g\build-host.cmd.
  exit /b 2
)
if not exist "%OUT%" mkdir "%OUT%"
"%OUT%\stormglass_v2g_host.exe" "%OUT%" > "%OUT%\host-run.txt" 2>&1
set "RUN_STATUS=%ERRORLEVEL%"
type "%OUT%\host-run.txt"
if not "%RUN_STATUS%"=="0" exit /b %RUN_STATUS%
if not exist "%EVID%" mkdir "%EVID%"
copy /y "%OUT%\host-run.txt" "%EVID%\host-run.txt" >nul
python experiments\voxel-worlds-003\prototype-stormglass-v2x\v2g\tools\make_previews.py
exit /b %errorlevel%
