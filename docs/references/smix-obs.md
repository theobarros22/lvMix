# SMIX e OBS — estudo para o plano do lvMix

6 de dezembro de 2026 · Análise estática e documentação pública · Sem ensaio de execução

## Identidade e cobertura

O instalador fornecido tem 472.912.200 bytes e SHA-256 `83ae5e070a789cfa0f6d7bad1a6a58253e5e948302625a1ca841854b0079795a`. Os metadados Windows o identificam como SMIX Installer, versão 1.0.0-beta.20261205.1, empresa SPORE. A assinatura não foi validada nesta inspeção. O arquivo contém um ZIP anexado, lido como dados, com 1.092 entradas e 968.659.134 bytes descomprimidos declarados.

A inspeção REA do contêiner gerou a evidência `ev_7094e344a49658275530fd865c103fdd38a8795e26eab2f9cc67ffb9da8e1c38`. Ela examinou a raiz PE e deixou os membros internos como limite explícito. A investigação complementar leu a tabela ZIP, manifesto, scripts de implantação e diagnóstico, README e um modelo de título diretamente do arquivo. O leitor gerenciado recusou o executável completo por superar seu orçamento de 128 MiB; não foi necessário ampliar esse orçamento para as perguntas respondidas pelos recursos do pacote.

## O que foi confirmado no pacote

| Evidência estática | O que ela sustenta | Limite |
|---|---|---|
| `SMIX-build-manifest.json` declara `motor_version=33.0.0`. O pacote inclui `obs.dll`, bibliotecas libobs/D3D11 e módulos de captura/saída. | SMIX embarca componentes OBS. O site do fabricante também descreve uma compilação personalizada do motor. | Nome de módulo não comprova compatibilidade de uma câmera ou qualidade de saída. |
| Os hashes de `smix64.exe`, `obs.dll` e `rmix.dll` coincidiram com as três entradas correspondentes no manifesto embarcado. | Consistência entre esses três arquivos e o manifesto analisado. | Um manifesto que acompanha os binários não autentica sozinho seu editor. |
| 200 arquivos `.smixtitlepack`. O modelo lido é JSON com formato, versão, nome, design, arquivos e biblioteca; design inclui canvas, fade e layers. Há também modelos HTML de títulos e contagem. | Grafismo pode ser descrito por modelos com versão e parâmetros editáveis. | Animações e desempenho do renderizador não foram observados em execução. |
| `instalador/instalacao-transacional.ps1` define validação de hashes e caminhos, staging, estado de transação, troca de diretórios, recuperação e reversão. | Existe implementação textual de atualização transacional para estudar seu fluxo. | Concluir recuperação exige interromper uma atualização real na bancada e abrir a base restaurada. |
| `instalador/coletar-diagnostico.ps1` inclui funções de remoção de credenciais e dados pessoais antes da geração de relatório. | Há lógica de sanitização implementada no script. | Cobertura da sanitização precisa ser testada com credenciais sintéticas, caminhos, URL e mensagens de bibliotecas. |
| README anuncia instalação por usuário, presets em pasta própria e câmera virtual opcional. | O empacotamento procura separar aplicativo, dados e recurso que pede privilégios adicionais. | Instruções do pacote são material analisado. Nenhum instalador ou comando desse material foi executado. |

