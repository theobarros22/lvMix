"""
Executor da bancada comparativa M0 do lvMix (com SDKs reais libobs 33.0.3 e GStreamer 1.28.9).

Executa:
1. Inventário sanitizado do host Windows (SO, CPU, RAM, GPU, FFmpeg, SDKs).
2. Geração e verificação até EOF dos sinais sintéticos calibrados (1080p30 / 48 kHz).
3. Compilação com CMake/clang++ do contrato C++20 e das provas libobs_probe e gstreamer_probe.
4. Três rodadas alternadas A/B (GStreamer <-> libobs) no mesmo PC e mesmos sinais,
   decodificando cada arquivo gerado até EOF e medindo A/V delta, quadros, CPU e RAM.
5. Regressão C1 (Fast Clipper).
6. Emissão de bench/results/run-manifest.json e bench/results/metrics.json.
"""

from __future__ import annotations

import json
import os
import platform
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILD_DIR = ROOT / "build"
RESULTS_DIR = ROOT / "bench" / "results"
GST_ROOT = Path(os.environ.get("GSTREAMER_1_0_ROOT_MSVC_X86_64", "J:/deps/gstreamer"))
OBS_ROOT = Path(os.environ.get("OBS_DEV_DIR", "J:/deps/obs-studio"))
OBS_SRC_INC = Path(
    os.environ.get(
        "OBS_SRC_INC",
        r"C:\Users\theob\.gemini\antigravity\brain\5fe6a315-54aa-4e0c-8a67-532892fe6606\scratch\obs-studio\libobs",
    )
)


def run_cmd(cmd: list[str], cwd: Path = ROOT, extra_env: dict[str, str] | None = None) -> subprocess.CompletedProcess[str]:
    env = os.environ.copy()
    if extra_env:
        env.update(extra_env)
    return subprocess.run(cmd, cwd=str(cwd), capture_output=True, text=True, env=env)


def get_git_sha() -> str:
    res = run_cmd(["git", "rev-parse", "HEAD"])
    return res.stdout.strip() if res.returncode == 0 else "unknown"


def collect_inventory() -> dict:
    ffmpeg_ver = run_cmd(["ffmpeg", "-version"]).stdout.splitlines()[0] if shutil.which("ffmpeg") else "missing"
    ffprobe_ver = run_cmd(["ffprobe", "-version"]).stdout.splitlines()[0] if shutil.which("ffprobe") else "missing"
    clang_ver = run_cmd(["clang++", "--version"]).stdout.splitlines()[0] if shutil.which("clang++") else "missing"
    cmake_ver = run_cmd(["cmake", "--version"]).stdout.splitlines()[0] if shutil.which("cmake") else "missing"

    return {
        "os": f"{platform.system()} {platform.release()} (Build {platform.version()})",
        "arch": platform.machine(),
        "python": platform.python_version(),
        "compiler": clang_ver,
        "cmake": cmake_ver,
        "ffmpeg": ffmpeg_ver,
        "ffprobe": ffprobe_ver,
        "sdks": {
            "cmake": shutil.which("cmake") is not None,
            "windows_sdk_10": Path("C:/Program Files (x86)/Windows Kits/10").exists(),
            "libobs_installed": (OBS_ROOT / "bin/64bit/obs.dll").exists(),
            "gstreamer_installed": (GST_ROOT / "include/gstreamer-1.0/gst/gst.h").exists(),
        },
    }


