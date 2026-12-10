param([switch]$Cuda)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$venv = Join-Path $root '.venv-ai'
if (-not (Get-Command py -ErrorAction SilentlyContinue)) {
    throw 'Instale o Python 3.10 ou 3.11 (64 bits) e habilite o launcher py.exe.'
}
if (-not (Test-Path (Join-Path $venv 'Scripts/python.exe'))) {
    py -3 -m venv $venv
}
$python = Join-Path $venv 'Scripts/python.exe'
& $python -m pip install --upgrade pip
if ($Cuda) {
    & $python -m pip install torch==2.0.1 torchaudio==2.0.2 --index-url https://download.pytorch.org/whl/cu118
} else {
    & $python -m pip install torch==2.0.1 torchaudio==2.0.2 --index-url https://download.pytorch.org/whl/cpu
}
& $python -m pip install -r (Join-Path $PSScriptRoot 'requirements-ai.txt')
if (-not (Get-Command ffmpeg -ErrorAction SilentlyContinue)) {
    Write-Warning 'FFmpeg não foi encontrado no PATH. WAV funciona direto; para MP3/FLAC/OGG instale FFmpeg e abra um novo terminal.'
}
Write-Host "Pronto. Execute: $python Tools/separate_stems.py <arquivo> --mode backing --device auto"
