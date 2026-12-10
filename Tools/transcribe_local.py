#!/usr/bin/env python3
"""Local Portuguese speech transcription to timestamped LRC using faster-whisper."""
from __future__ import annotations
import argparse
from pathlib import Path

def main() -> int:
    parser=argparse.ArgumentParser(description="Transcrever áudio localmente para LRC")
    parser.add_argument("audio",type=Path)
    parser.add_argument("--output",type=Path,default=Path("transcript.lrc"))
    parser.add_argument("--model",choices=("base","small","medium"),default="small")
    parser.add_argument("--device",choices=("auto","cpu","cuda"),default="auto")
    args=parser.parse_args()
    if not args.audio.is_file(): parser.error(f"Arquivo não encontrado: {args.audio}")
    try: from faster_whisper import WhisperModel
    except ImportError:
        parser.error("Instale as dependências com Tools/setup-ai.ps1")
    import torch
    device=args.device
    if device=="auto": device="cuda" if torch.cuda.is_available() else "cpu"
    model=WhisperModel(args.model,device=device,compute_type="float16" if device=="cuda" else "int8")
    segments,_=model.transcribe(str(args.audio),language="pt",vad_filter=True,word_timestamps=False)
    result=[]
    for segment in segments:
        text=segment.text.strip().replace("\n"," ")
        if text:
            cs=max(0,round(segment.start*100));result.append(f"[{cs//6000:02d}:{(cs//100)%60:02d}.{cs%100:02d}]{text}")
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_text("\n".join(result)+"\n",encoding="utf-8")
    print(f"LRC gravado: {args.output}")
    return 0
if __name__=="__main__": raise SystemExit(main())
