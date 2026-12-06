$ErrorActionPreference = 'Stop'
$result = & "$PSScriptRoot/../summarize_perf.ps1" -CsvPath "$PSScriptRoot/perf_fixture.csv" -LastSeconds 1 | ConvertFrom-Json
function Assert-Near($actual, $expected, $label) {
    if ([Math]::Abs($actual - $expected) -gt 0.000001) {
        throw "$label : esperado $expected; recibido $actual"
    }
}
Assert-Near $result.Frames 3 'Número de cuadros'
Assert-Near $result.InvalidDurationRows 1 'Duraciones inválidas'
Assert-Near $result.Seconds 0.06 'Duración'
Assert-Near $result.AverageFps 50 'Media FPS'
Assert-Near $result.OnePercentLowFps (1000/30) '1% low'
Assert-Near $result.PointOnePercentLowFps (1000/30) '0.1% low'
Assert-Near $result.FrameMs.P50 20 'p50'
Assert-Near $result.FrameMs.P95 30 'p95'
Assert-Near $result.FrameMs.P99 30 'p99'
Assert-Near $result.GpuIntervalMs.P50 2 'GPU us a ms'
if ($null -ne $result.RenderTargetUpdateCpuMs) { throw 'Una columna ausente no debe informarse como cero.' }
'PASS: percentiles, lows, unidades, duraciones inválidas y columnas opcionales.'
