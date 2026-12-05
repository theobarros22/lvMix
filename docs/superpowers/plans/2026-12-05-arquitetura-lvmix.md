# lvMix — arquitetura e plano de execução do piloto

Revisão 4 · 5 de dezembro de 2026 · Projeto em planejamento. Os marcos e valores abaixo são metas propostas para validação em bancada.

## 1. Produto, descobertas e decisões de escopo

**Objetivo do piloto.** Uma pessoa opera um pequeno podcast ou uma live em Windows 11 x64. Na mesma janela, prepara a fonte, corta, controla áudio, grava, transmite e marca trechos para revisão e exportação pelo Fast Clipper. Perfil Podcast com duas câmeras e dois microfones; Streaming com câmera, tela e um microfone. Referência SDR 1080p30 e áudio estéreo a 48 kHz. Homologar tempo de preparação, erros e mídia entregue.

**Roteiro do operador.** Escolher perfil → ensaiar → gravar e, se desejado, transmitir → preparar a próxima fonte → cortar → marcar uma fala → fechar gravação → abrir Cortes na mesma janela → revisar e exportar. Cartela, fim de gravação e fim de transmissão são ações independentes.

| Evidência | Decisão para o lvMix | Marco |
|---|---|---|
| Tutorial vMix, 0:54–5:22. Cadastro de fontes, prévia e transições. | Um monitor grande do Programa; a miniatura em Prévia indica o próximo plano. Corte e dissolução preservam o áudio escolhido. | M1–M2 |
| Tutorial, 5:22–7:33. Sobreposições, camadas e áudio têm controles próprios. | Tarja e cartela com modelos próprios. Mixer independente da imagem. Composição livre de várias camadas fica para a extensão de cenas. | M2, M4 |
| Tutorial, 7:33–8:18, e guia comunitário de atalhos. | Perfil de teclas por produção, detecção de conflitos e regras temporizadas. Tecla, botão e automação usam o mesmo contrato do motor. | M2, M4 |
| Tutorial, 8:18–10:20. Distribuição, gravação do programa, ISO e telas externas têm finalidades distintas. | Primeiro entregar um arquivo íntegro e um destino RTMPS. Medir separadamente o custo de gravação por câmera e da saída para telão. | M3, extensões |
| Demonstração pública em vídeo, identificador DgiaLDMMG4Z, 0:03–0:14. O programa alterna entre os participantes após uma instrução sobre quem fala. | Testar sugestão local de câmera por microfone. Qualidade da decisão editorial medida por operador em entrevista real. | M5 |
| Mesmo vídeo, 0:15–0:29 e 0:31–0:40. O apresentador descreve uma identificação de três segundos e uma cartela final com identidade comum. | Incorporar modelos compartilhados, prévia e regras explícitas. Protótipo de comando em português limitado ao catálogo de ações. O vídeo editado não revela a implementação ou a latência. | M4–M5 |
| Triagem de referências comunitárias. O guia de configuração contém uma ficha de atalhos; as demais árvores analisadas têm material de divulgação, metadados ou automação do repositório. | Criar perfis e exemplos autorais. Distribuir apenas componentes com origem e licença conferidas. | M0, M2, M6 |
| Revisão de um exemplo de implantação revelou discrepância entre a recuperação documentada e a implementação. | Atualização só passa na homologação depois de restaurar aplicativo e banco compatíveis e reabrir um projeto real de teste. | M6 |

