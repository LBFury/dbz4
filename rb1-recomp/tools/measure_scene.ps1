# Measures a running rb1.exe from the outside: per-thread CPU, process CPU and
# GPU clock/utilisation, without touching the game window or its focus.
# Put the scene on screen first, then run this. PresentMon is optional.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][int]$ProcessId,
    [ValidateRange(2, 600)][int]$Seconds = 25,
    [string]$PresentMon,
    [string]$OutputCsv
)
$ErrorActionPreference = 'Stop'
$process = Get-Process -Id $ProcessId
if ($process.ProcessName -ne 'rb1') { throw "PID $ProcessId no es rb1.exe" }

$presentJob = $null
if ($PresentMon -and $OutputCsv) {
    $presentArgs = @('--process_id', $ProcessId, '--output_file', "`"$OutputCsv`"", '--timed', $Seconds,
        '--terminate_after_timed', '--no_console_stats', '--stop_existing_session')
    $presentJob = Start-Process -FilePath $PresentMon -ArgumentList $presentArgs -PassThru -WindowStyle Hidden
}

$before = @{}
foreach ($thread in $process.Threads) { try { $before[$thread.Id] = $thread.TotalProcessorTime.TotalMilliseconds } catch {} }
$processBefore = $process.TotalProcessorTime.TotalMilliseconds
$watch = [Diagnostics.Stopwatch]::StartNew()
$clocks = @(); $usage = @(); $power = @()
while ($watch.Elapsed.TotalSeconds -lt $Seconds) {
    $smi = & nvidia-smi --query-gpu=clocks.gr,utilization.gpu,power.draw --format=csv,noheader,nounits 2>$null
    if ($smi) { $f = ($smi | Select-Object -First 1).Split(','); $clocks += [double]$f[0]; $usage += [double]$f[1]; $power += [double]$f[2] }
    Start-Sleep -Milliseconds 1000
}
$elapsed = $watch.Elapsed.TotalMilliseconds
$process.Refresh()
$rows = foreach ($thread in $process.Threads) {
    try {
        $now = $thread.TotalProcessorTime.TotalMilliseconds
        $was = 0.0; if ($before.ContainsKey($thread.Id)) { $was = $before[$thread.Id] }
        $pct = 100.0 * ($now - $was) / $elapsed
        if ($pct -ge 1) { [pscustomobject]@{ Tid = $thread.Id; CorePercent = [Math]::Round($pct, 1) } }
    } catch {}
}
[pscustomobject]@{
    Seconds          = [Math]::Round($elapsed / 1000, 2)
    ProcessCorePct   = [Math]::Round(100.0 * ($process.TotalProcessorTime.TotalMilliseconds - $processBefore) / $elapsed, 1)
    GpuClockMHz      = $(if ($clocks) { [Math]::Round(($clocks | Measure-Object -Average).Average) })
    GpuUtilPct       = $(if ($usage) { [Math]::Round(($usage | Measure-Object -Average).Average, 1) })
    GpuWatts         = $(if ($power) { [Math]::Round(($power | Measure-Object -Average).Average, 1) })
    WorkingSetMiB    = [Math]::Round($process.WorkingSet64 / 1MB)
    PrivateMiB       = [Math]::Round($process.PrivateMemorySize64 / 1MB)
} | Format-List
$rows | Sort-Object CorePercent -Descending | Select-Object -First 10 | Format-Table -AutoSize
if ($presentJob) { [void]$presentJob.WaitForExit(15000) }
