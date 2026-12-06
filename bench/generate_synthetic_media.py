"""
Gerador reproduzível de mídia sintética calibrada para bancada M0 e C1 do lvMix.

Gera duas fontes numeradas (cam-a e cam-b) com contador de quadros, flash visual
e bipe de 1 kHz a 48 kHz, além de registrar SHA-256 e metadados ffprobe.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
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
            "-show_entries",
            "format=duration,size:stream=codec_type,codec_name,width,height,r_frame_rate,sample_rate",
            "-of",
            "json",
            str(path),
        ],
        capture_output=True,
        text=True,
        check=True,
    )
    return json.loads(proc.stdout)


def generate_source(
    out_path: Path,
    label: str,
    bg_color: str,
    duration_s: int,
    width: int = 1920,
    height: int = 1080,
    fps: int = 30,
) -> dict:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    font_path = Path("C:/Windows/Fonts/consola.ttf")
    if font_path.exists():
        vf = (
            f"drawtext=fontfile='C\\:/Windows/Fonts/consola.ttf':"
            f"text='{label} | pts=%{{pts\\:hms}} | n=%{{n}}':"
            f"fontcolor=white:fontsize={max(24, height // 24)}:x=40:y=40:box=1:boxcolor=black@0.6,"
            f"drawbox=x=0:y=0:w=iw:h=ih:color=white@0.85:t=fill:enable='lt(mod(t,5),0.1)'"
        )
    else:
        vf = "drawbox=x=0:y=0:w=iw:h=ih:color=white@0.85:t=fill:enable='lt(mod(t,5),0.1)'"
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
    return {
        "label": label,
        "path": str(out_path),
        "sha256": sha256_file(out_path),
        "probe": probe_media(out_path),
    }


def main() -> None:
    parser = argparse.ArgumentParser(description="Gera amostras sintéticas calibradas para o lvMix.")
    parser.add_argument("--out-dir", default="bench/artifacts", help="Diretório de saída dos vídeos sintéticos.")
    parser.add_argument("--duration", type=int, default=10, help="Duração em segundos (padrão: 10 s).")
    parser.add_argument("--width", type=int, default=1920)
    parser.add_argument("--height", type=int, default=1080)
    args = parser.parse_args()

    out_dir = Path(args.out_dir)
    cam_a = generate_source(out_dir / "source-cam-a.mp4", "CAM-A", "#162431", args.duration, args.width, args.height)
    cam_b = generate_source(out_dir / "source-cam-b.mp4", "CAM-B", "#233c35", args.duration, args.width, args.height)

    manifest = {
        "schema": 1,
        "duration_s": args.duration,
        "resolution": f"{args.width}x{args.height}@30",
        "audio": "48kHz stereo AAC",
        "sources": [cam_a, cam_b],
    }
    manifest_path = out_dir / "bench-manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2, ensure_ascii=False), encoding="utf-8")
    print(f"Bench gerado em {manifest_path}")


if __name__ == "__main__":
    main()