**Fontes para consulta.** O executável vMix Setup 29.0.0.50 e a captura da página de download ajudaram a identificar a referência; o comportamento veio dos quadros, capítulos e manual. Exemplos públicos complementares: [tutorial original](https://www.youtube.com/watch?v=TfRU1kt_A78), [prévia e programa](https://www.vmix.com/help29/GettingStarted.html), [eventos de automação](https://www.vmix.com/help29/Triggers.html), [gravação ISO](https://www.vmix.com/help29/MultiCorder.html) e [ficha comunitária de atalhos na revisão consultada](https://github.com/vMixpro29/vMix-Configuration-Workflow-Guide/blob/4eb15df2b1c8f5ea8950feb2dbabeb4bf451fa5f/Custom-Shortcuts-Template.md).

**Decisões da bancada.** Theo confirma produção, dispositivos, GPU/driver e destino de ingestão. O agente de motor mede capacidade e define o perfil do encoder. QA registra as limitações antes de comparar os produtos. A disponibilidade comercial do nome continua em aberto devido à presença de Livemix no setor de áudio. [Digital Audio Labs](https://digitalaudio.com/livemix/)

**Desenho da mesa.** Uma janela, Programa em destaque, prévia na miniatura, fontes na base, áudio e saídas na lateral. A gaveta Cortes ocupa a lateral e preserva a área de Programa. O desenho mostra gravação ativa com transmissão desligada. [Ver desenho](../../design/mesa-compacta.png) · [Especificação e contrato](../../design/mesa-e-cortes.md).

**Mesa móvel.** O apresentador pode dirigir o PC pelo navegador de um tablet ou celular pareado no Wi‑Fi do estúdio. O PC continua responsável pela produção. [Desenhos, pareamento e gates R1–R3](../../design/controle-movel.md).

## 2. Arquitetura de Construção e Engenharia

**Stack e fronteiras.** Aplicação desktop local com UI nativa C++/WinUI 3, motor C++20/CMake e GStreamer para relógio, captura, composição e codificação. Executar a captura de vídeo com Media Foundation, áudio com WASAPI e composição por Direct3D 11. Validar esses caminhos na GPU alvo antes de assumir desempenho ou ausência de cópias. Fixar as versões e os plugins no manifesto da primeira compilação reproduzível. A instalação funciona em conta padrão. Um processo de motor mantém a sessão e pode abrir novamente a UI após falha. A troca de estado passa por um único controlador serializado. O fluxo de quadros não depende do ciclo de eventos da interface. [Media Foundation no GStreamer](https://gstreamer.freedesktop.org/documentation/mediafoundation/index.html) · [WASAPI2](https://gstreamer.freedesktop.org/documentation/wasapi2/index.html) · [D3D11](https://gstreamer.freedesktop.org/documentation/d3d11/index.html)

**Caminho de mídia.** Câmeras e vinheta alimentam o compositor de vídeo. O mixer recebe os micros e a trilha da vinheta, com ganho e mute independentes. Uma tomada troca a fonte visual na próxima fronteira de quadro. A tarja tem estado próprio. Monitores de prévia e programa recebem superfícies de visualização de tamanho limitado. Se a UI fechar ou estiver lenta, o motor continua. Ao perder câmera no ar, o motor sinaliza a ocorrência, mostra cartela identificada e permite tomar a reserva. Ao perder o microfone, silencia aquele canal, preserva os demais e sinaliza ao operador.

**Tempo e saídas.** Um relógio monotônico de sessão ancora PTS de áudio e vídeo. Mapear relógios dos dispositivos, medir deriva e compensar gradualmente o áudio. Reancorar a entrada após reconexão. Programa composto e mix master alimentam codificação H.264/AAC. Se os perfis coincidirem, compartilhar os pacotes codificados por filas independentes com limites de tempo e memória. O motor jamais aguarda escrita em socket ou disco no caminho de mídia. Dois workers separados atendem RTMPS e disco. Rede saturada descarta o atraso, informa reconexão e recomeça em quadro-chave com cabeçalhos. Disco cheio ou bloqueado encerra a saída afetada com erro visível, preserva segmentos fechados e mantém a rede. Gravar segmentos Matroska com alvo de 2 s, quadro-chave no intervalo e manifesto atômico após fechamento. A abertura do próximo projeto oferece recuperação e montagem de arquivo único. Limite real de perda no encerramento abrupto deve ser medido. [Relógios](https://gstreamer.freedesktop.org/documentation/application-development/advanced/clocks.html) · [Limites das filas](https://gstreamer.freedesktop.org/documentation/coreelements/queue.html) · [Segmentação](https://gstreamer.freedesktop.org/documentation/multifile/splitmuxsink.html) · [Saída RTMP](https://gstreamer.freedesktop.org/documentation/rtmp2/rtmp2sink.html)

**Contrato de controle v1.** JSON UTF-8, enquadramento com comprimento, máximo 64 KiB, pipe local por sessão. Comandos exigem versão, sessão, UUID de comando, revisão esperada e argumentos tipados. Resposta final após aplicação. Eventos distintos para saúde e progresso assíncrono. Exemplo de tomada:

```json
{"v":1,"sessionId":"s1","cmdId":"77777777-7777-4777-8777-777777777777","expectedRev":18,"op":"Take","args":{"sourceId":"cam-b","transition":"cut","durationMs":0}}
```

```json
{"v":1,"sessionId":"s1","cmdId":"77777777-7777-4777-8777-777777777777","result":"Applied","rev":19,"programPtsNs":8333333333}
```

Demais operações: SetPreview(sourceId), SetOverlay(overlayId,visible), SetAudio(inputId,gainDb,muted), SetRecording(enabled,recordingId), SetStreaming(enabled,destinationId), GetSnapshot(). Take exige que sourceId coincida com a prévia correspondente à revisão. Ganho aceito de −60 a +12 dB. O perfil piloto admite corte de 0 ms e dissolução de 300 ms. Um segundo Take durante a dissolução recebe BUSY. Comando repetido idêntico na sessão devolve o resultado anterior, antes de verificar revisão. Reuso do UUID com outro conteúdo gera ID_CONFLICT. Revisão antiga gera STALE_REV. Outros erros: UNKNOWN_SOURCE, INVALID_ARG, ACCESS_DENIED e UNSUPPORTED_VERSION. Iniciar saída aceita uma transição para STARTING, e OutputChanged confirma RUNNING somente após abrir e escrever no destino. Estados adicionais: RETRYING, STOPPING, STOPPED e FAILED. Eventos trazem sequência monotônica por sessão. Em lacuna, reconectar e obter snapshot. Após reinício do motor há nova sessão e saídas desligadas, sem repetir comandos antigos. Um medidor de áudio não incrementa a revisão de configuração.

**Persistência.** SQLite local por usuário com tabelas projects, inputs, scenes, scene_layers, audio_routes, output_profiles e schema_version. IDs estáveis e chaves estrangeiras ativas. Salvar edição e referências numa transação. Testar migração de cópia e restauração de backup antes de substituir uma base. O projeto guarda configuração e IDs de credenciais. Gravações ficam no diretório que o operador escolheu, com manifesto relativo. Máquina de estados de sessão é volátil. Gravação e transmissão só começam por ação explícita.

**Estrutura de engenharia.**

| Caminho proposto | Responsabilidade |
|---|---|
| apps/studio/ | Operação, atalhos, confirmação de estado, visualização e reconexão |
| engine/session/ e contracts/v1/ | Estado autoritativo, validação, comandos, snapshots e exemplos de contrato |
| engine/media/ | Relógio, aquisição, mixagem, composição, sincronismo e encoder |
| workers/decoder/, workers/record/, workers/stream/ | Decodificação da vinheta com privilégios reduzidos, gravação recuperável e transmissão |
| storage/ e platform/windows/ | Esquema/migrações, autorização de recursos, segredos Windows, IPC e processos |
| tests/contract/, tests/integration/, bench/, packaging/ | Conformidade, falhas, bancada, instalador, inventário de componentes e evidências |

**Segurança e privacidade.** O usuário local autenticado opera uma sessão sob sua conta Windows. O pipe tem ACL explícita do logon, rejeita conexões remotas e exige capacidade de sessão entregue por handle privado na abertura da UI. Limitar comandos por função do processo. A UI solicita destino ou gravação por ID. Só o worker de rede recebe a chave necessária à sessão. DPAPI no escopo do usuário protege o segredo persistido. Reconhecer que processos já comprometidos na mesma conta continuam um risco. Redigir no ponto de coleta erros de biblioteca, URL, caminhos, chaves e dados de mídia. Não passar chave em argumentos de processo. RTMPS exige TLS válido e validação de hostname. Exportar um projeto elimina segredos. [Segurança de named pipes](https://learn.microsoft.com/en-us/windows/win32/ipc/named-pipe-security-and-access-rights) · [DPAPI](https://learn.microsoft.com/en-us/windows/win32/api/dpapi/nf-dpapi-cryptprotectdata) · [OWASP Logging](https://cheatsheetseries.owasp.org/cheatsheets/Logging_Cheat_Sheet.html)

Projeto importado não pode abrir dispositivos, escolher destinos arbitrários, solicitar arquivos externos automaticamente nem iniciar saídas. Validar versão, tamanho, enums e limites de mídia. Decodificador da vinheta recebe handle de leitura autorizado, com privilégio reduzido e sem rede. Restringir plugins aos binários empacotados; não carregar plugins de pastas do projeto. O gravador só acessa o destino autorizado; validar também junctions/reparse points e criação exclusiva de nomes internos. Registrar riscos residuais e bloquear ingestão de clipes arbitrários até demonstrar o isolamento no Windows alvo.

Imagens, vozes e identificadores exigem mapa de finalidades, agentes de tratamento, fundamento, destinos, retenção e atendimento a titulares por operação. Registros técnicos locais por até sete dias como proposta inicial, sem conteúdo nem caminhos pessoais. Operador controla a retenção das gravações e autoriza exportações. Revisar separadamente cópias externas com o destino e exigir criptografia do volume quando o contexto da produção a demandar. Telemetria desligada. Diagnóstico exportável e revisável. Avaliar aplicabilidade territorial, transferências e contratos de cada piloto antes de usar material identificável de terceiros. [LGPD](https://www.planalto.gov.br/ccivil_03/_ato2015-2018/2018/lei/l13709.htm) · [GDPR](https://eur-lex.europa.eu/eli/reg/2016/679/oj/eng)

**Interfaces novas.** Em `engine/automation/`, regras locais consomem eventos tipados (por exemplo, início de fala sustentada ou fim da vinheta) e geram comandos limitados aos recursos do projeto. Em `apps/studio/`, botão e perfil de atalhos usam o mesmo despachante. Em `workers/assistant/`, o interpretador opcional recebe texto com nomes lógicos de fontes e devolve apenas um rascunho estruturado. O piloto pode interpretar um vocabulário fechado em português localmente. Uma integração futura com modelo externo exige opção explícita, análise de dados e fallback local. A fala da entrevista alimenta só a detecção local por canal; comandos do operador entram por campo dedicado. Captura de voz do operador, se adicionada, exige acionamento próprio.

**Ciclo da regra.** Rascunho → ensaio em prévia → armado pelo operador → disparado → concluído ou cancelado. Guardar em SQLite perfis, vínculos de teclas, modelos gráficos e definições de regras com versão. Manter armação, contadores e timers apenas na sessão. Reimportação ou reinício abre as regras desarmadas. O motor resolve nomes em IDs, recusa fonte ausente, modelo desconhecido, duração fora da faixa do piloto (1–15 s) ou ação não permitida. O assistente não pode iniciar ou encerrar gravação/transmissão nem emitir um corte. Quando o operador toma controle manual, invalidar as ações pendentes afetadas.

**Exemplo de rascunho**, gerado pela frase “Na primeira fala da Ana, mostre o nome por três segundos”. O operador já associou Ana ao microfone B e ao modelo de identificação. Este objeto usa schema próprio, distinto do envelope de comandos do motor.

```json
{"schema":1,"on":{"event":"SpeechStarted","inputId":"mic-b","occurrence":"first"},"when":{"programSourceId":"cam-b"},"action":{"op":"ShowTimedOverlay","overlayId":"tarja-ana","durationMs":3000}}
```

O motor executa a ação validada por meio de SetOverlay, contando a duração desde o primeiro quadro visível do Programa. A condição when.programSourceId vincula a identificação à câmera da pessoa no Programa. No perfil Entrevista esse filtro vem ativo e a ocorrência só é consumida quando fala e câmera correspondem. O prazo de retirada pertence à instância daquela exibição. Substituir a tarja ou cancelar a regra invalida seu temporizador anterior. A prévia usa relógio e saída de ensaio separados.

## 3. Entregas e ordem de execução

| Marco | Dependências | Trabalho a executar | Evidência para avançar |
|---|---|---|---|
| M0 · Contratos e bancada | Pode começar agora | Inventariar dispositivos. Criar build Windows reproduzível e testes do contrato. Gerar duas fontes numeradas, flash e bipe com referência temporal comum. Congelar IDs, snapshots, limites e erros. | Build em checkout limpo. Repetir comando e recusar revisão obsoleta. Manifesto de bancada e instrumentos versionados. |
| M1 · Programa gravado | Contrato e sinais de M0 | Compor duas fontes, aplicar cortes e manter áudio contínuo. Gerar primeiro arquivo local. Repetir com duas câmeras/microfones reais e testar reconexão. | Arquivo decodificado até o fim, com 100 cortes em 30 min e medidas de sincronismo conforme seção 5. Ausência de hardware bloqueia a homologação física. |
| M2 · Mesa compacta | UI inicia com M0 e integra M1 | Programa, prévia na faixa de fontes, corte/dissolução, mixer, títulos, atalhos. Captura de tela permite escolher janela ou monitor, ver prévia e trocar para reserva em perda de fonte. | Uma pessoa conclui os dois roteiros em uma janela; foco e retorno da UI preservam o Programa. |
| M3 · Gravação e transmissão simultâneas | M1; workers podem iniciar com pacotes sintéticos de M0 | Isolar escrita em disco e rede, monitorar filas, fechar segmentos e montar arquivo final com recuperação. Medir no receptor RTMPS. | Ensaios independentes de rede indisponível, disco cheio e disco travado. Saída saudável preservada. |
| M4 · Grafismo e automação local | M2 e relógio de M1 | Modelos editáveis de tarja/cartela, editor de regra, ensaio, armação e cancelamento. Implementar a regra de primeira fala com sinal simulado e depois com detecção local. | Nome/cor/duração conferidos em prévia e arquivo; repetir evento ou substituir tarja não causa remoção indevida. Operação manual disponível durante todo o ensaio. |
| M5 · Direção assistida | M2 e M4; roteiro rotulado pode ser produzido em M0 | Associar microfone e câmera. Comparar atividade por canal, calibrar fala sustentada, usar intervalo mínimo entre sugestões. Exibir sugestão com validade e permitir aceitar ou ignorar. Ensaiar pedidos em português para preparar câmera, identificação e cartela. | Relatório de acertos, atraso, sugestões duplicadas e correções editoriais. Perda do assistente preserva a operação manual. Demonstração com dois participantes. |
| C1 · Marcação e importação | Em paralelo a M0, com mídia sintética | Especificar destaques e testar ID, tempo relativo, vínculo ao mestre e reimportação. | Três marcas em duas importações produzem três candidatos persistentes. |
| C2 · Pós-produção na mesma janela | C1, M2 e arquivo final de M3 | Revisar limites e executar exportação vertical isolada com Fast Clipper. | Reabrir edição, exportar MP4 com áudio, encerrar worker durante render e verificar integridade do mestre. |
| M6 · Homologação e piloto | M1–M4, C1–C2, R1–R3 para o piloto móvel e bancada; M5 opcional | Ensaiar podcast e streaming solo; validar licença, instalador, reversão e matriz de falhas. | Outro agente reproduz a gravação e o corte vertical do mesmo SHA e obtém aceite do operador. |

**Primeiras tarefas no chat executor.** Fixar o SHA deste plano, confirmar a bancada e distribuir M0 e C1 em paralelo. M0 prova SetPreview(B), Take(B), repetição e revisão vencida. C1 usa mídia sintética, três marcas e reimportação. [Handoff para o novo chat](../../handoff/executar-lvmix.md).

**Extensões e condições de entrada.** Para eventos com telão, começar por saída limpa em segundo monitor e composições de palestrante + apresentação. ISO precisa demonstrar escrita sustentada e sincronismo de arquivos individuais. Replay esportivo exige orçamento de memória/disco e teste de reprodução com Programa ativo. NDI, OMT, SRT, SDI/HDMI dedicados e controle físico exigem casos de uso e dispositivos/SDKs compatíveis. Múltiplos destinos, HDR, chamadas remotas e grupos de roteamento de áudio têm ensaios próprios. Corte automático por fala é evolução do modo sugestão, condicionado a aceitação editorial em sessões reais, comportamento previsível em sobreposição e retorno manual imediato. Nenhuma extensão bloqueia a entrevista do primeiro piloto.

**Detalhamento M2 — preparação de fontes.** A mesa permite renomear cartões por ID e ensaiar a posição de uma vinheta na lateral. QA comprova que as duas operações preservam a imagem e o áudio do Programa e testa a tomada depois do ensaio. [Fluxo, evidência de referência e teste de bancada](../../design/mesa-e-cortes.md#preparar-fontes-e-ensaiar-uma-vinheta-m2).

## 4. Coordenação de agentes

O integrador congela contratos e revisa mudanças de schema com seus consumidores. Cada frente trabalha em branch `codex/lvmix-<frente>`. Entregar SHA base/final, arquivos, instruções de reprodução, resultados esperados e obtidos, falhas conhecidas e reversão. Em cada linha, a última coluna é um prompt para despacho.

| Responsável | Escopo e entregável | Ordem e comando de trabalho |
|---|---|---|
| Theo / operação | Escolha da bancada, roteiro, identidade visual autorizada, rótulos de direção e aceite editorial. | Desde M0: “Grave um ensaio com fala alternada, silêncio, interrupção e risada. Marque onde faria um corte ou manteria a reação em quadro.” |
| Principal / contratos | `contracts/v1/`, `engine/session/`, fixtures, validação de estado e política de comandos por origem. | M0: “Implemente o contrato, prove idempotência e reconexão; publique os exemplos para mesa, regras e QA.” |
| Motor | `engine/media/`, relógio, mixagem, compositor, encoder e medidas de hardware. | M0–M1: “Grave 100 cortes com áudio contínuo, reconecte uma fonte e entregue a mídia decodificada e as medidas.” |
| Mesa e grafismo | `apps/studio/`, perfis, MIDI/controlador como extensão, modelos visuais e ensaio. | A partir dos exemplos M0: “Entregue perfil Entrevista, prévia, mesa por teclado e modelos de identificação/encerramento. Demonstre reabertura sem perda do Programa.” |
| Saídas e dados | `workers/record/`, `workers/stream/`, `storage/`, migração e manifesto. | Em paralelo ao motor: “Demonstre arquivo, receptor RTMPS, saturação por saída e recuperação repetível com segmentos reais.” |
| Automação e assistência | `engine/automation/`, `workers/assistant/`, regra local, relógio simulado e fixtures de português. | Após M0, integre em M4–M5: “Ensaie a tarja de 3 s e a sugestão de câmera; rejeite rascunho inválido e dê precedência ao comando manual.” |
| AppSec e release | `platform/windows/`, `workers/decoder/`, `packaging/`, fronteiras IPC, SBOM e migração reversível. | Desde M0: “Demonstre instalação limpa, proteção de segredos e restauração de uma versão compatível após atualização interrompida.” |
| Integração Fast Clipper | C1–C2, importador idempotente, revisão persistente e exportação isolada. | “Demonstre três marcas em dois imports, edição preservada e MP4 9:16 com áudio.” |
| Controle móvel | R1–R3, navegador responsivo, gateway LAN e sessão revogável. | “Prove tomada concorrente, reconexão sem replay e continuidade de gravação em aparelhos reais.” |
| QA independente | `tests/integration/`, `bench/`, sinais de teste, evidências, comparação e revisão entre frentes. | Desde M0: “Reexecute no SHA integrado. Meça no arquivo/receptor, reproduza falhas e registre aprovado, reprovado ou bloqueado para cada marco.” |

## 5. Protocolo de Análise e Reanálise (Quality Gates)

**Primeira passada por entrega.** Revisor diferente do autor confere contrato, valida entradas, reexecuta casos nominal, inválido e repetido, verifica ciclo de vida e liberação de recursos. Inspeciona pastas tocadas, propriedade das filas, timestamps, limites, privilégios, licenças novas e redação dos logs. A mudança apresenta um teste que falharia antes para cada correção de regressão. A UI precisa diferenciar solicitado, confirmado, reconectando e falho.

**Segunda passada em integração.** Integrar em checkout limpo e reexecutar o caso ponta a ponta em computador Windows com conta padrão. Registrar GPU, driver, dispositivos, build dos dois aplicativos, codec, bitrate, perfil de energia e destino privado de ingestão. Medir vídeo e áudio no arquivo decodificado e no receptor de teste. Não inferir latência do vídeo pelo ACK. Usar vídeo com contador e sinal audiovisual calibrado. Em falha, anexar menor reprodução, devolver ao autor, revisar por outro agente e repetir o gate e seus consumidores.

| Cenário obrigatório | Critério proposto para aprovação |
|---|---|
| Regime nominal | 30 minutos, 100 cortes, 1080p30/48 kHz. Desvio absoluto A/V ≤50 ms. Variação início–fim ≤1 quadro. Quadros perdidos/repetidos em regime ≤0,1%. Sem apagão ou congelamento inesperado maior que 2 quadros em corte seco e sem interrupção do tom contínuo do microfone de teste ao cortar. Decodificar o arquivo até EOF. |
| Queda e retorno da câmera | Cartela e aviso identificam a fonte. Outra câmera selecionável. Áudio e gravação permanecem ativos. Após reconexão o PTS segue monotônico. |
| Perda de rede e lentidão de disco | Cortar a conexão e, em ensaio separado, bloquear escrita por 30 s e simular disco cheio. A saída saudável mantém os critérios nominais. A mesa apresenta estado real. Reconexão da rede parte de quadro-chave. |
| Encerramentos | Fechar a UI deixa o Programa ativo. Encerramento abrupto do motor permite decodificar todos os segmentos já publicados no manifesto. Alvo ≤3 s perdidos na configuração de segmentos de 2 s e disco saudável. Medir perda real e testar recuperação duas vezes, sem duplicação. |
| Fronteiras e dados | Outro usuário e cliente remoto sem pareamento não comandam sessão. O pipe só aceita processos locais. No gateway, o dispositivo aprovado só exerce as ações R2 e perde acesso ao ser revogado. Certificado inválido impede streaming. Projeto inválido não aciona dispositivos ou rede. Chave sintética não aparece em logs, projeto, manifesto, linha de comando ou exportação. |
| Vantagem sobre vMix | Rodar cada produto 3 vezes, alternando a ordem, na mesma máquina e com os mesmos sinais. Registrar tempo até o ar, ações erradas, latência comando→saída pela captura e distribuição de amostras, informando tamanho e experiência do operador. Requerer evidência de melhora no indicador anunciado antes de declarar vantagem. |

| Cenário adicional | Evidência exigida |
|---|---|
| Perfil de operação | Dois perfis com vínculos diferentes. Detectar conflito no mesmo contexto antes de salvar. Digitação no campo de nome não dispara atalho. Tecla mantida faz uma tomada. Teclado e botão produzem a mesma transição de estado. |
| Regra temporal | Tarja durante 3 s ±1 quadro na gravação de 30 fps. Evento repetido não reinicia o prazo. Troca de tarja impede que o timer anterior retire a nova. Regra desarmada ou ensaiada não altera o Programa. |
| Sugestão editorial | Rodar roteiro rotulado com fala sustentada, simultânea, silêncio, risada e reação. Registrar aceitas, ignoradas, corrigidas e atraso desde a fala. Zero tomadas sem confirmação. A confirmação de sugestão expirada falha; corte manual tem precedência. |
| Comando em português | Testar preparação de câmera, tarja de primeira fala e cartela final, com nomes ambíguos e fonte ausente. Exibir rascunho ou pedir correção; em ambiguidade, manter estado atual. Com assistente indisponível, os três fluxos manuais continuam. |
| Instalação e rollback | Verificar assinatura e integridade do pacote. Instalar A, criar projeto de referência, atualizar para B migrando a base em cópia, interromper antes e depois da promoção. Restaurar A e base compatível, abrir projeto, conferir mídias por hash e saídas desligadas. Executar em conta padrão, com proteção do sistema ativa. |

**Aceite dos novos fluxos.** Testar em notebook 1366×768 a 125% com teclado e mouse. Selecionar e marcar preservam o Programa; apenas o corte altera o plano. Abrir Cortes preserva o monitor e o controle de retorno. Renderização pesada espera o fim das saídas ativas. Falha no worker preserva a gravação. Reimportar após editar e reiniciar não perde decisões editoriais.

**Aprovação de fase.** Revisor diferente do autor reexecuta o conjunto pertinente ao marco no mesmo SHA. Defeitos críticos/altos são corrigidos e retestados; achados menores têm responsável e prazo. Para o piloto, anexar `run-manifest.json`, `metrics.json`, `qa-report.md` e hashes de amostras sintéticas. Hardware ou destino indisponíveis deixam o respectivo gate bloqueado. A revisão deste documento não constitui validação do software.
