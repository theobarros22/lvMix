# Relatório de QA — Bancada M0 e Regressão C1

- **SHA base observado:** `bcf96a8f2875499309e14213d5c353ddff971d46`
- **Branch de integração:** `codex/lvmix-m0-integration`
- **Data da execução:** 2026-12-06

## 1. Inventário da máquina de bancada

| Item | Valor observado |
|---|---|
| **SO** | Microsoft Windows 11 Home Single Language (Build `26200`) |
| **CPU** | 13th Gen Intel Core i5-13450HX (`10C/16T`) |
| **RAM** | `15.69 GB` |
| **GPU 1** | NVIDIA GeForce RTX 3050 6GB Laptop GPU (Driver `32.0.16.1088`) |
| **GPU 2** | Intel UHD Graphics (Driver `32.0.101.7088`) |
| **Plano de energia** | Equilibrado (`381b4222-f694-41f0-9685-ff5bb260df2e`) |
| **Compilador C++20** | `clang version 23.1.4` (`llvm-mingw`) |
| **FFmpeg / ffprobe** | `9.0-full_build-www.gyan.dev` |
| **Python** | `3.14.8` |
| **Windows SDK 10** | Presente (`C:\Program Files (x86)\Windows Kits\10`) |
| **CMake / MSVC VS** | Ausentes no `PATH` |
| **libobs SDK (33.0.3)** | Ausente (`C:\Program Files\obs-studio` e `OBS_DEV_DIR` ausentes) |
| **GStreamer 1.x SDK** | Ausente (`C:\gstreamer` e `GSTREAMER_1_0_ROOT_MSVC_X86_64` ausentes) |
| **Dispositivos físicos** | `Integrated Webcam` (1 câmera), `Grupo de microfones (Intel Smart Sound)` |

## 2. Sinais sintéticos calibrados e verificados até EOF

Gerados via `python bench/generate_synthetic_media.py --out-dir bench/artifacts --duration 10 --width 1920 --height 1080` e decodificados até EOF (`ffmpeg -v error -i <arquivo> -f null -`):

| Sinal | Formato | SHA-256 |
|---|---|---|
| `CAM-A` (`source-cam-a.mp4`) | `1920x1080@30` H.264 + AAC `48 kHz` estéreo, contador `pts`/`n`, flash `5 s` | `0aeaffa1458b4c03aee99a616a254c33645ee64636ec11c494765e0a70b88cdf` |
| `CAM-B` (`source-cam-b.mp4`) | `1920x1080@30` H.264 + AAC `48 kHz` estéreo, contador `pts`/`n`, flash `5 s` | `ed5c372545f8c6e04ce4e698ddba88a74f6604d0156c97d430f67a17ae79f107` |
| `MIC-CONTINUOUS-440HZ` (`mic-continuous.wav`) | PCM S16LE `48 kHz` estéreo `440 Hz` contínuo | `6e4fb6fdb171d39b6a925dd8ae33390be97df483d4c01865d4518d0d8741bb07` |

## 3. Resultados executados

| Suíte / Prova | Comando | Resultado observado |
|---|---|---|
| **Contrato C++20 (`M0`)** | `.\build\test_session_contract.exe` | **PASSOU** — `[PASS] M0 SessionController contract suite (all assertions passed)` |
| **Prova `libobs` (`M0`)** | `.\build\libobs_probe.exe` | **Contrato PASSOU (`69 µs`)** · `sdk_available: false` (`obs.h / obs.dll` ausentes) |
| **Prova `GStreamer` (`M0`)** | `.\build\gstreamer_probe.exe` | **Contrato PASSOU (`71 µs`)** · `sdk_available: false` (`gst/gst.h / gstreamer-1.0` ausentes) |
| **Regressão Fast Clipper (`C1`)** | `python -m unittest discover -s tests/integration -p "test_*.py" -v` | **PASSOU** — `Ran 1 test in 4.94s — OK` (3 marcas, reimportação idempotente, rejeições) |

## 4. Bloqueios e ensaios pendentes para fechar a escolha de motor

1. **Instalar SDKs de mídia e build:**
   - Instalar **CMake** + **GStreamer 1.0 MSVC x86_64 Development & Runtime** (`GSTREAMER_1_0_ROOT_MSVC_X86_64`).
   - Instalar ou extrair os headers/DLLs oficiais do **libobs 33.0.3** (`OBS_DEV_DIR` ou `C:\Program Files\obs-studio`).
2. **Recompilar com os dois SDKs ativos e executar as 3 rodadas alternadas de 30 min / 100 cortes:**
   ```powershell
   cmake -B build
   cmake --build build --config Release
   ctest --test-dir build --output-on-failure
   ```
3. **Passagem física e RTMPS:**
   - Conectar 2ª câmera e 2º microfone (o notebook possui apenas 1 `Integrated Webcam`) e informar um destino RTMPS privado de ensaio para medir latência real comando→quadro, desvio A/V (`≤ 50 ms`), queda de câmera e perda em encerramento abrupto.
