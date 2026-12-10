param([switch]$Cuda)
$ErrorActionPreference = 'Stop'
$appFolder = Join-Path $env:APPDATA 'SIMPLESVS'
$venv = Join-Path $appFolder 'venv'
if (-not (Get-Command py -ErrorAction SilentlyContinue)) {
    throw 'Instale o Python 3.10 ou 3.11 (64 bits) e habilite o launcher py.exe.'
}
$pyVersion = py -0p | Select-String -Pattern '3\.11'
if (-not $pyVersion) { throw 'Instale Python 3.11 (64 bits) com o launcher py.exe.' }
if (-not (Test-Path (Join-Path $venv 'Scripts/python.exe'))) {
    py -3.11 -m venv $venv
}
$python = Join-Path $venv 'Scripts/python.exe'
& $python -m pip install --upgrade pip
if ($Cuda) {
    & $python -m pip install torch==2.0.1 torchaudio==2.0.2 --index-url https://download.pytorch.org/whl/cu118
} else {
    & $python -m pip install torch==2.0.1 torchaudio==2.0.2 --index-url https://download.pytorch.org/whl/cpu
}
& $python -m pip install -r (Join-Path $PSScriptRoot 'requirements-ai.txt')
New-Item -ItemType Directory -Force -Path (Join-Path $appFolder 'Tools') | Out-Null
Copy-Item (Join-Path $PSScriptRoot 'separate_stems.py') (Join-Path $appFolder 'Tools\separate_stems.py') -Force
Copy-Item (Join-Path $PSScriptRoot 'transcribe_local.py') (Join-Path $appFolder 'Tools\transcribe_local.py') -Force
if (-not (Get-Command ffmpeg -ErrorAction SilentlyContinue)) {
    Write-Warning 'FFmpeg não foi encontrado no PATH. WAV funciona direto; para MP3/FLAC/OGG instale FFmpeg e abra um novo terminal.'
}
Write-Host "Pronto. O REAPER pode chamar a transcrição e a separação localmente. Python: $python"
