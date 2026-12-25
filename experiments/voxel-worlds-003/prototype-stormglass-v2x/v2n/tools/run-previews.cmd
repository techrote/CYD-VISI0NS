@echo off
setlocal
set "HERE=%~dp0.."
pushd "%HERE%"
if errorlevel 1 exit /b 1
call tools\build-host.cmd > evidence\host-build-001.log 2>&1
if errorlevel 1 (
  type evidence\host-build-001.log
  popd
  exit /b 1
)
build\stormglass_v2n_preview.exe > evidence\host-replay-001.log 2>&1
if errorlevel 1 (
  type evidence\host-replay-001.log
  popd
  exit /b 1
)
python tools\preview.py >> evidence\host-replay-001.log 2>&1
set "RC=%ERRORLEVEL%"
type evidence\host-replay-001.log
popd
exit /b %RC%