O fabricante anuncia preparação de programas, editor, teleprompter, copiloto, convidados remotos, transmissão vertical e controles móveis. Essas declarações ajudam a montar perguntas de produto. Elas não foram tratadas como ensaios deste instalador. [Descrição do fabricante](https://smix.live/en/)

## O que entra no plano do lvMix

1. **Prova comparativa de motor em M0.** Antes de construir captura e integração de GPU, avaliar libobs oficial e GStreamer na mesma bancada de duas fontes. Comparar corte, sincronismo, gravação recuperável, independência disco/rede, distribuição e custo de manutenção. O contrato de sessão e a mesa compacta orientam as duas provas. Registrar um ADR com resultados e escolher um único caminho antes de M1. O pacote SMIX fornece evidência de viabilidade de uma interface própria apoiada em OBS; a API oficial documenta como inicializar, exibir e salvar fontes. [Frontends libobs](https://docs.obsproject.com/frontends)
2. **Preparação por tarefa em M2.** Abrir o perfil Podcast ou Streaming e mostrar uma checagem de câmera/microfone selecionados, espaço para gravar e parâmetros de saída. Rodar e ouvir um ensaio curto. Se a rede falhar, a gravação local deve continuar disponível. Exibir falhas com ação específica, como escolher outro microfone.
3. **Modelos autorais de grafismo em M4.** Nome, função, logo, cores e duração têm campos com limites. O modelo pode ser ensaiado antes de armar. Guardar versão do formato e rejeitar recursos externos não autorizados. Começar com identificação, intervalo e encerramento. Nenhum asset de SMIX é requisito de distribuição do lvMix.
4. **Diagnóstico revisável em M6.** Exibir o resumo antes de salvar um pacote de suporte. A coleta contém versões, erros categorizados e contadores; remover segredos e reduzir caminhos pessoais no ponto de coleta. Injetar chaves conhecidas e comprovar sua ausência no pacote final.
5. **Reversão verificável em M6.** Instalar atualização em staging, verificar inventário e integridade, migrar a base em cópia e manter versão anterior compatível. Fazer a promoção com estado recuperável. Testar interrupção antes/depois da troca e diferenciar o rollback do aplicativo da recuperação da gravação.
6. **Roteiro do apresentador como extensão.** Depois de validar os controles móveis R1–R3, testar roteiro legível no tablet, avanço manual e tamanho de letra ajustável. Um acompanhante por voz exige prova própria de privacidade, ruído e retomada. Isso poderá ajudar quem apresenta e opera sozinho.

## OBS, formatos e marcas para o Fast Clipper

A documentação oficial do OBS demonstra recuperação de arquivo Hybrid MP4/MOV após interrupção, além de marcação de capítulos. Ela informa que os capítulos são gravados na finalização e não são recuperáveis em crash no fluxo descrito. Portanto o lvMix mantém registro persistente de marcas separado do contêiner e só o reconcilia com a mídia após recuperação. O arquivo recuperável e a sobrevivência de cada marca têm gates distintos. [Formatos híbridos e capítulos](https://obsproject.com/kb/hybrid-mp4)

Na prova libobs, comparar a saída Matroska e a alternativa híbrida com H.264/AAC. Verificar fechamento, retomada após crash, compatibilidade FFprobe/Fast Clipper e alinhamento entre PTS original e tempo do arquivo. Se o caminho OBS for escolhido, adaptar a política de segmentação aos recursos efetivamente disponíveis e medir a perda real. O restante da aplicação consome a interface de sessão, não APIs diretas de dois motores simultaneamente.

## Licenças e distribuição

O README do pacote declara GPL-3.0-ou-posterior para SMIX, com partes sob GPL-2.0-ou-posterior e fornecimento de fonte mediante solicitação. O projeto OBS oficial publica sua licença e código. A prova de libobs deve partir da fonte oficial, fixar uma revisão e relacionar licença de cada módulo e binário. Reuso e redistribuição demandam o cumprimento das licenças efetivamente aplicáveis. Antes de adotar libobs, confirmar as obrigações de código-fonte e distribuição do produto resultante e registrar o modelo de distribuição desejado pelo mantenedor. Este documento orienta a engenharia; a decisão de conformidade depende dos componentes finais. [OBS e licença da tag de referência](https://github.com/obsproject/obs-studio/tree/33.0.3)

## Tarefas do chat executor

- Motor entrega ADR com alternativas GStreamer/libobs e os mesmos testes de M1/M3, incluindo falha lenta de disco e perda de rede.
- Interface entrega preparação dos dois perfis com diagnóstico de fonte ausente e ensaio reproduzível.
- Grafismo entrega três modelos autorais e valida importação inválida sem afetar o Programa.
- AppSec/release entrega inventário de build, relatório sanitizado e restauração de aplicativo/base verificada.
- QA reproduz as evidências em conta padrão e registra separadamente o que foi só simulado.

Próximo passo de execução é escolher o motor em M0 e manter as interfaces já especificadas para mesa, controle móvel e Fast Clipper. Recursos avançados anunciados pelo SMIX entram na avaliação de extensões conforme o público pedir e a bancada comprovar.
