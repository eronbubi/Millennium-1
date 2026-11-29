<#
.SYNOPSIS
    Copies Epic-owned content from the local Unreal Engine install into the project.

.DESCRIPTION
    The mannequin character and its animations ship with the engine templates.
    They are used as placeholders for the graybox and must not be committed to
    this public repository, so they are copied locally instead.
    Existing files are kept; nothing is deleted or overwritten.
#>
param(
    [string]$EngineDir = 'C:\Program Files\Epic Games\UE_5.8'
)

$root = Split-Path -Parent $PSScriptRoot
$source = Join-Path $EngineDir 'Templates\TemplateResources\High\Characters\Content\Mannequins'
$target = Join-Path $root 'Content\Characters\Mannequins'

if (-not (Test-Path $source)) {
    Write-Output "Mannequin content not found at $source"
    exit 2
}

New-Item -ItemType Directory -Force $target | Out-Null

$copied = 0
$skipped = 0
foreach ($file in Get-ChildItem $source -Recurse -File) {
    $relative = $file.FullName.Substring($source.Length).TrimStart('\')
    $destination = Join-Path $target $relative
    if (Test-Path $destination) {
        $skipped++
        continue
    }
    New-Item -ItemType Directory -Force (Split-Path -Parent $destination) | Out-Null
    Copy-Item $file.FullName $destination
    $copied++
}

Write-Output "Mannequins: copied=$copied skipped=$skipped target=$target"
