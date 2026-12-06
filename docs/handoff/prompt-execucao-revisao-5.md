# 🧠 AI Brain: Handover de Contexto
Projeto: lvMix | Execução da revisão 5 | Primeira rodada M0

## Objetivo

Atue como arquiteto principal, integrador e coordenador dos agentes de implementação do lvMix. Você tem autorização para dividir tarefas entre agentes, escrever código, compilar, testar e preparar uma PR de integração.

O lvMix é uma mesa de produção ao vivo para Windows 11 x64. O cliente inicial é o apresentador que opera sozinho um podcast pequeno ou uma live. Em uma única janela, ele vê o Programa, prepara a próxima fonte pela miniatura, corta, controla microfones, grava, transmite e marca trechos para editar depois no Fast Clipper. O PC sustenta a produção. Tablet e celular serão controles pareados na rede do estúdio.

A missão desta rodada é entregar uma comparação reproduzível entre libobs oficial e GStreamer, no mesmo PC e sob o mesmo roteiro. A escolha do motor para M1 depende dessa prova. Comece a execução nesta sessão.

## Estado recebido e fontes de verdade

Repositório público: https://github.com/theobarros22/lvMix

Checkout previsto: J:\PROJETOS\lvMix

Revisão 5 do plano: 26855046b14128e2f2e367b3d0614bc288ac8d49

Último commit observado neste handoff: 3ed7fad32b89a9f0fbd42c3e785329690a1dde0b

Leia primeiro:
1. docs/superpowers/plans/2026-12-05-arquitetura-lvmix.md
2. docs/handoff/executar-lvmix.md
3. docs/references/smix-obs.md e docs/referencias/analise-obs-studio.md
4. docs/design/mesa-e-cortes.md e docs/design/controle-movel.md

O plano mestre da revisão 5 mantém a escolha de motor aberta. Alguns desenhos anteriores ilustram GStreamer. Use-os para entender os fluxos. O estudo do SMIX fornece referências de produto. Use dependências oficiais do OBS e do GStreamer para as provas.

## Primeira ação do integrador

Confira o diretório, o remoto, a branch, o estado da árvore e os SHAs de HEAD e de origin/main após fetch. Registre o SHA de partida. Se houver commits posteriores ao handoff, leia o diff e incorpore o que já tiver sido entregue. Preserve alterações locais e use branches codex/lvmix-<frente>. Mantenha builds, SDKs, caches, mídias e resultados no disco de dados.

Inspecione CMakeLists.txt, contracts/v1/, engine/session/, bench/generate_synthetic_media.py, workers/clipper/ e tests/. Compile e rode os testes existentes em configuração com verificações ativas. Registre comandos, resultado e falhas de partida. Reaproveite o controlador, os schemas e o importador. Verifique a relação de ancestralidade dos commits antes de organizar as branches.

## Divisão entre agentes

Você integra e decide. Se houver três vagas para agentes, distribua assim:

• Agente A — libobs. Construa a menor prova que exercite o libobs oficial como motor de um frontend próprio. Mostre duas fontes, preparação de B, tomada de B, áudio independente, exibição do Programa em superfície Windows compatível com a proposta WinUI 3 e gravação recuperável. Registre versão, módulos efetivamente carregados, encoder escolhido e comandos de build.

• Agente B — GStreamer. Construa a prova equivalente com o mesmo contrato e os mesmos sinais. Registre versão, plugins, caminho de captura/composição, encoder e política de filas e gravação. Demonstre o comportamento das saídas sob lentidão. Use a mesma superfície de exibição ou documente exatamente a diferença.

• Agente C — bancada e QA independente. Valide os sinais, escreva um único roteiro de comandos, construa a medição no arquivo e no receptor e prepare as falhas controladas. Congele roteiro, parâmetros e critérios antes de receber os números dos agentes A e B. Reexecute os dois candidatos no mesmo SHA integrado.

• Integrador — cuide dos contratos compartilhados, revise as dependências e licenças por componente, reproduza a regressão C1 e escreva o registro da decisão arquitetural (ADR). Se houver mais uma vaga, delegue C1. Cada frente edita arquivos próprios. O uso do PC, da GPU, das câmeras e do encoder é exclusivo de uma execução de bancada por vez.

## Contrato comum aos dois motores

Use o controlador de sessão existente como autoridade. Prove SetPreview(B), Take(B), repetição idêntica, UUID reaproveitado com outro conteúdo, revisão vencida e GetSnapshot após reconexão. A repetição idêntica deve devolver o resultado original antes de verificar a revisão. Um corte visual deve preservar o microfone ativo.

Registre separadamente o instante do comando, sua aplicação e o primeiro quadro efetivamente observado na saída. Um ACK sozinho não mede o que o espectador vê. Fechar e reabrir a interface deve preservar o Programa e as saídas ativas.

## Bancada comparativa

1. Inventarie Windows/build, CPU, RAM, GPU/driver, disco, dispositivos, SDKs, plugins, versões de FFmpeg/ffprobe e perfil de energia. Fixe resolução SDR 1920×1080, 30 fps, áudio estéreo a 48 kHz, H.264/AAC, bitrate, intervalo de quadros-chave e encoder físico ou de software. Registre o encoder que de fato abriu. Se houver fallback em um candidato, identifique a execução e compare também um perfil comum.

