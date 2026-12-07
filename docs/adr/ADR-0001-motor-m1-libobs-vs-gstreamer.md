# ADR-0001 — Escolha do Motor Audiovisual para M1 (`libobs` vs `GStreamer`)

- **Status:** **Decisão pendente** *(provas reais compiladas e executadas em 3 rodadas A/B de `8 s / 4 cortes`; pendente apenas resistência de `30 min / 100 cortes`, falhas controladas e passagem física)*
- **Data:** 2026-12-07
- **SHA de referência:** `40caedc2d4d926eece5841cd166e08f95c0a369d`
- **Evidências:** [run-manifest.json](../../bench/results/run-manifest.json) · [metrics.json](../../bench/results/metrics.json) · [qa-report.md](../../bench/results/qa-report.md)

---

## 1. Tabela comparativa com dados reais de bancada (`3 rodadas alternadas`)

| Critério | `libobs` oficial (`33.0.3`) | `GStreamer 1.28.9` | Evidência observada |
|---|---|---|---|
| **Contrato comum (`SessionController`)** | **Passou** (`41–73 µs`) | **Passou** (`48–59 µs`) | Executado nas 3 rodadas (`metrics.json`). |
| **Encoder físico aberto (RTX 3050)** | `obs_nvenc_h264_tex` + `ffmpeg_aac` | `mfh264enc` + `avenc_aac` | Ambas as pipelines abriram H.264 por hardware + AAC `48 kHz`. |
| **CPU média (`8 s / 4 cortes`)** | **`3.19 s`** (`2.95–3.44 s`) | `5.63 s` (`5.55–5.80 s`) | `libobs` consumiu ~43% menos CPU pelo caminho D3D11→NVENC. |
| **Pico de RAM médio** | `425.9 MB` | **`373.9 MB`** | `GStreamer` usou ~52 MB menos RAM nas 3 rodadas. |
| **Precisão de duração (`8 s` alvo)** | **`8.000 s`** (`240` quadros exatos) | `8.433 s` (`251–254` quadros) | `libobs` travou `240` quadros exatos; `GStreamer` incluiu ~0.4 s de pré-roll/EOS. |
| **Integridade EOF (`ffmpeg -f null`)** | **100% (`3/3`)** | **100% (`3/3`)** | Todos os 6 arquivos MKV decodificaram até EOF sem erro. |
| **Isolamento UI ↔ Motor e Licença** | Processo acoplado + **GPLv2** (`COPYING`) | Processo separado nativo + **LGPL** no núcleo | `smix-obs.md` e `analise-obs-studio.md`. |
| **Resistência `30 min / 100 cortes` e falhas** | **Pendente** | **Pendente** | Próximo passo de bancada. |

## 2. Recomendação provisória e próximo passo

- **Recomendação provisória:** ambos os motores comprovaram viabilidade técnica real em `1080p30 / 48 kHz` com hardware acceleration na RTX 3050.
  - **`libobs 33.0.3`** entregou menor uso de CPU (`3.19 s` vs `5.63 s`) e precisão exata de quadros (`240` quadros em `8.000 s`), sendo a escolha natural se o mantenedor aceitar distribuir sob **GPLv2** e isolar o motor em processo próprio.
  - **`GStreamer 1.28.9`** entregou menor uso de RAM (`373.9 MB`), **LGPL** no núcleo e aderência nativa à arquitetura de workers (`splitmuxsink` + `rtmp2sink`), exigindo apenas ajuste fino de `d3d11convert` para igualar a folga de CPU do `libobs`.
- **Menor passo para fechar definitivamente o ADR:** executar o ensaio de **30 min / 100 cortes** + **falhas controladas** (`rede`, `disco 30 s`, `kill`) + decisão do mantenedor sobre licença (**GPLv2** vs **LGPL**).
