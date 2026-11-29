<#
.SYNOPSIS
    Runs the automated gameplay tests without opening the editor window.

.DESCRIPTION
    Starts the Unreal editor in command-line mode without rendering, runs every
    automation test whose name starts with the filter, and prints one line per
    test plus a summary. The complete log goes to Tools/_out/tests.log.

.EXAMPLE
    .\Tools\RunTests.ps1
    .\Tools\RunTests.ps1 -Filter Millennium.Echo
#>
param(
    [string]$Filter = 'Millennium',
    [string]$EngineDir = 'C:\Program Files\Epic Games\UE_5.8'
)

$root = Split-Path -Parent $PSScriptRoot
$outDir = Join-Path $PSScriptRoot '_out'
New-Item -ItemType Directory -Force $outDir | Out-Null

$log = Join-Path $outDir 'tests.log'
$exe = Join-Path $EngineDir 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = Join-Path $root 'Millennium.uproject'

if (Test-Path $log) { Clear-Content $log }

$arguments = "`"$project`" -ExecCmds=`"Automation RunTests $Filter;Quit`" -unattended -nopause -nosplash -nullrhi -nosound -abslog=`"$log`""
$process = Start-Process -FilePath $exe -ArgumentList $arguments -Wait -PassThru -WindowStyle Hidden
$code = $process.ExitCode

if (-not (Test-Path $log)) {
    Write-Output "No log was written. exit=$code"
    exit 2
}

$lines = @(Get-Content $log)
$pattern = 'Test Completed\. Result=\{(?<result>[^}]*)\} Name=\{(?<name>[^}]*)\} Path=\{(?<path>[^}]*)\}'
$passed = 0
$failed = 0
foreach ($line in $lines) {
    $match = [regex]::Match($line, $pattern)
    if ($match.Success) {
        $result = $match.Groups['result'].Value
        if ($result -eq 'Success') { $passed++ } else { $failed++ }
        Write-Output ("{0,-8} {1}" -f $result, $match.Groups['path'].Value)
    }
}

$problems = @($lines | Where-Object { $_ -match 'LogAutomationController: (Error|Warning)|Fatal error|Unhandled Exception|Assertion failed|Ensure condition failed' })
if ($problems.Count -gt 0) {
    Write-Output '--- problems ---'
    $problems | Select-Object -First 40
}

Write-Output "passed=$passed failed=$failed exit=$code lines=$($lines.Count) log=$log"
if ($failed -gt 0 -or $passed -eq 0) { exit 1 }
exit 0
