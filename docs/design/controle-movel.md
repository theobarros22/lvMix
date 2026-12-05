# Controle da transmissão por tablet e celular

![Mesa do apresentador em tablet e celular](controle-movel.png)

[Tablet em paisagem — desenho editável](controle-tablet.svg) · [Celular em retrato — desenho editável](controle-celular.svg)

**Cenário de uso.** O apresentador está à mesa com o convidado e o PC de produção está fora de alcance. O PC mantém câmeras, áudio, relógio, encoder, gravação e RTMPS. Um navegador pareado na rede privada do estúdio permite dirigir a sessão. O desenho mostra Ana em Programa, Beto preparado e ambas as saídas ativas. Toda confirmação vem do motor do PC. O público continua recebendo o programa se o apresentador bloquear o celular.

## Duas superfícies, uma sessão

| Situação | Tablet | Celular |
|---|---|---|
| Ver a sessão | Programa em destaque e níveis dos dois microfones ao lado. | Um retorno compacto, nome no Programa e estados de transmissão/gravação. |
| Trocar de imagem | Fontes em uma linha, prévia âmbar e botão de corte com o nome da fonte. | Fontes em duas colunas e tomada ao alcance do polegar. Um toque prepara; outro efetua o corte. |
| Controlar som | Mute explícito por microfone. | Mute do apresentador na tela principal; outros canais em “Mais”. Som do retorno desligado para evitar realimentação. |
| Marcar e mostrar uma peça gráfica | Marcar destaque durante gravação; em “Mais”, mostrar/retirar uma tarja previamente carregada. | Mesmas ações. Mostrar a confirmação da marca sem sair da mesa. O PC atribui ID e instante da gravação ao aplicar o comando. |
| Estado das saídas | Ver gravação e transmissão separadamente, inclusive falhas. | Mesmo estado, com texto. No piloto a abertura e o encerramento das saídas ficam no PC. |

Layout por largura e altura úteis. O desenho usa 960×650 e 390×762 unidades de referência. No celular pequeno ou em paisagem, recolher primeiro o retorno, manter corte e marca acessíveis e acomodar a área segura do sistema. Manter alvos de toque de pelo menos 44×44 CSS px, foco visível, zoom e leitura dos estados por tecnologia assistiva. Um toque duplo acidental, rotação ou fechamento de “Mais” não deve gerar ação adicional.

## Pareamento e operação

1. No PC, o operador habilita **Controle móvel** e escolhe a interface privada do estúdio. O PC mostra um QR de convite com uso único, expiração proposta de 90 s e endereço HTTPS acessível naquela rede.
2. O apresentador lê o QR, confere o nome da sessão e solicita acesso. O operador confirma o dispositivo no PC. Um participante pode tentar ler o mesmo QR; a permissão de operar só nasce depois da aprovação local. O PC lista o dispositivo autorizado e permite revogação imediata.
3. Um controlador móvel ativo por sessão no piloto. O desktop mantém autoridade local. Substituição do dispositivo exige aprovação no PC. Ações concorrentes usam revisão de estado; uma prévia que mudou no PC invalida o corte antigo.
4. Em perda de sinal, mostrar **Reconectando**, identificar o último quadro como congelado e desabilitar comandos. Ao voltar do bloqueio de tela, rotação que recarregue a página ou troca de rede, solicitar snapshot da sessão e obter as permissões vigentes. Descartar intenções antigas. Se a confirmação de um comando se perdeu, consultar o resultado pelo mesmo ID; nunca gerar automaticamente uma segunda tomada ou marca.

## Arquitetura para os agentes

O navegador conversa com um gateway opcional no PC em HTTPS/WSS. O gateway recebe uma capacidade local restrita e fala com o motor pelo IPC privado já previsto. O pipe continua restrito à máquina. O navegador recebe apenas a projeção autorizada da sessão: IDs e nomes públicos de fontes, Programa, Prévia, mute, medidores, estado das saídas e confirmação de marcas. Permitir seleção de prévia, tomada de fonte preparada, mute explícito, tarja cadastrada e marcação. Não encaminhar comandos arbitrários, caminhos locais, mídia bruta ou credenciais de plataforma.

**Transporte e pareamento.** Autorizar o socket e cada ação, validar origem, limitar tamanho/taxa de mensagens, aplicar expiração e revogação. Manter segredo de convite fora de logs e tratá-lo como descartável; trocar por sessão de navegador com cookie Secure, HttpOnly e SameSite restrito. O ensaio de infraestrutura deve provar HTTPS confiável em ambos os sistemas: para o piloto assistido, usar hostname do estúdio resolvido no Wi‑Fi privado e certificado válido correspondente, provisionado antes do evento. A navegação a um IP local pode não satisfazer os requisitos de contexto seguro. Expor apenas na interface escolhida, com firewall de rede privada. Verificar que o telefone alcança o PC no Wi‑Fi real do estúdio, inclusive em redes com isolamento entre clientes. [Contextos seguros no navegador](https://developer.mozilla.org/en-US/docs/Web/Security/Defenses/Secure_Contexts) · [Recomendações OWASP para WebSocket](https://cheatsheetseries.owasp.org/cheatsheets/WebSocket_Security_Cheat_Sheet.html)

**Retorno de imagem.** Proposta inicial de miniaturas silenciosas atualizadas do Programa por canal de mídia autenticado separado do fluxo de comandos, com teto de 640×360 e 5 quadros/s. A imagem orienta o apresentador; o botão usa o ID e a revisão confirmados pelo motor. Descartar quadros velhos, reduzir taxa sob carga e manter os controles por texto se o retorno falhar. O gateway não participa da mixagem e não pode bloquear o encoder. Prévia móvel de alta taxa de quadros ou acesso pela internet pública são extensões com orçamento de latência e segurança próprios.

## Entregas e ensaio

| Marco e responsável | Evidência |
|---|---|
| R1 · Interface e contratos, em paralelo a M0/M2 | Simular sessão e executar por toque: preparar Beto, cortar, mutar o microfone de Ana e marcar uma fala. Testar duplicação de toque, disputa com desktop e marca com gravação parada. |
| R2 · Gateway e AppSec, após contrato local | Provar QR, confiança TLS no aparelho, confirmação no PC, expiração, revogação e rejeição de comando fora do escopo. Ao desconectar, o motor e o fluxo local continuam. |
| R3 · QA e operador, após M2/M3, R1 e R2 | Ensaiar Safari/iPadOS e iPhone, Chrome em celular e tablet Android; registrar versões, rede, modelo, orientação e escala. Verificar 30 min de gravação e streaming, troca de fontes, marca no arquivo, queda de Wi‑Fi por 30 s e retorno do repouso sem repetir comandos. |

Metas iniciais na rede do estúdio: p95 do toque até a confirmação visível ≤250 ms em pelo menos 100 comandos, sincronização do estado até 3 s após restabelecer o canal e retorno visual com idade p95 ≤1 s na bancada saudável. Medir separadamente aplicação real do corte no arquivo e recepção do programa. Repetir com controlador e retorno desconectados, comparar as métricas de M1/M3 e conferir o destaque no mestre. Se vídeo remoto falhar, comprovar controle por texto; se o canal de controle falhar, comprovar bloqueio das ações. Apenas a homologação em aparelhos físicos autoriza uma declaração de compatibilidade.
