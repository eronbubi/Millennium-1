<#
.SYNOPSIS
    Compiles the Millennium C++ code with UnrealBuildTool.

.DESCRIPTION
    Writes the complete compiler output to Tools/_out and prints only the
    errors, the warnings and the last lines, so the result is easy to read.

.EXAMPLE
    .\Tools\Build.ps1
    .\Tools\Build.ps1 -Target Millennium -Configuration Shipping
#>
param(
    [string]$Target = 'MillenniumEditor',
    [string]$Configuration = 'Development',
    [string]$EngineDir = 'C:\Program Files\Epic Games\UE_5.8'
)

$root = Split-Path -Parent $PSScriptRoot
$outDir = Join-Path $PSScriptRoot '_out'
New-Item -ItemType Directory -Force $outDir | Out-Null

$log = Join-Path $outDir "build_$Target.log"
$bat = Join-Path $EngineDir 'Engine\Build\BatchFiles\Build.bat'
$project = Join-Path $root 'Millennium.uproject'

if (-not (Test-Path $bat)) {
    Write-Output "Unreal Engine not found at $EngineDir"
    exit 2
}

& $bat $Target Win64 $Configuration "-Project=$project" -WaitMutex -NoHotReload > $log
$code = $LASTEXITCODE

$lines = @(Get-Content $log)
$issues = @($lines | Where-Object {
    $_ -match ': (fatal )?error |: error:|error [A-Z]+\d+:|: warning |warning [A-Z]+\d+:|BuildException|ERROR:|Unhandled exception'
} | Select-Object -Unique)

Write-Output "exit=$code lines=$($lines.Count) issues=$($issues.Count) log=$log"
if ($issues.Count -gt 0) {
    Write-Output '--- issues ---'
    $issues | Select-Object -First 60
}
Write-Output '--- tail ---'
$lines | Select-Object -Last 12
exit $code
