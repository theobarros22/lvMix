# lvMix

> **Mesa compacta de produção ao vivo e pós-produção vertical para pequenos podcasts e lives solo no Windows 11.**

O **lvMix** nasce para resolver um problema prático de quem produz conteúdo em equipe enxuta ou sozinho: em uma gravação de podcast ou live, o operador (que muitas vezes também é o apresentador) costuma precisar de um programa para cortar câmeras e mixar microfones, outro para gravar/transmitir e mais um fluxo separado para localizar as melhores falas e gerar cortes verticais (`9:16`) para redes sociais.

O objetivo do lvMix é reunir **toda essa jornada em uma única janela compacta**: preparar e ensaiar fontes, alternar planos em Programa e Prévia, controlar áudio, gravar localmente com recuperação contra quedas, transmitir via RTMPS, marcar destaques no tempo exato do vídeo gravado e, ao final, revisar e exportar cortes verticais `9:16` através da integração com o **[Fast Clipper](https://github.com/theobarros22/fast-clipper/tree/f6fc041333adec29291f74de294cee8fb2ff8fdc)**.

> [!NOTE]
> **Estado atual do projeto:** em **planejamento e especificação técnica** (Revisão 5 · 6 de dezembro de 2026). Este repositório contém o desenho da interface, os contratos de comunicação, a arquitetura do motor audiovisual, a especificação da integração com o Fast Clipper e o plano de execução por marcos para implementação e homologação em hardware.

---

## Sumário

1. [O que o lvMix faz na prática](#o-que-o-lvmix-faz-na-prática)
2. [Jornada do operador (do ao vivo ao corte 9:16)](#jornada-do-operador-do-ao-vivo-ao-corte-916)
3. [Interface da mesa compacta e Gaveta Cortes](#interface-da-mesa-compacta-e-gaveta-cortes)
4. [Arquitetura do sistema](#arquitetura-do-sistema)
5. [Contrato de controle IPC v1 e exemplos](#contrato-de-controle-ipc-v1-e-exemplos)
6. [Automação local e direção assistida](#automação-local-e-direção-assistida)
7. [Integração com o Fast Clipper (Pós-produção)](#integração-com-o-fast-clipper-pós-produção)
8. [Estrutura proposta do repositório](#estrutura-proposta-do-repositório)
9. [Plano de execução e critérios de qualidade](#plano-de-execução-e-critérios-de-qualidade)
10. [Mapa da documentação](#mapa-da-documentação)

---

## O que o lvMix faz na prática

O programa é projetado para rodar localmente em **Windows 11 x64**, com referência inicial em vídeo **SDR `1080p30`** e áudio estéreo **`48 kHz`**, oferecendo dois perfis principais prontos para operação rápida:

| Perfil | Fontes iniciais | Cenário típico de uso |
|---|---|---|
| **Podcast** | `Câmera 1`, `Câmera 2`, `Vinheta` + 2 microfones | Entrevista com anfitrião e convidado. O operador alterna câmeras, confere o nível dos dois microfones, exibe tarjas com nomes e marca os melhores momentos da conversa durante a gravação. |
| **Streaming** | `Câmera`, `Captura de tela` (janela ou monitor), `Vinheta` + 1 microfone | Live solo ou apresentação técnica. O operador alterna entre rosto e tela, solta vinhetas e mantém uma saída RTMPS isolada da gravação local. |

### Exemplos concretos do dia a dia

- **Renomear sem quebrar nada:** No perfil Podcast, o operador pode renomear `Câmera 2` para `Convidada` no meio da sessão. Como cada fonte mantém um `ID` interno estável, os atalhos de teclado, as regras de áudio e os destaques já marcados continuam funcionando normalmente.
- **Ensaiar vinheta sem ir para o ar:** Antes de rodar uma vinheta no Programa, o operador pode abrir os detalhes dela na lateral e arrastar o cursor numa **prévia local silenciosa** para conferir o final do vídeo. Esse cursor de ensaio é isolado: fechar a gaveta ou executar o corte descarta o deslocamento, e a vinheta entra no ar sempre pelo início configurado.
- **Proteção contra queda de câmera ou microfone:** Se uma câmera desconectar no meio da live, o motor exibe uma cartela identificada com o nome da fonte afetada, preserva o áudio e a gravação, e permite cortar imediatamente para uma fonte reserva. Se um microfone cair, apenas aquele canal é silenciado enquanto os demais seguem ativos.

---

## Jornada do operador (do ao vivo ao corte 9:16)

![Jornada do operador no lvMix — do preparo ao corte 9:16](docs/design/fluxo-producao-cortes.png)

O fluxo foi desenhado para que **uma única pessoa** conduza toda a produção sem trocar de aplicativo:

1. **Preparar e ensaiar:** Escolher o perfil (*Podcast* ou *Streaming*), conferir dispositivos, renomear fontes e ensaiar vinhetas localmente.
2. **Prévia e corte (`Take`):** Selecionar a próxima fonte pelas teclas `1`–`4` (ela vai para **Prévia** em âmbar, sem alterar o áudio) e acionar **Cortar para prévia** para efetivar a troca no **Programa** (corte seco `0 ms` ou dissolução `300 ms`).
3. **Gravar e transmitir:** Iniciar gravação local e/ou transmissão RTMPS com botões, estados e relógios independentes. Apenas a gravação local já habilita o fluxo de Cortes.
4. **Marcar destaques ao vivo:** Ao ouvir uma boa fala, clicar em **Marcar destaque**. O gravador associa a marca ao `PTS` exato do Programa gravado, sem interromper imagem, áudio ou prévia.
5. **Revisar na Gaveta Cortes:** Ao encerrar a gravação, clicar em **Cortes (N)** abre a lista de candidatos na lateral da mesma janela, mantendo o monitor do Programa visível.
6. **Exportar cortes verticais `9:16`:** Ajustar início e fim (janela inicial sugerida de `−15 s` antes e `+20 s` depois da marca), escolher o enquadramento, conferir na prévia local de edição e exportar o MP4 vertical com áudio via Fast Clipper.

---

## Interface da mesa compacta e Gaveta Cortes

### 1. Janela principal de operação

![Desenho da mesa compacta do lvMix](docs/design/mesa-compacta.png)

A interface toma como referência `1120×764` e se adapta a telas de notebook (`1366×768` com escala de `125%`), mantendo sempre acessíveis Programa, próxima fonte, corte, mute e marcação:

| Região da janela | Função e comportamento |
|---|---|
| **Monitor (Programa)** | Exibe o que está efetivamente no ar/gravado, com nome da fonte, proporção (`16:9`) e resolução (`1080p30`). Em perda de sinal, mostra cartela identificada. |
| **Faixa de Fontes (`01`–`04`)** | Cards com número, rótulo e estado. **Verde + texto** identificam `PROGRAMA`; **âmbar + texto** identificam `PRÉVIA` (também legíveis em escala de cinza). |
| **Botão de Corte** | `Cortar para prévia` efetiva a transição da fonte preparada para o Programa. |
| **Lateral: Áudio e Saídas** | Medidores de nível, ganho (`−60` a `+12 dB`) e mute por fonte, além de controles e relógios independentes para **Gravação** e **Transmissão**. |
| **Barra inferior** | Ações rápidas (`Parar gravação`, `Silenciar mic 1`), **Marcar destaque** (com confirmação inline) e **Cortes (N)** para abrir a gaveta de pós-produção. |

> **Ergonomia de teclado:** A ordem de foco segue o fluxo natural `fontes → corte → áudio → saídas → destaques`. Sempre que o operador estiver digitando um título ou nome de fonte, os atalhos globais são suspensos automaticamente para evitar cortes acidentais.

### 2. Gaveta Cortes (pós-produção na mesma janela)

![Gaveta Cortes e exportação vertical 9:16 no lvMix](docs/design/gaveta-cortes.png)

Ao clicar em **Cortes (3)** após encerrar as saídas ativas:
- O painel lateral é substituído pela lista de candidatos marcados, exibindo título, *timecode* e estado (`Rascunho`, `Em revisão`, `Aprovado`).
- O botão **Voltar à mesa** restaura o mixer de áudio e o foco original.
- A reprodução de um candidato usa **monitoria local de edição** (nunca entra na mixagem do Programa).
- Todas as edições de limites e aprovações são persistidas e sobrevivem ao fechamento e reabertura da janela.

---

## Arquitetura do sistema

![Arquitetura do sistema lvMix](docs/design/arquitetura-sistema.png)

A arquitetura separa claramente **apresentação**, **estado autoritativo**, **pipeline audiovisual em tempo real**, **workers isolados de I/O** e **persistência**:

### 1. Interface Desktop (`apps/studio/`)
- Construída em **C++ / WinUI 3** nativa para Windows 11.
- Recebe superfícies de visualização de tamanho limitado (Direct3D 11) para Programa e Prévia.
- **Resiliência:** Se a UI travar ou for fechada pelo usuário, o processo do motor continua gravando e transmitindo normalmente. Ao reabrir, a UI se reconecta ao pipe local e sincroniza todo o estado via `GetSnapshot()`.

### 2. Motor Audiovisual (`engine/`)
Motor proposto em **C++20 / CMake**, com a escolha entre **GStreamer** e **libobs oficial** após a prova M0. A arquitetura abaixo descreve os componentes projetados para o processo do motor:
- **`engine/session/` (Controlador Serializado):** Única fonte de verdade do estado da sessão. Valida revisões (`expectedRev`), garante idempotência por `cmdId` e impede comandos concorrentes durante transições (ex.: retorna `BUSY` se outro `Take` ocorrer durante uma dissolução de `300 ms`).
- **`engine/media/` (Pipeline em Tempo Real):**
  - **Vídeo:** Captura via **Media Foundation** e composição em **Direct3D 11** (`1080p30` SDR, tarjas e cartelas).
  - **Áudio:** Captura e mixagem via **WASAPI2** a `48 kHz`, com medição de deriva entre relógios dos dispositivos e compensação gradual.
  - **Relógio Monotônico:** Ancora os *timestamps* (`PTS`) de áudio e vídeo de forma unificada para garantir sincronismo A/V e precisão na marcação de destaques.
  - **Codificação:** H.264 + AAC compartilhados quando os perfis de gravação e transmissão coincidem, alimentando filas independentes com limites de tempo e memória.
- **`engine/automation/`:** Executa regras locais vinculadas ao relógio do Programa (ex.: exibir tarja por tempo determinado).

### 3. Workers Isolados (`workers/`)
O motor **nunca** bloqueia a thread de mídia esperando escrita em disco ou socket de rede:
- **`workers/decoder/`:** Decodifica arquivos de vinheta em processo com privilégios reduzidos, sem acesso à rede e apenas com *handle* de leitura autorizado.
- **`workers/record/`:** Grava em segmentos **Matroska (`2 s`)** com quadro-chave no intervalo. Esta política será confirmada ou adaptada na prova de motor M0. Persiste as marcas fora do contêiner e calcula o `SHA-256` fora da thread de mídia, publica o manifesto por substituição atômica e permite recuperação e montagem de arquivo único após encerramento abrupto.
- **`workers/stream/`:** Envia para destino **RTMPS** com TLS válido e validação de hostname. Em rede saturada, descarta o atraso, sinaliza reconexão e retoma em quadro-chave com cabeçalhos, sem afetar a gravação local.
- **`workers/assistant/` (Marco M5):** Interpretador opcional local para vocabulário fechado em português e detecção de atividade de fala por canal para sugerir cortes — sem jamais executar cortes ou iniciar/parar gravação/transmissão sozinho.

### 4. Persistência, Segurança e Privacidade (`storage/`, `platform/windows/`)
- **Banco local (`SQLite`):** Tabelas `projects`, `inputs`, `scenes`, `scene_layers`, `audio_routes`, `output_profiles` e `schema_version`, com chaves estrangeiras ativas e migração testada em cópia com rollback.
- **Segurança no Windows:** Named pipe local com ACL explícita do logon do usuário (rejeita conexões remotas) e credenciais/chaves de transmissão protegidas por **DPAPI** no escopo do usuário. Chaves nunca aparecem em logs, manifestos, argumentos de linha de comando ou projetos exportados.
- **Isolamento de projetos importados:** Um projeto importado não pode abrir dispositivos automaticamente, gravar em destinos arbitrários, carregar plugins externos ou iniciar saídas.
- **Privacidade:** Telemetria desligada por padrão, registros técnicos locais com retenção sugerida de até 7 dias sem conteúdo pessoal e conformidade com LGPD/GDPR.

---

## Contrato de controle IPC v1 e exemplos

A comunicação entre a UI (`apps/studio/`), regras (`engine/automation/`) e o controlador (`engine/session/`) ocorre por **named pipe local** em **JSON UTF-8** com enquadramento por comprimento (máximo de `64 KiB` por mensagem).

### Operações suportadas na v1
- `SetPreview(sourceId)` — Prepara uma fonte na Prévia.
- `Take(sourceId, transition, durationMs)` — Efetiva a fonte preparada para o Programa (`cut` `0 ms` ou `dissolve` `300 ms`).
- `SetOverlay(overlayId, visible)` — Exibe ou oculta tarjas e cartelas.
- `SetAudio(inputId, gainDb, muted)` — Ajusta ganho (`−60` a `+12 dB`) e mute sem alterar a revisão visual do corte.
- `SetRecording(enabled, recordingId)` / `SetStreaming(enabled, destinationId)` — Inicia ou encerra saídas (`STARTING → RUNNING → STOPPING → STOPPED`, além de `RETRYING` e `FAILED`).
- `GetSnapshot()` — Sincroniza o estado completo após reconexão.

### Exemplo: Executando um corte (`Take`)

**Requisição da UI:**
```json
{
  "v": 1,
  "sessionId": "s1",
  "cmdId": "77777777-7777-4777-8777-777777777777",
  "expectedRev": 18,
  "op": "Take",
  "args": {
    "sourceId": "cam-b",
    "transition": "cut",
    "durationMs": 0
  }
}
```

**Resposta do Motor:**
```json
{
  "v": 1,
  "sessionId": "s1",
  "cmdId": "77777777-7777-4777-8777-777777777777",
  "result": "Applied",
  "rev": 19,
  "programPtsNs": 8333333333
}
```

**Garantias do contrato:**
- Reenviar o mesmo `cmdId` com o mesmo conteúdo retorna o resultado já aplicado (idempotência).
- Reutilizar um `cmdId` com argumentos diferentes retorna `ID_CONFLICT`.
- Enviar um comando baseado em uma revisão desatualizada retorna `STALE_REV`.
- Outros erros tipados: `BUSY`, `UNKNOWN_SOURCE`, `INVALID_ARG`, `ACCESS_DENIED`, `UNSUPPORTED_VERSION`.

---

## Automação local e direção assistida

As regras locais seguem um ciclo explícito e seguro:
`Rascunho → Ensaio em prévia → Armado pelo operador → Disparado → Concluído ou Cancelado`.

Se o operador assumir o controle manual a qualquer momento, ações pendentes conflitantes são invalidadas automaticamente.

### Exemplo: Tarja automática na primeira fala
Frase do operador: *"Na primeira fala da Ana, mostre o nome por três segundos"* (com Ana já vinculada ao `mic-b` e à câmera `cam-b`):

```json
{
  "schema": 1,
  "on": {
    "event": "SpeechStarted",
    "inputId": "mic-b",
    "occurrence": "first"
  },
  "when": {
    "programSourceId": "cam-b"
  },
  "action": {
    "op": "ShowTimedOverlay",
    "overlayId": "tarja-ana",
    "durationMs": 3000
  }
}
```

O motor só consome a ocorrência quando fala e câmera no Programa coincidem, aciona `SetOverlay` e conta os `3000 ms` (`±1 quadro`) a partir do primeiro quadro visível no Programa.

---

## Integração com o Fast Clipper (Pós-produção)

Ao encerrar a gravação, o worker de gravação fecha o arquivo mestre, calcula o `SHA-256` de todos os bytes fora da thread de mídia e publica atomicamente o **Manifesto de Entrega v1**:

```json
{
  "version": 1,
  "recordingId": "830300e4-e0ff-4e74-8528-aa00961e877e",
  "sha256": "0000000000000000000000000000000000000000000000000000000000000000",
  "marks": [
    {
      "id": "8a2785d9-2c78-466b-b6dd-c3fa6a3bbb59",
      "atMs": 32000,
      "title": "Por que começamos o podcast"
    }
  ]
}
```

*(Hash acima é ilustrativo; em produção contém o SHA-256 real do arquivo mestre.)*

### Regras de integridade da pós-produção
- **Chave única `(recordingId, markId)`:** Reimportar o mesmo manifesto com o mesmo arquivo preserva os limites editados e o status de aprovação dos candidatos.
- **Detecção de conflito:** Hash divergente ou mesmo ID com conteúdo diferente gera erro de revisão em vez de sobrescrever o trabalho do editor.
- **Exportação isolada e atômica:** O render `9:16` via FFmpeg só começa por decisão explícita do editor, verifica espaço em disco disponível, grava em arquivo temporário e só promove o `.mp4` final após conclusão íntegra. Queda do worker de pós-produção nunca corrompe o arquivo mestre nem derruba a mesa.

---

## Estrutura proposta do repositório

A organização planejada para a implementação do código-fonte segue a separação de responsabilidades abaixo:

```text
lvMix/
├── apps/
│   └── studio/              # Interface desktop Windows (C++ / WinUI 3), atalhos e Gaveta Cortes
├── contracts/
│   └── v1/                  # Schemas JSON, fixtures e validação do contrato IPC e manifesto
├── engine/
│   ├── session/             # Controlador serializado, máquina de estados e idempotência
│   ├── media/               # Backend escolhido em M0 (libobs ou GStreamer), H.264/AAC
│   └── automation/          # Regras temporais, tarjas e vínculo câmera/microfone
├── workers/
│   ├── decoder/             # Decodificador de vinhetas (privilégio reduzido, sem rede)
│   ├── record/              # Segmentação Matroska 2 s, recuperação e manifesto atômico
│   ├── stream/              # Saída RTMPS isolada com TLS e reconexão em quadro-chave
│   └── assistant/           # Interpretador local em português e sugestões (Marco M5)
├── storage/                 # Esquema SQLite, transações e migrações reversíveis
├── platform/
│   └── windows/             # Named pipes, ACLs, DPAPI e gerenciamento de processos
├── tests/
│   ├── contract/            # Testes unitários e de conformidade do contrato v1
│   └── integration/         # Testes ponta a ponta e injeção de falhas (disco, rede, worker)
├── bench/                   # Sinais sintéticos (contador, flash, bipe) e métricas de hardware
├── packaging/               # Instalador Windows, SBOM, assinaturas e rollback
└── docs/                    # Desenho, especificações, handoff e plano mestre de execução
```

---

## Plano de execução e critérios de qualidade

O desenvolvimento é dividido em marcos incrementais com **validação cruzada em 2 passadas** (um revisor diferente do autor confere contrato/testes unitários e depois reexecuta o fluxo ponta a ponta em checkout limpo no Windows com conta padrão):

| Marco | Foco principal | Evidência para avançar |
|---|---|---|
| **M0 · Contratos e bancada** *(início imediato)* | ADR libobs/GStreamer, build reproduzível, contrato IPC v1, sinais sintéticos (contador + flash + bipe). | Repetição idempotente de comando e recusa de `STALE_REV`. |
| **C1 · Marcação e importação** *(em paralelo a M0)* | Manifesto v1 e importador transacional no Fast Clipper. | 3 marcas em 2 importações geram 3 candidatos persistentes. |
| **M1 · Programa gravado** | Compositor D3D11, 2 fontes, cortes e áudio contínuo. | 30 min com 100 cortes, A/V ≤ 50 ms e quadros perdidos ≤ 0,1%. |
| **M2 · Mesa compacta** | UI WinUI 3 completa, atalhos, renomeação por ID e ensaio de vinheta. | Operação solo dos dois perfis em 1366×768 (125%); ensaio não vaza no ar. |
| **M3 · Gravação e transmissão** | Isolamento de disco (Matroska 2 s) e rede (RTMPS). | Falha de rede ou disco cheio preserva a outra saída; perda ≤ 3 s em queda abrupta. |
| **M4 · Grafismo e automação** | Modelos de tarja/cartela e regras temporais (`1–15 s`). | Duração exata (`±1 quadro`) e precedência total do controle manual. |
| **C2 · Pós-produção na janela** | Gaveta Cortes + render vertical `9:16` com FFmpeg. | MP4 `9:16` decodificado até o fim com áudio; queda do worker preserva mestre. |
| **M5 · Direção assistida** | Sugestão de câmera por fala e comandos em português. | Relatório de acertos; zero cortes sem confirmação do operador. |
| **R1–R3 · Controle móvel** | Mesa touch pareada ao PC na rede do estúdio. | Testar corte, marcação, revogação e reconexão em iOS/iPadOS e Android. |
| **M6 · Homologação e piloto** | Instalador assinado, rollback de versão/banco e ensaio real. | Reprodução independente no mesmo SHA e aceite do operador. |

---

## Mapa da documentação

- [Estudo SMIX/OBS — evidências, escolha do motor e preparação do programa](docs/references/smix-obs.md)

- [Controle móvel por tablet e celular — desenhos, pareamento e ensaio](docs/design/controle-movel.md)

- [Desenho da mesa compacta (PNG)](docs/design/mesa-compacta.png) · [Fonte vetorial (SVG)](docs/design/mesa-compacta.svg)
- [Desenho da Gaveta Cortes (PNG)](docs/design/gaveta-cortes.png) · [Fonte vetorial (SVG)](docs/design/gaveta-cortes.svg)
- [Diagrama de arquitetura do sistema (PNG)](docs/design/arquitetura-sistema.png) · [Fonte vetorial (SVG)](docs/design/arquitetura-sistema.svg)
- [Fluxo da jornada do operador (PNG)](docs/design/fluxo-producao-cortes.png) · [Fonte vetorial (SVG)](docs/design/fluxo-producao-cortes.svg)
- [Comparativo técnico OBS Studio 33.0.3 → lvMix (PNG)](docs/design/comparativo-obs-lvmix.png) · [Fonte vetorial (SVG)](docs/design/comparativo-obs-lvmix.svg)
- [Análise de referência: OBS Studio 33.0.3 e melhorias no lvMix](docs/referencias/analise-obs-studio.md)
- [Especificação da interface, integração Fast Clipper e critérios de aceitação](docs/design/mesa-e-cortes.md)
- [Plano mestre de arquitetura e execução (Revisão 5)](docs/superpowers/plans/2026-12-05-arquitetura-lvmix.md)
- [Handoff para execução coordenada com agentes](docs/handoff/executar-lvmix.md)
