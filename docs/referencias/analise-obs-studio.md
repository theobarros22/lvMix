# Análise de Referência: OBS Studio 33.0.3 → Melhorias no lvMix

![Comparativo técnico entre OBS Studio 33.0.3 e lvMix](../design/comparativo-obs-lvmix.png)

Este documento registra a análise técnica realizada sobre o **OBS Studio 33.0.3** — combinando a inspeção do instalador oficial Windows x64 via **REA (`craft-anything`)** e a leitura da árvore-fonte pública na tag `33.0.3` (`f2aa9ce69caa7239ef26660b5889de4f53d9880e`) — para extrair lições práticas de engenharia, identificar fronteiras de licença e consolidar melhorias no projeto **lvMix**.

**Atualização de 6 de dezembro de 2026.** O estudo do SMIX motivou uma prova comparativa libobs/GStreamer antes de M1. A revisão 5 do plano rege essa decisão. Os diagramas já produzidos representam a proposta inicial GStreamer. [Estudo e prova de escolha do motor](../references/smix-obs.md).

---

## 1. Evidências coletadas

### 1.1 Inspeção do instalador (`OBS-Studio-33.0.3-Windows-x64-Installer.exe`) via REA
- **Tamanho:** `193.809.816` bytes (`~184,8 MiB`)
- **SHA-256:** `700be33c01468c2a1e43820bbcc49ba914f570f0f82250022bb680fba43b2a67`
- **Formato detectado (`core_target_triage` / `core_overview_show`):** executável **PE32 (`x86`, 32 bits)** com assinatura de compilação MSVC (*Rich header*) e marcador **NSIS** (*Nullsoft Scriptable Install System*), contendo `5` seções (`.text`, `.rdata`, `.data`, `.ndata`, `.rsrc`), `89` funções detectadas no *stub* e `163` imports de bibliotecas base do Windows (`ADVAPI32.dll`, `COMCTL32.dll`, `GDI32.dll`, `KERNEL32.dll`, `SHELL32.dll`, `USER32.dll`, `ole32.dll`), sem tabela de símbolos (`stripped: true`).
- **Observação de empacotamento:** o instalador x64 do OBS usa um *stub* NSIS de 32 bits com o *payload* comprimido embutido no *overlay* do PE (o que também ultrapassa o limite estático de `64 MiB` para leitura direta de árvore de recursos sem extração prévia).

### 1.2 Estrutura observada no repositório (`obsproject/obs-studio`, tag `33.0.3`)
- **Núcleo e gráficos:** `libobs/` (motor central de cenas, áudio e vídeo), `libobs-d3d11/` (renderização Direct3D 11 no Windows), `libobs-winrt/` (integração WinRT/WGC).
- **Interface:** `frontend/` (`obs-main.cpp`, `OBSApp.cpp`, `OBSStudioAPI.cpp`, docks, wizards, updater), escrita em **Qt** e acoplada ao mesmo processo do `libobs`.
- **Plugins Windows e de saída relevantes:**
  - `plugins/win-capture/`: `duplicator-monitor-capture.c` (DXGI Desktop Duplication), `window-capture.c` (WGC/BitBlt), `game-capture.c` + `graphics-hook/` + `inject-helper/` (injeção em jogos).
  - `plugins/win-wasapi/`: `win-wasapi.cpp`, `enum-wasapi.cpp`, `wasapi-notify.cpp` (captura e notificação de entrada/saída de dispositivos de áudio).
  - `plugins/win-dshow/`: captura de câmeras DirectShow.
  - `plugins/obs-ffmpeg/`: `obs-ffmpeg-mux.c`, `ffmpeg-mux/` (processo auxiliar dedicado para muxing), `obs-ffmpeg-nvenc.c`, `obs-ffmpeg-hls-mux.c`.
  - `plugins/obs-outputs/`: `rtmp-stream.c`, `mp4-mux.c`, `flv-mux.c`.
- **Licença (`COPYING` e `cmake/windows/cpackconfig.cmake`):** **GNU General Public License v2.0 (GPLv2)**.

