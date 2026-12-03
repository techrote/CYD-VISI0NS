param([int]$StressSeconds = 600)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$pythonExe = 'C:\cyd-diviner\.venv\Scripts\python.exe'
$captureDir = Join-Path 'evidence' ('campaign-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
$commandTimeout = [Math]::Max(1800, $StressSeconds + 60)
& $pythonExe tools\capture.py --output $captureDir --timeout $commandTimeout --commands ID SELFTEST MEM KERNELS LCD PARTIAL SCENES CORES SCROLL "STRESS $StressSeconds" SELFTEST MEM
if ($LASTEXITCODE -ne 0) { throw 'Capture failed; inspect receipt.json and serial evidence before resuming.' }
& $pythonExe tools\analyze.py $captureDir
if ($LASTEXITCODE -ne 0) { throw 'Analysis failed.' }
Write-Output "Capture complete and CYD idle: $captureDir"
