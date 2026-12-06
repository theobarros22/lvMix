# ADR-0001 — Escolha do Motor Audiovisual para M1 (`libobs` vs `GStreamer`)

- **Status:** **Decisão pendente** *(bloqueio comprovado de bancada: SDKs `libobs 33.0.3` e `GStreamer 1.x MSVC x86_64` não instalados neste host)*
- **Data:** 2026-12-06
- **SHA de referência:** `bcf96a8f2875499309e14213d5c353ddff971d46`
- **Evidências:** [run-manifest.json](../../bench/results/run-manifest.json) · [metrics.json](../../bench/results/metrics.json) · [qa-report.md](../../bench/results/qa-report.md)

---

## 1. Contexto

Na revisão 5 do plano mestre (`2685504`), a escolha do backend audiovisual para **M1** permanece em aberto entre:
- **Candidato A — `libobs` oficial (tag `33.0.3`)** como motor de um frontend próprio em Windows 11.
- **Candidato B — `GStreamer 1.x`** com Media Foundation, WASAPI2, Direct3D 11 (`d3d11compositor`) e `splitmuxsink` / `rtmp2sink`.

Ambos os candidatos devem obedecer ao mesmo controlador autoritativo (`engine/session/SessionController`) e passar pelos mesmos sinais sintéticos calibrados (`1920x1080@30`, `48 kHz`) e falhas controladas antes de iniciar M1.

## 2. Tabela comparativa (`libobs` × `GStreamer`)

| Critério | `libobs` oficial (`33.0.3`) | `GStreamer 1.x` | Evidência / Limitação observada |
|---|---|---|---|
| **Contrato comum (`SessionController`)** | **Passou (`69 µs`)** | **Passou (`71 µs`)** | Executado em `libobs_probe.exe` e `gstreamer_probe.exe` (`metrics.json`). |
| **Disponibilidade de SDK neste host** | `sdk_available: false` | `sdk_available: false` | Faltam `obs.h`/`obs.dll` e `gst/gst.h`/`gstreamer-1.0`, além de `CMake`/`MSVC`. |
| **Bancada 30 min / 100 cortes (A/V, deriva, quedas)** | **Pendente** | **Pendente** | Requer execução das 3 rodadas alternadas após instalar os dois SDKs. |
| **Isolamento UI ↔ Motor** | Requer wrapper de processo próprio; `libobs` pressupõe ciclo de vida no processo hospedeiro. | Pipeline roda nativamente em processo separado (`engine/`) falando via Named Pipe `contracts/v1/`. | Análise arquitetural (`docs/referencias/analise-obs-studio.md` e `docs/references/smix-obs.md`). |
| **Gravação recuperável e marcas** | *Hybrid MP4/MOV* grava capítulos só na finalização (perdidos em *crash*); requer registro externo de marcas. | Segmentos Matroska `2 s` (`splitmuxsink`) + manifesto atômico fora do contêiner (alvo `≤ 3 s` de perda). | Documentação oficial OBS + arquitetura lvMix (`smix-obs.md`). |
| **Licença e distribuição** | **GPLv2** (`COPYING`): distribuir binário linkado a `libobs` exige código-fonte sob GPLv2. | **LGPL** no núcleo (com atenção a plugins `gst-plugins-ugly`/`x264` vs `mfh264enc`). | `COPYING` da tag `33.0.3` e `smix-obs.md`. |

## 3. Recomendação provisória e menor caminho para fechar a decisão

- **Recomendação provisória (sujeita à prova de bancada):** manter **GStreamer** como candidato preferencial caso o projeto exija distribuição não-GPL e isolamento nativo em processo de motor separado; manter **`libobs`** como alternativa forte caso a prioridade seja maturidade imediata de captura/encoder Windows (NVENC RTX 3050 + WGC + WASAPI) e o mantenedor aceite os termos da GPLv2.
- **Menor ação corretiva para resolver a pendência:**
  1. Instalar `CMake`, `GStreamer 1.0 MSVC x86_64 (Dev + Runtime)` e os binários/headers oficiais do `OBS Studio 33.0.3` (`OBS_DEV_DIR`).
  2. Recompilar via `cmake -B build && cmake --build build --config Release` e rodar as 3 rodadas alternadas de 30 min / 100 cortes com os sinais já gerados em `bench/artifacts/`.
  3. Conectar 2ª câmera, 2º microfone e destino RTMPS privado para fechar a homologação física.
- **Responsável:** Integrador + responsável pela bancada (Theo).
