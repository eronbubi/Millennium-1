<#
.SYNOPSIS
    Starts the game, lets a bot fight as Eskil, and reports what happened.

.DESCRIPTION
    Opens the game in a window with real rendering, runs the console command
    "Mil.SmokeTest", and waits until the game quits by itself. Screenshots are
    written to Tools/_out/smoke, the complete log to Tools/_out/smoke.log.

.EXAMPLE
    .\Tools\RunSmokeTest.ps1
    .\Tools\RunSmokeTest.ps1 -Seconds 60
#>
param(
    [int]$Seconds = 25,
    [string]$Map = '/Game/Maps/L_Graybox',
    [string]$EngineDir = 'C:\Program Files\Epic Games\UE_5.8',
    [switch]$ShowHits
)

$root = Split-Path -Parent $PSScriptRoot
$outDir = Join-Path $PSScriptRoot '_out'
$shotDir = Join-Path $outDir 'smoke'
New-Item -ItemType Directory -Force $shotDir | Out-Null
Get-ChildItem $shotDir -Filter 'shot_*.png' | Remove-Item -Confirm:$false

$log = Join-Path $outDir 'smoke.log'
$exe = Join-Path $EngineDir 'Engine\Binaries\Win64\UnrealEditor.exe'
$project = Join-Path $root 'Millennium.uproject'

if (Test-Path $log) { Clear-Content $log }

$arguments = "`"$project`" $Map -game -RenderOffscreen -ResX=1280 -ResY=720 -nosplash -nosound -unattended -nopause -ExecCmds=`"Mil.SmokeTest $Seconds`" -abslog=`"$log`""
$process = Start-Process -FilePath $exe -ArgumentList $arguments -PassThru

# The game quits by itself. Give it generous time for the first shader compile.
$timeoutMs = ($Seconds + 420) * 1000
if (-not $process.WaitForExit($timeoutMs)) {
    Stop-Process -Id $process.Id -Force
    Write-Output "Timed out after $($timeoutMs / 1000) seconds; the game was closed."
}

if (-not (Test-Path $log)) {
    Write-Output 'No log was written.'
    exit 2
}

$lines = @(Get-Content $log)
$smoke = @($lines | Where-Object { $_ -match 'MIL_SMOKE ' } | ForEach-Object { ($_ -replace '^.*?(MIL_SMOKE )', '$1') })
$hits = @($smoke | Where-Object { $_ -match '^MIL_SMOKE hit ' })

if ($ShowHits) { $hits }
$smoke | Where-Object { $_ -notmatch '^MIL_SMOKE hit ' }
Write-Output "hit_events=$($hits.Count)"

$problems = @($lines | Where-Object { $_ -match 'Fatal error|Unhandled Exception|Assertion failed|Ensure condition failed|LogMillennium: (Error|Warning)' })
if ($problems.Count -gt 0) {
    Write-Output '--- problems ---'
    $problems | Select-Object -First 30
}

Get-ChildItem $shotDir -Filter 'shot_*.png' | ForEach-Object { "screenshot $($_.Name) $($_.Length) bytes" }

$summary = @($smoke | Where-Object { $_ -match '^MIL_SMOKE summary ' })
if ($summary.Count -eq 0) { exit 1 }
exit 0