---

## 2. Comparativo arquitetural e lições para o lvMix

| Dimensão | OBS Studio 33.0.3 | Decisão e melhoria no lvMix |
|---|---|---|
| **Processo UI vs Motor** | `frontend/` (Qt) e `libobs` rodam no mesmo processo. Um travamento da interface compromete a transmissão e a gravação. | **UI WinUI 3 (`apps/studio/`) separada do Motor (`engine/`)** via Named Pipe local (`contracts/v1/`). Fechar ou reiniciar a UI não interrompe o Programa; `GetSnapshot()` ressincroniza o estado. |
| **Ergonomia para operador solo** | *Studio Mode* divide a janela em dois monitores grandes e vários *docks*, exigindo espaço e atenção de operador dedicado. | **Mesa compacta (`1120×764`, adaptada a `1366×768` em `125%`)**: 1 monitor grande de Programa + faixa de cards `01`–`04` (verde = Programa, âmbar = Prévia) + **Gaveta Cortes** na mesma janela. |
| **Captura de tela e câmera** | Separa DXGI Desktop Duplication, WGC e injeção de *hooks* de jogo (`graphics-hook` / `inject-helper`). | Adotar apenas **WGC / DXGI Desktop Duplication** para captura de janela/monitor no perfil *Streaming* e **Media Foundation** para câmeras, evitando *hooks* invasivos de processo no piloto. |
| **Áudio e perda de dispositivo** | `win-wasapi` usa `wasapi-notify` para reagir a remoção/reconexão de dispositivos sem derrubar o mixer. | Incorporar monitoramento equivalente em **WASAPI2** (`engine/media/`): se um microfone cair, silenciar apenas aquele canal, sinalizar na UI e manter os demais ativos + deriva compensada pelo relógio monotônico. |
| **Saídas, muxing e recuperação** | Usa `ffmpeg-mux` como auxiliar externo e *Replay Buffer* em memória RAM; não possui fluxo nativo de marcação + corte vertical `9:16`. | Isolar **workers dedicados** (`workers/record/` em segmentos Matroska de `2 s` com manifesto atômico, `workers/stream/` em RTMPS com descarte seletivo em rede saturada) + integração direta com **Fast Clipper** para exportar MP4 `9:16`. |
| **Empacotamento Windows** | Instalador `x86` NSIS (`~185 MiB`) com *payload* embutido. | Priorizar instalador `x64` nativo e assinado para **conta padrão** (`packaging/`), com SBOM explícito das DLLs e codecs do backend escolhido em M0 e **rollback verificado** de aplicativo + banco SQLite (M6). |
| **Licença** | A árvore oficial publica COPYING e licenças por componente. A obrigação de distribuição depende da versão e dos componentes integrados. | Na revisão 5 do plano, M0 avalia libobs oficial e GStreamer, incluindo obrigações de fonte/licença e SDKs embarcados, antes de decidir o backend. |

---

## 3. Melhorias concretas incorporadas aos marcos do lvMix

1. **M0 / M1 — Notificação de dispositivos WASAPI2 e recuperação de câmera:** validar no protótipo de áudio a desconexão e reconexão de microfone em tempo real (inspirado no padrão `wasapi-notify` do OBS) sem interromper o relógio monotônico da gravação.
2. **M2 — Captura de tela segura sem *hooks*:** restringir o perfil *Streaming* a captura de janela/monitor via WGC/DXGI com prévia antes de ir ao ar e troca imediata para fonte reserva em perda de sinal.
3. **M3 — Descarte controlado em RTMPS e segmentação recuperável:** manter filas independentes entre `workers/record/` e `workers/stream/`, garantindo que saturação de rede descarte apenas pacotes atrasados da transmissão e retome em quadro-chave sem afetar os segmentos Matroska de `2 s`.
4. **M6 — Instalação e rollback auditáveis:** distribuir pacote `x64` assinado com inventário de licenças (SBOM) e ensaio obrigatório de restauração de versão + migração reversível do SQLite.
