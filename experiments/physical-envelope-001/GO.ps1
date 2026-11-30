param(
    [ValidateRange(1, 7200)][int]$StressSeconds = 600,
    [ValidateSet('O2', 'O3')][string]$Profile = 'O3',
    [ValidateRange(0, 5)][int]$Mode = 5,
    [ValidateSet(4, 8, 16)][int]$Rows = 8,
    [ValidateRange(1, 7200)][int]$CompositeStressSeconds = 420,
    [ValidateRange(0, 5)][int]$CompositeMode = 3,
    [ValidateRange(1, 7200)][int]$MaskStressSeconds = 240,
    [string]$Firmware = ''
)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$pythonExe = 'C:\cyd-diviner\.venv\Scripts\python.exe'
$captureDir = Join-Path 'evidence' ('campaign-' + $Profile.ToLowerInvariant() + '-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
$firmware = if ($Firmware) { $Firmware } else {
    Join-Path 'evidence\core-masks-image' ('firmware-' + $Profile.ToLowerInvariant() + '.bin')
}
$commandTimeout = [Math]::Max(1800, [Math]::Max([Math]::Max($StressSeconds, $CompositeStressSeconds), $MaskStressSeconds) + 120)
& $pythonExe tools\capture.py --profile $Profile --firmware $firmware --output $captureDir --timeout $commandTimeout --commands REBOOT "MODE $Mode" "ROWS $Rows" ID SELFTEST VERIFY MEM KERNELS OPT LCD PARTIAL SCENES CORES SCROLL "MODE $CompositeMode" "ROWS $Rows" ID COMPCHECK MASKCHECK COMPBLEND COMPKERNELS COMPOSITE MASKKERNELS MASKFRAMES "COMPSTRESS $CompositeStressSeconds" "MASKSTRESS $MaskStressSeconds" SELFTEST VERIFY COMPCHECK MASKCHECK MEM "MODE $Mode" "ROWS $Rows" "STRESS $StressSeconds" SELFTEST VERIFY MEM
if ($LASTEXITCODE -ne 0) { throw 'Capture failed; inspect receipt.json and serial evidence before resuming.' }
& $pythonExe tools\analyze.py $captureDir
if ($LASTEXITCODE -ne 0) { throw 'Analysis failed.' }
Write-Output "Capture complete and CYD idle: $captureDir"