2. Gere as duas fontes sintéticas uma vez e entregue os mesmos arquivos, com SHA-256, aos dois motores. Cada fonte precisa de identificação e contador legíveis. Calibre flash e pulso de áudio em instantes conhecidos e use um tom de microfone contínuo separado para detectar interrupções nos cortes. Há um detalhe no gerador recebido: o flash usa um ciclo de 5 segundos, o áudio é gerado separadamente e a ausência da fonte de texto aciona um fallback sem contador. Verifique a mídia decodificada antes de usá-la como régua.

3. Faça uma passagem curta por candidato para validar o instrumental. Depois execute o mesmo roteiro de 30 minutos e 100 cortes. Para a comparação A/B, faça três rodadas por candidato, alternando qual começa e registrando cada resultado. Use o mesmo PC, os mesmos sinais e o mesmo destino privado. Meça CPU, GPU, memória, latência comando→quadro, desvio A/V, deriva, perdas, repetições e integridade do arquivo até EOF. Guarde resultados individuais e tamanho da amostra.

4. Rode as falhas separadamente, usando apenas mídia sintética, receptor privado e destino de disco descartável com espaço limitado. Interrompa a rede durante gravação; bloqueie a escrita por 30 segundos e simule disco cheio durante transmissão; feche a UI; encerre o processo do motor durante gravação. Observe a saída saudável e meça o trecho efetivamente perdido. Recupere duas vezes e confira duplicação e posição das marcas. Um capítulo gravado só na finalização não substitui o registro durável das marcas.

5. Faça a passagem física com câmeras e microfones reais e teste retirada e retorno de uma câmera. Registre quais resultados vêm de arquivo sintético, dispositivo real e receptor RTMPS. Se faltar hardware ou destino autorizado, continue as etapas independentes e identifique o ensaio pendente, o recurso necessário e o comando para retomá-lo. Peça a Theo apenas o que a máquina e o repositório não permitirem descobrir.

## Critérios registrados antes do teste

• Alvos nominais da revisão 5: desvio A/V absoluto ≤50 ms, deriva início–fim ≤1 quadro, quadros perdidos ou repetidos ≤0,1%, nenhum apagão ou congelamento inesperado acima de 2 quadros no corte seco, tom contínuo preservado e arquivo decodificável até EOF.
• Falha de uma saída: medir a continuidade da saída saudável. Na recuperação, informar a perda em segundos. O alvo de ≤3 segundos pertence à proposta de segmentos de 2 segundos em disco saudável. Para outro contêiner ou estratégia, medir e explicar o resultado.
• Segurança e distribuição: conferir procedência, versões, licenças do conjunto realmente distribuído, validação TLS e ausência de credenciais em logs e argumentos. No repositório público, salvar roteiros, resultados sanitizados e hashes. Mídia pessoal, credenciais e dados da rede do estúdio ficam locais.
• Fast Clipper: três marcas importadas duas vezes devem continuar sendo três candidatos após reabrir o banco, preservando os limites editados e a aprovação. A renderização pesada permanece desligada durante o benchmark.

## Como escolher o motor

Produza uma tabela libobs × GStreamer com valor observado, cenário, evidência e limitação para cada critério. Dê prioridade à integridade da gravação, continuidade de áudio, sincronismo e isolamento das falhas. Entre candidatos que atendam a esses requisitos, compare integração WinUI 3, folga de CPU/GPU no PC alvo, recuperação, empacotamento, obrigações de distribuição e esforço de manutenção.

Se apenas um atender aos requisitos críticos demonstrados, justifique a escolha e registre os riscos residuais. Se ambos atenderem, explique qual diferença mensurada importa mais para o operador de um podcast. Se ambos falharem, ou uma lacuna puder inverter a escolha, registre “decisão pendente”, a menor correção ou ensaio capaz de resolvê-la e seu responsável. Um resultado sintético pode orientar a recomendação provisória. Identifique a homologação física separadamente.

## Entrega e parada desta rodada

Entregue as duas provas compiláveis, instruções de reprodução a partir de checkout limpo, run-manifest.json, metrics.json, qa-report.md e um ADR versionado com a decisão ou a pendência. Inclua SHAs, hashes dos sinais, comandos exatos, resultados brutos sanitizados e link da PR em rascunho. Um agente diferente do autor deve repetir a integração no mesmo SHA e registrar o que reproduziu.

Conclua com cinco respostas para Theo:
1. O que já existia e passou na verificação?
2. O que foi executado com libobs e com GStreamer?
3. Qual diferença apareceu no vídeo, no áudio ou na continuidade da live?
4. Qual motor a equipe recomenda, com qual evidência e qual incerteza?
5. Qual é a primeira tarefa de M1 quando o ADR for aceito?

A entrega desta rodada termina na decisão de M0 ou no bloqueio comprovado. A expansão do motor em M1 começa com um único backend e um ADR aceito.
