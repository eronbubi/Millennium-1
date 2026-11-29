<#
.SYNOPSIS
    Runs a Python script inside the Unreal editor and prints its report lines.

.DESCRIPTION
    Starts the editor in command-line mode, executes the script and exits.
    Lines the script logs with the prefix "MIL_" are printed, together with
    Python errors. The complete log goes to Tools/_out/unreal_python.log.

.EXAMPLE
    .\Tools\RunUnrealPython.ps1 Tools\unreal\build_content.py
#>
param(
    [Parameter(Mandatory = $true)][string]$Script,
    [string]$EngineDir = 'C:\Program Files\Epic Games\UE_5.8',
    [switch]$WithRendering
)

$root = Split-Path -Parent $PSScriptRoot
$outDir = Join-Path $PSScriptRoot '_out'
New-Item -ItemType Directory -Force $outDir | Out-Null

$log = Join-Path $outDir 'unreal_python.log'
$exe = Join-Path $EngineDir 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = Join-Path $root 'Millennium.uproject'
$scriptPath = (Resolve-Path $Script).Path.Replace('\', '/')

if (Test-Path $log) { Clear-Content $log }

$rendering = if ($WithRendering) { '' } else { '-nullrhi' }
$arguments = "`"$project`" -ExecutePythonScript=`"$scriptPath`" -unattended -nopause -nosplash -nosound $rendering -abslog=`"$log`""
$process = Start-Process -FilePath $exe -ArgumentList $arguments -Wait -PassThru -WindowStyle Hidden
$code = $process.ExitCode

if (-not (Test-Path $log)) {
    Write-Output "No log was written. exit=$code"
    exit 2
}

$lines = @(Get-Content $log)
$lines | Where-Object { $_ -match 'MIL_[A-Z]+ ' } | ForEach-Object { ($_ -replace '^.*?(MIL_[A-Z]+ )', '$1') }

$problems = @($lines | Where-Object { $_ -match 'LogPython: Error|Traceback|Fatal error|Unhandled Exception|Assertion failed' })
if ($problems.Count -gt 0) {
    Write-Output '--- problems ---'
    $problems | Select-Object -First 40
}

Write-Output "exit=$code lines=$($lines.Count) log=$log"
exit $code
