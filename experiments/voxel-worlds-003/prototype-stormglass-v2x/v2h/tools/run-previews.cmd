@echo off
setlocal
set "HERE=%~dp0.."
pushd "%HERE%"
if errorlevel 1 exit /b 1
python tools\preview.py > evidence\host-replay-001.log 2>&1
set "RC=%ERRORLEVEL%"
type evidence\host-replay-001.log
popd
exit /b %RC%
