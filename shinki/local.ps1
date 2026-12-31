param([string]$CoreKit = $env:SHINKI_COREKIT_ROOT)
$ErrorActionPreference = "Stop"
Set-Location "$PSScriptRoot/.."
if (!$CoreKit) { $CoreKit = "../corekit" }
$dest = Join-Path $PWD ("out/candidate-" + [guid]::NewGuid().ToString("N"))
python -B .shinki/local-native.py $CoreKit x86_64-pc-windows-msvc $dest
if ($LASTEXITCODE) { throw "CoreKit staging failed" }
