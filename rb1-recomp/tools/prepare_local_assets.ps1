[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$ExtractedGame,
    [Parameter(Mandatory = $true)]
    [string]$AflDirectory
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$assets = Join-Path $projectRoot 'assets'
$x360 = Join-Path $ExtractedGame 'data\X360'
$pythonTool = Join-Path $PSScriptRoot 'extract_afs.py'

if (!(Test-Path -LiteralPath (Join-Path $ExtractedGame 'default.xex'))) {
    throw "default.xex was not found in $ExtractedGame"
}
New-Item -ItemType Directory -Force -Path (Join-Path $assets 'data\X360') | Out-Null
Copy-Item -LiteralPath (Join-Path $ExtractedGame 'default.xex') -Destination (Join-Path $assets 'default.xex') -Force

$packs = @(
    @{ Name = 'boot'; Archive = 'st_pack_boot_pt_x360.afs'; Index = 'st_pack_boot_pt_x360.afl' },
    @{ Name = 'game'; Archive = 'st_pack_game_pt_x360.afs'; Index = 'st_pack_game_pt_x360.afl' },
    @{ Name = 'progress'; Archive = 'st_pack_progress_pt_x360.afs'; Index = 'st_pack_progress_pt_x360.afl' },
    @{ Name = 'sound'; Archive = 'st_pack_sound_pt_x360.afs'; Index = 'st_pack_sound_pt_X360.afl' }
)

foreach ($pack in $packs) {
    $archive = Join-Path $x360 $pack.Archive
    $index = Join-Path $AflDirectory $pack.Index
    $output = Join-Path $assets ('data\X360\' + $pack.Name)
    if (!(Test-Path -LiteralPath $archive)) { throw "Archive not found: $archive" }
    if (!(Test-Path -LiteralPath $index)) { throw "AFL index not found: $index" }
    & python $pythonTool extract --archive $archive --index $index --output $output --overwrite
    if ($LASTEXITCODE -ne 0) { throw "Extraction failed for $($pack.Name)" }
}

Write-Host 'Directory-backed assets are ready in rb1-recomp\assets.'
