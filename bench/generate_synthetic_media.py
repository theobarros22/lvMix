"""
Gerador reproduzível de mídia sintética calibrada para bancada M0 e C1 do lvMix.

Gera:
- Duas fontes numeradas (source-cam-a.mp4, source-cam-b.mp4) em 1920x1080@30fps,
  com contador de quadros/PTS legível, flash visual a cada 5 s e bipe de 1 kHz a 48 kHz.
- Um tom contínuo de microfone separado (mic-continuous.wav, 440 Hz a 48 kHz estéreo)
  para detectar qualquer interrupção de áudio durante cortes visuais.
- Verificação automática da mídia decodificada via ffprobe/ffmpeg antes de emitir
  bench-manifest.json.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
from pathlib import Path


def sha256_file(path: Path, chunk_size: int = 1024 * 1024) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        while chunk := f.read(chunk_size):
            h.update(chunk)
    return h.hexdigest()


def probe_media(path: Path) -> dict:
    proc = subprocess.run(
        [
            "ffprobe",
            "-v",
            "error",
            "-count_frames",
            "-show_entries",
            "format=duration,size:stream=codec_type,codec_name,width,height,r_frame_rate,sample_rate,nb_read_frames",
            "-of",
            "json",
            str(path),
        ],
        capture_output=True,
        text=True,
        check=True,
    )
    return json.loads(proc.stdout)


def verify_decoded_to_eof(path: Path) -> None:
    """Decodifica o arquivo completo até EOF com ffmpeg -f null para garantir integridade."""
    subprocess.run(
        ["ffmpeg", "-v", "error", "-i", str(path), "-f", "null", "-"],
        capture_output=True,
        text=True,
        check=True,
    )


def find_monospace_font() -> Path:
    candidates = [
        Path("C:/Windows/Fonts/consola.ttf"),
        Path("C:/Windows/Fonts/cour.ttf"),
        Path("C:/Windows/Fonts/arial.ttf"),
    ]
    for c in candidates:
        if c.exists():
            return c
    raise FileNotFoundError("Nenhuma fonte TrueType encontrada em C:/Windows/Fonts para renderizar o contador de quadros.")


def generate_source(
    out_path: Path,
    label: str,
    bg_color: str,
    duration_s: int,
    font_path: Path,
    width: int = 1920,
    height: int = 1080,
    fps: int = 30,
) -> dict:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    escaped_font = str(font_path).replace("\\", "/").replace(":", "\\:")
    vf = (
        f"drawtext=fontfile='{escaped_font}':"
        f"text='{label} | pts=%{{pts\\:hms}} | n=%{{n}}':"
        f"fontcolor=white:fontsize={max(24, height // 24)}:x=40:y=40:box=1:boxcolor=black@0.6,"
        f"drawbox=x=0:y=0:w=iw:h=ih:color=white@0.85:t=fill:enable='lt(mod(t,5),0.1)'"
    )
    af = "sine=frequency=1000:sample_rate=48000:beep_factor=4"

    cmd = [
        "ffmpeg",
        "-y",
        "-f",
        "lavfi",
        "-i",
        f"color=c={bg_color}:s={width}x{height}:r={fps}:d={duration_s}",
        "-f",
        "lavfi",
        "-i",
        af,
        "-t",
        str(duration_s),
        "-vf",
        vf,
        "-c:v",
        "libx264",
        "-preset",
        "ultrafast",
        "-pix_fmt",
        "yuv420p",
        "-g",
        str(fps * 2),
        "-c:a",
        "aac",
        "-ar",
        "48000",
        "-ac",
        "2",
        "-movflags",
        "+faststart",
        str(out_path),
    ]
    subprocess.run(cmd, capture_output=True, text=True, check=True)
    verify_decoded_to_eof(out_path)
    return {
        "label": label,
        "path": str(out_path),
        "sha256": sha256_file(out_path),
        "flash_cycle_s": 5.0,
        "probe": probe_media(out_path),
    }


def generate_continuous_mic_tone(out_path: Path, duration_s: int) -> dict:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    cmd = [
        "ffmpeg",
        "-y",
        "-f",
        "lavfi",
        "-i",
        f"sine=frequency=440:sample_rate=48000:duration={duration_s}",
        "-ac",
        "2",
        "-c:a",
        "pcm_s16le",
        str(out_path),
    ]
    subprocess.run(cmd, capture_output=True, text=True, check=True)
    verify_decoded_to_eof(out_path)
    return {
        "label": "MIC-CONTINUOUS-440HZ",
        "path": str(out_path),
        "sha256": sha256_file(out_path),
        "probe": probe_media(out_path),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description="Gera amostras sintéticas calibradas para o lvMix.")
    parser.add_argument("--out-dir", default="bench/artifacts", help="Diretório de saída dos vídeos sintéticos.")
    parser.add_argument("--duration", type=int, default=10, help="Duração em segundos (padrão: 10 s).")
    parser.add_argument("--width", type=int, default=1920)
    parser.add_argument("--height", type=int, default=1080)
    args = parser.parse_args()

    font_path = find_monospace_font()
    out_dir = Path(args.out_dir)

    cam_a = generate_source(out_dir / "source-cam-a.mp4", "CAM-A", "#162431", args.duration, font_path, args.width, args.height)
    cam_b = generate_source(out_dir / "source-cam-b.mp4", "CAM-B", "#233c35", args.duration, font_path, args.width, args.height)
    mic = generate_continuous_mic_tone(out_dir / "mic-continuous.wav", args.duration)

    manifest = {
        "schema": 1,
        "duration_s": args.duration,
        "resolution": f"{args.width}x{args.height}@30",
        "audio": "48kHz stereo AAC (fontes) + PCM S16LE 440Hz (tom contínuo)",
        "counter_font": font_path.name,
        "verified_eof": True,
        "sources": [cam_a, cam_b],
        "continuous_mic": mic,
    }
    manifest_path = out_dir / "bench-manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2, ensure_ascii=False), encoding="utf-8")
    print(f"Bench calibrado e verificado em {manifest_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
