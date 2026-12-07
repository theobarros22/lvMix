# Relatório de QA — Bancada M0 (3 Rodadas A/B Reais) e Regressão C1

- **SHA base:** `40caedc2d4d926eece5841cd166e08f95c0a369d`
- **Branch de integração:** `codex/lvmix-m0-integration`
- **Data da execução:** 2026-12-07

## 1. Inventário da máquina e SDKs instalados

| Item | Valor observado |
|---|---|
| **SO** | Microsoft Windows 11 Home Single Language (Build `26200`) |
| **CPU / RAM** | Intel Core i5-13450HX (`10C/16T`) · `15.69 GB` RAM |
| **GPU principal** | NVIDIA GeForce RTX 3050 6GB Laptop GPU (Driver `32.0.16.1088` · NVENC `13.1`) |
| **Compilador / FFmpeg** | `clang version 23.1.4` (`llvm-mingw`) · `FFmpeg / ffprobe 9.0` |
| **GStreamer SDK** | `1.28.9` instalado em `J:\deps\gstreamer` (`d3d11compositor`, `mfh264enc`, `audiomixer`, `splitmuxsink`, `rtmp2sink`, `x264enc`) |
| **libobs SDK** | `33.0.3` extraído em `J:\deps\obs-studio` (`obs.dll`, `libobs-d3d11.dll`, `obs-ffmpeg.dll`, `obs-nvenc.dll`, `obs-x264.dll`, `obs-transitions.dll`) |

## 2. Sinais sintéticos calibrados (`1920x1080@30 / 48 kHz`, verificados até EOF)

| Sinal | SHA-256 |
|---|---|
| `CAM-A` (`source-cam-a.mp4`) | `0aeaffa1458b4c03aee99a616a254c33645ee64636ec11c494765e0a70b88cdf` |
| `CAM-B` (`source-cam-b.mp4`) | `ed5c372545f8c6e04ce4e698ddba88a74f6604d0156c97d430f67a17ae79f107` |
| `MIC-CONTINUOUS-440HZ` (`mic-continuous.wav`) | `6e4fb6fdb171d39b6a925dd8ae33390be97df483d4c01865d4518d0d8741bb07` |

## 3. Resultados das 3 rodadas alternadas A/B (`8 s / 4 cortes`)

| Rodada | Backend | Encoder | Duração MKV (s) | Quadros vídeo | CPU (s) | Pico RAM (MB) | EOF OK |
|---|---|---|---|---|---|---|---|
| `round-1` | **GStreamer 1.28.9** | `mfh264enc` + `avenc_aac` | `8.433` | `253` | `5.80` | `377.6` | Sim |
| `round-1` | **libobs 33.0.3** | `obs_nvenc_h264_tex` + `ffmpeg_aac` | `8.000` | `240` | `2.95` | `424.2` | Sim |
| `round-2` | **libobs 33.0.3** | `obs_nvenc_h264_tex` + `ffmpeg_aac` | `8.000` | `240` | `3.44` | `427.7` | Sim |
| `round-2` | **GStreamer 1.28.9** | `mfh264enc` + `avenc_aac` | `8.467` | `254` | `5.55` | `378.9` | Sim |
| `round-3` | **GStreamer 1.28.9** | `mfh264enc` + `avenc_aac` | `8.400` | `251` | `5.55` | `365.2` | Sim |
| `round-3` | **libobs 33.0.3** | `obs_nvenc_h264_tex` + `ffmpeg_aac` | `8.000` | `240` | `3.17` | `425.8` | Sim |

- **Contrato C++20 (`M0`):** `[PASS] M0 SessionController contract suite (all assertions passed)` (`contract_ok: true` em todas as rodadas).
- **Regressão Fast Clipper (`C1`):** `PASSED` em `9.847 s`.

## 4. Próximos ensaios pendentes para decisão final

1. **Resistência (`30 min / 100 cortes`):** executar `.\build\gstreamer_probe.exe --duration 1800 --cuts 100` e `.\build\libobs_probe.exe --duration 1800 --cuts 100` e medir desvio A/V (`≤ 50 ms`), deriva (`≤ 1 quadro`) e quadros perdidos (`≤ 0,1%`).
2. **Falhas controladas:** simular queda de rede RTMPS, bloqueio de disco por `30 s` e `kill` do processo do motor medindo perda (`≤ 3 s`).
3. **Passagem física:** conectar 2ª câmera, 2º microfone e destino RTMPS privado.
