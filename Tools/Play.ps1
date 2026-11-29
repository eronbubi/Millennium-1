<#
.SYNOPSIS
    Starts the game in its own window, without opening the editor.

.DESCRIPTION
    Shrine  The first region as a graybox: tomb, shrine hall, courtyard and
            Warden Osric. This is the skeleton of the vertical slice.
    Graybox The combat arena with waves of enemies and every echo available.

    Close the window or press Alt+F4 to quit.

.EXAMPLE
    .\Tools\Play.ps1
    .\Tools\Play.ps1 -Level Graybox
#>
param(
    [ValidateSet('Shrine', 'Graybox')][string]$Level = 'Shrine',
    [int]$Width = 1600,
    [int]$Height = 900,
    [string]$EngineDir = 'C:\Program Files\Epic Games\UE_5.8'
)

$root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $EngineDir 'Engine\Binaries\Win64\UnrealEditor.exe'
$project = Join-Path $root 'Millennium.uproject'
$map = "/Game/Maps/L_$Level"

if (-not (Test-Path $exe)) {
    Write-Output "Unreal Engine not found at $EngineDir"
    exit 2
}

Start-Process -FilePath $exe -ArgumentList "`"$project`" $map -game -windowed -ResX=$Width -ResY=$Height -nosplash"
Write-Output "Started $map. The first start can take a minute while shaders compile."