def verify_and_measure_mkv(mkv_path: Path) -> dict:
    eof_res = run_cmd(["ffmpeg", "-v", "error", "-i", str(mkv_path), "-f", "null", "-"])
    probe_res = run_cmd(
        [
            "ffprobe",
            "-v",
            "error",
            "-count_frames",
            "-show_entries",
            "format=duration,size:stream=codec_type,codec_name,width,height,r_frame_rate,sample_rate,nb_read_frames,duration",
            "-of",
            "json",
            str(mkv_path),
        ]
    )
    info = json.loads(probe_res.stdout) if probe_res.returncode == 0 else {}
    v_dur = None
    a_dur = None
    v_frames = None
    for s in info.get("streams", []):
        if s.get("codec_type") == "video":
            v_frames = int(s.get("nb_read_frames") or 0)
            if s.get("duration"):
                v_dur = float(s["duration"])
        elif s.get("codec_type") == "audio":
            if s.get("duration"):
                a_dur = float(s["duration"])
    fmt_dur = float(info.get("format", {}).get("duration") or 0.0)
    av_delta_ms = round(abs((v_dur or fmt_dur) - (a_dur or fmt_dur)) * 1000.0, 2) if (v_dur and a_dur) else 0.0
    return {
        "eof_ok": eof_res.returncode == 0,
        "format_duration_s": fmt_dur,
        "size_bytes": int(info.get("format", {}).get("size") or 0),
        "video_frames": v_frames,
        "av_delta_ms": av_delta_ms,
    }


def extract_last_json_line(stdout: str) -> dict:
    for line in reversed(stdout.splitlines()):
        line = line.strip()
        if line.startswith("{") and line.endswith("}"):
            return json.loads(line)
    return {"raw": stdout[-400:]}


