[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$CsvPath,
    [ValidateRange(1, 3600)][double]$LastSeconds = 60
)

# Run after disabling perf_log_csv or closing RB1 normally: the Windows
# runtime opens its CSV exclusively. Keep the chosen scene in the foreground
# for the entire measurement. No outliers or loading frames are discarded.
$ErrorActionPreference = 'Stop'
$rows = @(Import-Csv -LiteralPath $CsvPath)
if (-not $rows.Count -or -not ($rows[0].PSObject.Properties.Name -contains 'frame_time_us')) {
    throw 'CSV vacío o sin frame_time_us.'
}
$selected = [System.Collections.Generic.List[object]]::new()
$elapsedUs = 0.0
$invalidRows = 0
for ($i = $rows.Count - 1; $i -ge 0 -and $elapsedUs -lt $LastSeconds * 1000000; --$i) {
    $frameUs = [double]$rows[$i].frame_time_us
    if ($frameUs -le 0) { ++$invalidRows; continue }
    $selected.Add($rows[$i])
    $elapsedUs += $frameUs
}
if (-not $selected.Count) { throw 'No hay cuadros con duración positiva.' }

function Get-Percentile([double[]]$Sorted, [double]$Percentile) {
    # Nearest-rank percentile. Keep the same definition for every build.
    $index = [Math]::Max(0, [Math]::Ceiling($Sorted.Count * $Percentile) - 1)
    return $Sorted[$index]
}
function Get-Stats([string]$Column, [double]$Divisor = 1) {
    if (-not ($rows[0].PSObject.Properties.Name -contains $Column)) { return $null }
    [double[]]$values = @($selected | ForEach-Object { [double]$_.$Column / $Divisor } | Sort-Object)
    return [ordered]@{
        Mean = ($values | Measure-Object -Average).Average
        P50 = Get-Percentile $values 0.50
        P95 = Get-Percentile $values 0.95
        P99 = Get-Percentile $values 0.99
        Max = $values[-1]
    }
}
[double[]]$frameMs = @($selected | ForEach-Object { [double]$_.frame_time_us / 1000 } | Sort-Object -Descending)
function Get-LowFps([double]$Fraction) {
    $count = [int][Math]::Max(1, [Math]::Ceiling($frameMs.Count * $Fraction))
    $slowMeanMs = ($frameMs | Select-Object -First $count | Measure-Object -Average).Average
    return 1000 / $slowMeanMs
}

[ordered]@{
    Csv = (Resolve-Path -LiteralPath $CsvPath).Path
    Selection = 'Últimos segundos; escena y foco deben verificarse externamente'
    Frames = $selected.Count
    Seconds = $elapsedUs / 1000000
    InvalidDurationRows = $invalidRows
    AverageFps = $selected.Count * 1000000 / $elapsedUs
    OnePercentLowFps = Get-LowFps 0.01
    PointOnePercentLowFps = Get-LowFps 0.001
    FrameMs = Get-Stats 'frame_time_us' 1000
    GpuIntervalMs = Get-Stats 'gpu_frame_time_us' 1000
    CommandIntervalMs = Get-Stats 'gpu_command_cpu_time_us' 1000
    SubmissionCpuMs = Get-Stats 'gpu_submission_cpu_time_us' 1000
    FenceWaitMs = Get-Stats 'gpu_fence_wait_time_us' 1000
    TextureGpuMs = Get-Stats 'texture_load_gpu_time_us' 1000
    ResolveGpuMs = Get-Stats 'render_target_resolve_gpu_time_us' 1000
    RenderTargetUpdateCpuMs = Get-Stats 'render_target_update_cpu_time_us' 1000
    Draws = Get-Stats 'draw_calls'
    NewPipelines = Get-Stats 'pipelines_created'
    TextureLoads = Get-Stats 'texture_loads'
} | ConvertTo-Json -Depth 4
