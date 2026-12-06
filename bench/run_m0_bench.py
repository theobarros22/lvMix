"""
Executor da bancada comparativa M0 do lvMix.

Executa:
1. Inventário sanitizado do host Windows (SO, CPU, RAM, GPU, FFmpeg, SDKs).
2. Geração e verificação até EOF dos sinais sintéticos calibrados (1080p30 / 48 kHz).
3. Compilação e execução do contrato C++20 e das provas libobs_probe e gstreamer_probe.
4. Regressão C1 (Fast Clipper).
5. Emissão de bench/results/run-manifest.json e bench/results/metrics.json.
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


def run_cmd(cmd: list[str], cwd: Path = ROOT) -> subprocess.CompletedProcess[str]:
    return subprocess.run(cmd, cwd=str(cwd), capture_output=True, text=True)


def get_git_sha() -> str:
    res = run_cmd(["git", "rev-parse", "HEAD"])
    return res.stdout.strip() if res.returncode == 0 else "unknown"


def collect_inventory() -> dict:
    ffmpeg_ver = run_cmd(["ffmpeg", "-version"]).stdout.splitlines()[0] if shutil.which("ffmpeg") else "missing"
    ffprobe_ver = run_cmd(["ffprobe", "-version"]).stdout.splitlines()[0] if shutil.which("ffprobe") else "missing"
    clang_ver = run_cmd(["clang++", "--version"]).stdout.splitlines()[0] if shutil.which("clang++") else "missing"

    return {
        "os": f"{platform.system()} {platform.release()} (Build {platform.version()})",
        "arch": platform.machine(),
        "python": platform.python_version(),
        "compiler": clang_ver,
        "ffmpeg": ffmpeg_ver,
        "ffprobe": ffprobe_ver,
        "sdks": {
            "cmake": shutil.which("cmake") is not None,
            "msvc_vs": Path("C:/Program Files/Microsoft Visual Studio").exists(),
            "windows_sdk_10": Path("C:/Program Files (x86)/Windows Kits/10").exists(),
            "libobs_installed": Path("C:/Program Files/obs-studio").exists() or bool(os.environ.get("OBS_DEV_DIR")),
            "gstreamer_installed": Path("C:/gstreamer").exists() or Path("C:/Program Files/gstreamer").exists() or bool(os.environ.get("GSTREAMER_1_0_ROOT_MSVC_X86_64")),
        },
    }


def compile_cpp_target(sources: list[str], out_exe: Path) -> None:
    BUILD_DIR.mkdir(parents=True, exist_ok=True)
    cmd = [
        "clang++",
        "-std=c++20",
        "-Wall",
        "-Wextra",
        "-Wpedantic",
        "-O2",
        "-Iengine/session/include",
        *sources,
        "-o",
        str(out_exe),
    ]
    res = run_cmd(cmd)
    if res.returncode != 0:
        raise RuntimeError(f"Falha ao compilar {out_exe.name}:\n{res.stderr}")


def main() -> int:
    RESULTS_DIR.mkdir(parents=True, exist_ok=True)
    git_sha = get_git_sha()
    inventory = collect_inventory()

    # 1. Gerar mídia sintética calibrada 1080p30 / 48 kHz (10 s para bancada rápida reproduzível)
    bench_res = run_cmd(
        [sys.executable, "bench/generate_synthetic_media.py", "--out-dir", "bench/artifacts", "--duration", "10", "--width", "1920", "--height", "1080"]
    )
    if bench_res.returncode != 0:
        raise RuntimeError(f"Falha ao gerar mídia sintética:\n{bench_res.stderr}")

    bench_manifest = json.loads((ROOT / "bench" / "artifacts" / "bench-manifest.json").read_text(encoding="utf-8"))

    # 2. Compilar e rodar contrato M0 + provas libobs e GStreamer
    contract_exe = BUILD_DIR / "test_session_contract.exe"
    libobs_exe = BUILD_DIR / "libobs_probe.exe"
    gst_exe = BUILD_DIR / "gstreamer_probe.exe"

    compile_cpp_target(["engine/session/src/session_controller.cpp", "tests/contract/test_session_contract.cpp"], contract_exe)
    compile_cpp_target(["engine/session/src/session_controller.cpp", "backends/libobs_probe/main.cpp"], libobs_exe)
    compile_cpp_target(["engine/session/src/session_controller.cpp", "backends/gstreamer_probe/main.cpp"], gst_exe)

    contract_run = run_cmd([str(contract_exe)])
    libobs_run = run_cmd([str(libobs_exe)])
    gst_run = run_cmd([str(gst_exe)])

    # 3. Rodar regressão C1 (Fast Clipper)
    t0 = time.monotonic()
    c1_run = run_cmd([sys.executable, "-m", "unittest", "discover", "-s", "tests/integration", "-p", "test_*.py", "-v"])
    c1_elapsed_s = round(time.monotonic() - t0, 3)

    libobs_json = json.loads(libobs_run.stdout.strip()) if libobs_run.returncode == 0 else {"error": libobs_run.stderr}
    gst_json = json.loads(gst_run.stdout.strip()) if gst_run.returncode == 0 else {"error": gst_run.stderr}

    run_manifest = {
        "schema": 1,
        "git_sha": git_sha,
        "inventory": inventory,
        "signals": {
            "resolution": bench_manifest["resolution"],
            "duration_s": bench_manifest["duration_s"],
            "verified_eof": bench_manifest["verified_eof"],
            "sources": [
                {"label": s["label"], "sha256": s["sha256"]} for s in bench_manifest["sources"]
            ],
            "continuous_mic": {
                "label": bench_manifest["continuous_mic"]["label"],
                "sha256": bench_manifest["continuous_mic"]["sha256"],
            },
        },
        "pending_gates": [
            "Bancada 30 min / 100 cortes com libobs SDK 33.0.3 instalado",
            "Bancada 30 min / 100 cortes com GStreamer 1.x MSVC x86_64 SDK instalado",
            "Passagem física com 2 câmeras, 2 microfones e destino RTMPS privado",
        ],
    }

    metrics = {
        "schema": 1,
        "git_sha": git_sha,
        "m0_contract_suite": {
            "passed": contract_run.returncode == 0,
            "output": contract_run.stdout.strip(),
        },
        "c1_fast_clipper_suite": {
            "passed": c1_run.returncode == 0,
            "elapsed_s": c1_elapsed_s,
        },
        "backends": {
            "libobs": libobs_json,
            "gstreamer": gst_json,
        },
        "comparative_benchmark_30m": {
            "status": "BLOCKED_MISSING_SDKS",
            "reason": "libobs SDK e GStreamer 1.x MSVC SDK não estão instalados neste host; apenas contrato comum e sinais sintéticos foram executados.",
        },
    }

    (RESULTS_DIR / "run-manifest.json").write_text(json.dumps(run_manifest, indent=2, ensure_ascii=False), encoding="utf-8")
    (RESULTS_DIR / "metrics.json").write_text(json.dumps(metrics, indent=2, ensure_ascii=False), encoding="utf-8")
    print("Bancada M0 concluída. Resultados salvos em bench/results/run-manifest.json e bench/results/metrics.json")
    return 0 if (contract_run.returncode == 0 and c1_run.returncode == 0) else 1


if __name__ == "__main__":
    sys.exit(main())
