#!/usr/bin/env python3
"""Run Demucs locally and create vocals, source stems, and an instrumental mix."""
from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser(description="Separação local de stems com Demucs")
    parser.add_argument("audio", type=Path, help="Arquivo WAV, MP3, FLAC, OGG ou M4A")
    parser.add_argument("--output", type=Path, default=Path("SIMPLESVS-Stems"))
    parser.add_argument("--mode", choices=("backing", "four", "six"), default="backing",
                        help="backing: vocal + instrumental; four: quatro stems; six: seis stems")
    parser.add_argument("--device", choices=("auto", "cpu", "cuda"), default="auto")
    args = parser.parse_args()

    audio = args.audio.expanduser().resolve()
    if not audio.is_file():
        parser.error(f"Arquivo não encontrado: {audio}")
    try:
        import torch
        import torchaudio
    except ImportError:
        print("Instale as dependências com: python -m pip install -r Tools/requirements-ai.txt", file=sys.stderr)
        return 2

    device = args.device
    if device == "auto":
        device = "cuda" if torch.cuda.is_available() else "cpu"
    if device == "cuda" and not torch.cuda.is_available():
        print("CUDA não está disponível nesta instalação do PyTorch; use --device cpu ou reinstale PyTorch CUDA.", file=sys.stderr)
        return 2

    model = "htdemucs_6s" if args.mode == "six" else "htdemucs"
    output = args.output.expanduser().resolve()
    command = [sys.executable, "-m", "demucs", "--device", device, "-n", model, "-o", str(output), str(audio)]
    print("Separando localmente; a primeira execução pode baixar o modelo Demucs.")
    result = subprocess.run(command, check=False)
    if result.returncode:
        return result.returncode

    stem_dir = output / model / audio.stem
    if not stem_dir.is_dir():
        print(f"Diretório de stems não encontrado: {stem_dir}", file=sys.stderr)
        return 3
    names = ["vocals", "drums", "bass", "other"]
    if args.mode == "six":
        names.extend(("guitar", "piano"))
    existing = [stem_dir / f"{name}.wav" for name in names if (stem_dir / f"{name}.wav").exists()]
    if not existing:
        print("O Demucs concluiu sem gerar arquivos WAV reconhecidos.", file=sys.stderr)
        return 3

    # Keep every Demucs stem in the output folder and sum the non-vocal stems.
    waveforms = []
    sample_rate = None
    for path in existing:
        waveform, rate = torchaudio.load(str(path))
        if sample_rate is None:
            sample_rate = rate
        if rate != sample_rate:
            raise RuntimeError("Os stems estão com taxas de amostragem diferentes.")
        waveforms.append((path.stem, waveform))
    accompaniment = [wave for name, wave in waveforms if name != "vocals"]
    if accompaniment:
        mix = torch.stack(accompaniment).sum(dim=0)
        peak = mix.abs().max().item()
        if peak > 1.0:
            mix = mix / peak
        torchaudio.save(str(stem_dir / "instrumental.wav"), mix, sample_rate)
    print(f"Concluído. Stems em: {stem_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