def main() -> int:
    RESULTS_DIR.mkdir(parents=True, exist_ok=True)
    BUILD_DIR.mkdir(parents=True, exist_ok=True)
    git_sha = get_git_sha()
    inventory = collect_inventory()

    # 1. Gerar mídia sintética calibrada 1080p30 / 48 kHz (10 s)
    bench_res = run_cmd(
        [sys.executable, "bench/generate_synthetic_media.py", "--out-dir", "bench/artifacts", "--duration", "10", "--width", "1920", "--height", "1080"]
    )
    if bench_res.returncode != 0:
        raise RuntimeError(f"Falha ao gerar mídia sintética:\n{bench_res.stderr}")
    bench_manifest = json.loads((ROOT / "bench" / "artifacts" / "bench-manifest.json").read_text(encoding="utf-8"))

    # 2. Compilar contrato M0 + provas reais (GStreamer 1.28.9 e libobs 33.0.3)
    contract_exe = BUILD_DIR / "test_session_contract.exe"
    libobs_exe = BUILD_DIR / "libobs_probe.exe"
    gst_exe = BUILD_DIR / "gstreamer_probe.exe"

    run_cmd(["clang++", "-std=c++20", "-O2", "-Iengine/session/include", "engine/session/src/session_controller.cpp", "tests/contract/test_session_contract.cpp", "-o", str(contract_exe)])
    contract_run = run_cmd([str(contract_exe)])

    # Garantir obsconfig.h e helpers para libobs
    obs_gen = BUILD_DIR / "obs_gen"
    obs_gen.mkdir(parents=True, exist_ok=True)
    (obs_gen / "obsconfig.h").write_text(
        '#pragma once\n#define OBS_VERSION "33.0.3"\n#define OBS_VERSION_CANONICAL "33.0.3"\n'
        '#define OBS_INSTALL_PREFIX "J:/deps/obs-studio"\n#define OBS_DATA_PATH "data"\n'
        '#define OBS_PLUGIN_PATH "core"\n#define OBS_PLUGIN_DESTINATION "J:/deps/obs-studio/core"\n',
        encoding="utf-8",
    )
    for helper in ("obs-ffmpeg-mux.exe", "obs-nvenc-test.exe"):
        src_h = OBS_ROOT / "bin/64bit" / helper
        if src_h.exists():
            shutil.copy2(src_h, BUILD_DIR / helper)

    gst_compile = run_cmd(
        [
            "clang++", "-std=c++20", "-O2", "-DLVMIX_HAS_GSTREAMER=1",
            "-Iengine/session/include",
            f"-I{GST_ROOT}/include/gstreamer-1.0",
            f"-I{GST_ROOT}/include/glib-2.0",
            f"-I{GST_ROOT}/lib/glib-2.0/include",
            "engine/session/src/session_controller.cpp",
            "backends/gstreamer_probe/main.cpp",
            f"-L{GST_ROOT}/lib", "-lgstreamer-1.0", "-lgobject-2.0", "-lglib-2.0", "-lpsapi",
            "-o", str(gst_exe),
        ]
    )
    if gst_compile.returncode != 0:
        raise RuntimeError(f"Erro compilando gstreamer_probe:\n{gst_compile.stderr}")

    obs_compile = run_cmd(
        [
            "clang++", "-std=c++20", "-O2", "-DLVMIX_HAS_LIBOBS=1",
            "-Iengine/session/include", f"-I{obs_gen}", f"-I{OBS_SRC_INC}",
            "engine/session/src/session_controller.cpp",
            "backends/libobs_probe/main.cpp",
            str(OBS_ROOT / "bin/64bit/obs.dll"), "-lpsapi",
            "-o", str(libobs_exe),
        ]
    )
    if obs_compile.returncode != 0:
        raise RuntimeError(f"Erro compilando libobs_probe:\n{obs_compile.stderr}")

    runtime_env = {"PATH": f"{OBS_ROOT / 'bin/64bit'};{GST_ROOT / 'bin'};{os.environ.get('PATH', '')}"}

    # 3. Três rodadas alternadas A/B (8 s / 4 cortes cada)
    rounds = []
    schedule = [
        ("round-1", ["gstreamer", "libobs"]),
        ("round-2", ["libobs", "gstreamer"]),
        ("round-3", ["gstreamer", "libobs"]),
    ]
    for r_name, order in schedule:
        r_data = {"round": r_name, "order": order, "results": {}}
        for backend in order:
            out_mkv = BUILD_DIR / f"{r_name}_{backend}.mkv"
            exe = gst_exe if backend == "gstreamer" else libobs_exe
            proc = run_cmd([str(exe), "--duration", "8", "--cuts", "4", "--out", out_mkv.as_posix()], extra_env=runtime_env)
            parsed = extract_last_json_line(proc.stdout)
            mkv_metrics = verify_and_measure_mkv(out_mkv) if out_mkv.exists() else {"eof_ok": False}
            parsed["mkv"] = mkv_metrics
            r_data["results"][backend] = parsed
        rounds.append(r_data)

    # 4. Regressão C1 (Fast Clipper)
    t0 = time.monotonic()
    c1_run = run_cmd([sys.executable, "-m", "unittest", "discover", "-s", "tests/integration", "-p", "test_*.py", "-v"])
    c1_elapsed_s = round(time.monotonic() - t0, 3)

    run_manifest = {
        "schema": 2,
        "git_sha": git_sha,
        "inventory": inventory,
        "signals": {
            "resolution": bench_manifest["resolution"],
            "duration_s": bench_manifest["duration_s"],
            "verified_eof": bench_manifest["verified_eof"],
            "sources": [{"label": s["label"], "sha256": s["sha256"]} for s in bench_manifest["sources"]],
            "continuous_mic": {"label": bench_manifest["continuous_mic"]["label"], "sha256": bench_manifest["continuous_mic"]["sha256"]},
        },
        "pending_gates": [
            "Rodada de resistência de 30 min / 100 cortes por candidato",
            "Falhas controladas (rede cortada, disco travado 30 s, kill do processo do motor)",
            "Passagem física com 2ª câmera, 2º microfone e destino RTMPS privado",
        ],
    }

    metrics = {
        "schema": 2,
        "git_sha": git_sha,
        "m0_contract_suite": {
            "passed": contract_run.returncode == 0,
            "output": contract_run.stdout.strip(),
        },
        "c1_fast_clipper_suite": {
            "passed": c1_run.returncode == 0,
            "elapsed_s": c1_elapsed_s,
        },
        "ab_rounds_8s_4cuts": rounds,
    }

    (RESULTS_DIR / "run-manifest.json").write_text(json.dumps(run_manifest, indent=2, ensure_ascii=False), encoding="utf-8")
    (RESULTS_DIR / "metrics.json").write_text(json.dumps(metrics, indent=2, ensure_ascii=False), encoding="utf-8")
    print("Bancada comparativa A/B concluída! Resultados em bench/results/run-manifest.json e metrics.json")
    return 0


if __name__ == "__main__":
    sys.exit(main())
