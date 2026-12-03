param([switch]$PlanOnly)

$ErrorActionPreference = 'Stop'
$RepoRoot = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\..\..'))
$SweepTool = Join-Path $RepoRoot 'experiments\physical-envelope-001\tools\retro_param_sweep.py'
$Firmware = Join-Path $PSScriptRoot 'firmware-o3.bin'
$ExpectedSha256 = '52994501c944adfd5f9ac0341f64657d43f844b0a660efa29f3df06caf15644e'
$ActualSha256 = (Get-FileHash -LiteralPath $Firmware -Algorithm SHA256).Hash.ToLowerInvariant()
if ($ActualSha256 -ne $ExpectedSha256) {
    throw "Candidate image hash mismatch: $ActualSha256"
}

$Transports = @(
    @{ Name = 'stream16-p0'; Transfer = 'stream'; Rows = 16; Pipe = 0 },
    @{ Name = 'stream16-p1'; Transfer = 'stream'; Rows = 16; Pipe = 1 },
    @{ Name = 'direct16-p1'; Transfer = 'direct'; Rows = 16; Pipe = 1 },
    @{ Name = 'stream8-p1'; Transfer = 'stream'; Rows = 8; Pipe = 1 },
    @{ Name = 'stream4-p1'; Transfer = 'stream'; Rows = 4; Pipe = 1 },
    @{ Name = 'direct4-p1'; Transfer = 'direct'; Rows = 4; Pipe = 1 },
    @{ Name = 'stream4-p0'; Transfer = 'stream'; Rows = 4; Pipe = 0 },
    @{ Name = 'legacy4-p0'; Transfer = 'legacy'; Rows = 4; Pipe = 0 }
)

foreach ($Transport in $Transports) {
    $Output = Join-Path $PSScriptRoot "physical-ab-004-specialized-signgated-$($Transport.Name)"
    if (-not $PlanOnly -and (Test-Path -LiteralPath $Output)) {
        throw "Refusing to overwrite existing evidence: $Output"
    }

    $SweepArgs = @(
        $SweepTool,
        '--firmware', $Firmware,
        '--profile', 'O3',
        '--target-fps', '16',
        '--output', $Output,
        '--set', 'phase=0',
        '--set', 'speed=4',
        '--set', 'hue=128',
        '--set', 'scale_q8=512',
        '--set', 'layers=3',
        '--set', 'blend=3',
        '--set', 'detail=1',
        '--frames', '120',
        '--repetitions', '5',
        '--transfer', $Transport.Transfer,
        '--rows', [string]$Transport.Rows,
        '--pipe', [string]$Transport.Pipe,
        '--snapshot',
        '--snapshot-before'
    )
    if ($PlanOnly) {
        $SweepArgs += '--plan-only'
    } else {
        $SweepArgs += '--leave-live'
    }

    Write-Host "PFX transport cohort: $($Transport.Name)"
    & python @SweepArgs
    if ($LASTEXITCODE -ne 0) {
        throw "PFX transport cohort failed: $($Transport.Name), exit $LASTEXITCODE"
    }
}

Write-Host "All eight PFX transport configurations completed or plan-checked."
