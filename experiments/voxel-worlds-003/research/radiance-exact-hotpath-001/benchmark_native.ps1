param(
  [Parameter(Mandatory=$true)][string]$BaselineExe,
  [Parameter(Mandatory=$true)][string]$CandidateExe,
  [Parameter(Mandatory=$true)][string]$OutputDirectory,
  [int]$Samples=60,
  [int]$Warmup=12
)
$ErrorActionPreference = 'Stop'
$null = New-Item -ItemType Directory -Force -Path $OutputDirectory
$scenes = @('radiance-polar','radiance-nebula','radiance-expeditions')
$variants = @(@{name='baseline'; exe=$BaselineExe},@{name='candidate'; exe=$CandidateExe})
$rows = [System.Collections.Generic.List[object]]::new()
foreach ($family in 0..2) {
  foreach ($preset in 0..2) {
    $params = switch ($preset) {
      0 { @{x='0.5'; y='0.5'} }
      1 { @{x='0.0'; y='1.0'} }
      2 { @{x='1.0'; y='0.0'} }
    }
    $palette = (($family * 3 + $preset) % 8)
    foreach ($compute in 0..1) {
      foreach ($variant in $variants) {
        $scene = $scenes[$family]
        $samplePath = Join-Path $OutputDirectory ("{0}-{1}-p{2}-c{3}.csv" -f $variant.name,$scene,$preset,$compute)
        $summary = & $variant.exe benchmark --scene $scene --preset $preset --palette $palette --warmup $Warmup --samples $Samples --compute $compute --x $params.x --y $params.y --out $samplePath | ConvertFrom-Json
        if ($LASTEXITCODE -ne 0 -or $summary.scenes.Count -ne 1) { throw "Benchmark failed for $($variant.name) $scene preset $preset compute $compute" }
        $result = $summary.scenes[0]
        $rows.Add([pscustomobject]@{
          variant=$variant.name; scene=$scene; preset=$preset; palette=$palette; compute=$compute
          x=$params.x; y=$params.y; samples=$Samples; warmup=$Warmup
          sim_p50_us=$result.sim_p50_us; sim_p99_us=$result.sim_p99_us; sim_max_us=$result.sim_max_us
          raster_p50_us=$result.raster_p50_us; raster_p99_us=$result.raster_p99_us; raster_max_us=$result.raster_max_us
          arena_bytes=$result.arena_bytes; frame_csv=(Split-Path -Leaf $samplePath)
        })
      }
    }
  }
}
$rows | Export-Csv -Encoding utf8 (Join-Path $OutputDirectory 'summary.csv')
$rows | Format-Table variant,scene,preset,compute,sim_p50_us,sim_p99_us,raster_p50_us,raster_p99_us,arena_bytes -AutoSize
