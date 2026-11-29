<#
.SYNOPSIS
    Speaks every dialogue line with Qwen3-TTS and writes the WAV files to Art/Audio/VO.

.DESCRIPTION
    Needs a Python environment with the qwen-tts package and a Qwen3-TTS
    CustomVoice model. Both paths are read from Tools/voice/local.json, which
    is not part of the repository:

        { "python": "C:\\path\\to\\.venv\\Scripts\\python.exe",
          "model":  "C:\\path\\to\\Qwen3-TTS-12Hz-0.6B-CustomVoice" }

    Only lines that are new or changed are generated. Afterwards run
    Tools\RunUnrealPython.ps1 Tools\unreal\import_voices.py to bring them
    into the game.

.EXAMPLE
    .\Tools\GenerateVoices.ps1
    .\Tools\GenerateVoices.ps1 -Force
    .\Tools\GenerateVoices.ps1 -Only r1_osric
#>
param(
    [string]$Python,
    [string]$Model,
    [string]$Only = '',
    [switch]$Force
)

$root = Split-Path -Parent $PSScriptRoot
$localFile = Join-Path $PSScriptRoot 'voice\local.json'
if (Test-Path $localFile) {
    $local = Get-Content $localFile -Raw | ConvertFrom-Json
    if (-not $Python) { $Python = $local.python }
    if (-not $Model) { $Model = $local.model }
}

if (-not $Python -or -not (Test-Path $Python)) {
    Write-Output 'No Python with qwen-tts found. Set "python" in Tools/voice/local.json or pass -Python.'
    exit 2
}
if (-not $Model) {
    Write-Output 'No model given. Set "model" in Tools/voice/local.json or pass -Model.'
    exit 2
}

$arguments = @((Join-Path $PSScriptRoot 'voice\generate_voices.py'), '--model', $Model)
if ($Only) { $arguments += @('--only', $Only) }
if ($Force) { $arguments += '--force' }

$env:PYTHONIOENCODING = 'utf-8'
& $Python @arguments
exit $LASTEXITCODE
