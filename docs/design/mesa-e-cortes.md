# Mesa compacta e Cortes

![Desenho da janela principal do lvMix](mesa-compacta.png)

Proposta de experiência para a primeira entrevista e a primeira live. O desenho é estático e editável. [Abrir fonte vetorial](mesa-compacta.svg)

O computador também aceita a operação por um dispositivo pareado. [Tablet e celular no estúdio](controle-movel.md).

## Operação em um notebook

O operador pode ser também o apresentador. Deve conseguir trocar de imagem, conferir os microfones e marcar uma boa fala enquanto acompanha o Programa. A referência funcional é o vMix: preparar a fonte, conferir o estado e executar a tomada. O lvMix usa uma única janela e um único monitor grande. [Guia oficial de operação](https://www.vmix.com/help29/GettingStarted.html)

| Região | Comportamento a construir |
|---|---|
| Monitor | Mostra o que está no Programa. Nome e rótulo aparecem mesmo com transmissão desligada. Perda de sinal mostra cartela e nome da fonte afetada; o operador pode cortar para uma reserva. |
| Faixa de fontes | Podcast inicia com Câmera 1, Câmera 2 e vinheta; Streaming começa com câmera, tela e vinheta. O desenho mostra as quatro fontes de uma sessão configurada. Miniatura e rótulo identificam a fonte preparada. Teclas 1–4 selecionam; o botão de corte ou atalho configurado efetiva a troca. A seleção não mexe no áudio. |
| Áudio e saídas | Um ou dois medidores com nome, nível, ganho e mute por fonte; controles detalhados expandem dentro da lateral. Gravação e transmissão têm estado e relógio próprios. Parar uma saída pede confirmação inline e preserva a outra. Gravação local é suficiente para usar Cortes. |
| Destaques | Ao marcar, confirmar em linha e atualizar a contagem. Disponível durante gravação confirmada. O indicador se refere ao mestre gravado mesmo se o operador já tiver preparado outra fonte. |
| Gaveta Cortes | O botão troca a lateral por título, timecode e estado de cada candidato. “Voltar à mesa” restaura o mixer e o foco. O Programa e os indicadores de saída seguem visíveis. Reproduzir um candidato usa monitoria local de edição, nunca a mixagem do Programa. Para o piloto, prévia de edição com som e render ficam disponíveis após encerrar as saídas ativas. |
| Exportação | Selecionar candidato, ajustar início/fim, escolher enquadramento, conferir prévia e exportar vertical. Mostrar arquivo e duração. Falha oferece repetir. Correções e aprovação persistem após fechar a janela. |

**Layout e acessibilidade.** O desenho usa 1120×764 como referência. Em notebook com 1366×768 e escala de 125%, compactar espaçamentos e medidores, recolher ajustes secundários e manter acessíveis Programa, próxima fonte, corte, mute e marcação. Medir com a área útil real, incluindo barra de tarefas. Verde + texto identificam Programa; âmbar + texto identificam Prévia. Estados também são legíveis em escala de cinza. Ordem de foco: fontes → corte → áudio → saídas → destaques. Digitar títulos suspende atalhos globais.

### Preparar fontes e ensaiar uma vinheta (M2)

No perfil Podcast, o operador pode renomear “Câmera 2” para “Convidada” nos detalhes do cartão. Cada fonte conserva seu ID quando o nome muda. A mesa apresenta o novo nome na faixa, na Prévia e no Programa, preservando atalhos, regras, áudio e a identidade das marcas anteriores. O texto dos destaques já registrados permanece como foi salvo.

Para conferir o fim de uma vinheta, o operador abre seus detalhes na lateral da própria mesa e procura o ponto desejado numa prévia local silenciosa. Só habilitar essa operação para arquivos autorizados. O cursor de ensaio tem estado próprio. Fechar a gaveta ou executar uma tomada descarta o deslocamento de ensaio; a vinheta entra pelo início configurado. Na primeira versão, desabilitar a busca se aquela mídia já estiver em Programa. A faixa principal do desenho continua dedicada a seleção e corte.

**Teste do operador.** Com câmera A em Programa e B em Prévia, renomear B enquanto a gravação segue. Acionar o mesmo atalho e conferir que B continua sendo preparada. Depois, com A ainda no ar, preparar uma vinheta com contador de quadro, arrastar rapidamente ao meio e ao final e soltar. A prévia deve terminar no último instante solicitado. Conferir no arquivo gravado que o ensaio não alterou imagem ou áudio do Programa e que a tomada subsequente começou no ponto configurado. O responsável pela mesa testa o foco do teclado; QA confere o arquivo decodificado.

**Referência de engenharia.** O vmix-utility usa Tauri, React e Rust para operar uma instalação do vMix. Na revisão estudada, o gerenciador lista e renomeia entradas por chave; o controle de posição serializa buscas e lida com respostas de estado que chegam durante o arraste. A separação entre cursor de ensaio e Programa descrita acima é uma proposta do lvMix. Listas de reprodução e multiview remoto ficam para avaliação após o piloto, caso surja uma necessidade de operação. O projeto de terceiros é referência funcional. Para o lvMix, especificar e implementar esses comportamentos de forma independente, considerando a restrição de concorrência da PolyForm Shield 1.0.0. [Gestão de entradas](https://github.com/MikanseiLaboratory/vmix-utility/blob/735aa3843b1464cf6aae2e03948c9206b42300a9/app/src/pages/InputManager.tsx) · [Controle de posição](https://github.com/MikanseiLaboratory/vmix-utility/blob/735aa3843b1464cf6aae2e03948c9206b42300a9/app/src/pages/VideoSeeker.tsx) · [Licença da revisão](https://github.com/MikanseiLaboratory/vmix-utility/blob/735aa3843b1464cf6aae2e03948c9206b42300a9/LICENSE)

## Fronteira com o Fast Clipper

![Gaveta Cortes e exportação vertical 9:16](gaveta-cortes.png)

Desenho da gaveta lateral aberta para revisão de candidatos e exportação vertical. [Abrir fonte vetorial](gaveta-cortes.svg) · [Ver jornada completa do operador](fluxo-producao-cortes.png)

Reutilizar a revisão pública `f6fc041333adec29291f74de294cee8fb2ff8fdc`. O pacote final proposto oferece uma experiência única com um motor audiovisual e um worker de pós-produção distintos. O fonte de referência e os avisos de autoria permanecem rastreáveis. A autorização dada pelo mantenedor nesta conversa contempla usar o componente no lvMix. Conferir no empacotamento as licenças dos componentes efetivamente incluídos, inclusive codecs e modelos de terceiros. [Revisão de referência](https://github.com/theobarros22/fast-clipper/tree/f6fc041333adec29291f74de294cee8fb2ff8fdc) · [Licença do componente](https://github.com/theobarros22/fast-clipper/blob/f6fc041333adec29291f74de294cee8fb2ff8fdc/LICENSE.md)

| Reutilizar do Fast Clipper | Construir no lvMix |
|---|---|
| `VodIngestor.import_local_file` sonda o vídeo e registra SHA-256, projeto e referência de autorização. | Finalização do mestre, autorização da produção, seleção local do arquivo e entrega assíncrona ao worker. |
| Modelo de candidatos, ajuste de limites, estados de revisão e renderização vertical com FFmpeg. O marcador manual do componente gera um novo ID por chamada. | Tabela persistente que associa gravação + ID da marca ao candidato. Importar novamente recupera a edição existente. |
| Enquadramentos, legendas e análise de momentos como capacidades de evolução. | Primeiro piloto valida uma exportação 9:16 com áudio e aprovação humana. Legendas e sugestões automáticas entram depois de medir custo e precisão. |

### Contrato de entrega v1

O gravador associa cada marca ao PTS do Programa efetivamente gravado. Ao finalizar ou recuperar os segmentos, converte para milissegundos na linha do tempo do arquivo entregue. Marcas de intervalos perdidos ficam identificadas para revisão; não deslocar automaticamente para outro assunto. O hash é calculado fora da thread de mídia. Só publicar o manifesto por substituição atômica após fechar e verificar o mestre. O consumidor lê arquivos escolhidos pelo operador e valida a autorização no projeto.

```json
{
  "version": 1,
  "recordingId": "830300e4-e0ff-4e74-8528-aa00961e877e",
  "sha256": "0000000000000000000000000000000000000000000000000000000000000000",
  "marks": [
    {"id": "8a2785d9-2c78-466b-b6dd-c3fa6a3bbb59", "atMs": 32000, "title": "Por que começamos o podcast"}
  ]
}
```

Hash ilustrativo. Em produção usar o SHA-256 de todos os bytes do mestre. Validar versão, UUIDs, título de 1–160 caracteres, instante inteiro dentro da duração e tamanho de manifesto até 1 MiB. Ler o manifesto como dados; caminhos externos, comandos e credenciais ficam fora do contrato. A chave única é `(recordingId, markId)`. Repetições idênticas preservam aprovação e limites editados; conteúdo conflitante ou hash divergente gera erro de revisão. Importação transacional cobre lote, falha e reabertura. Proposta inicial de janela: 15 s antes e 20 s depois, limitada ao arquivo. Só iniciar render por decisão do editor, com espaço em disco verificado e saída escrita em temporário antes de promover o MP4 concluído.

### Aceite no outro chat

1. Gravar ou simular 60 s com contador de quadros e áudio; iniciar a gravação depois do início da sessão. Marcar em 1 s, 32 s e 59 s do arquivo. Conferir os três instantes no vídeo decodificado.
2. Importar, editar o segundo candidato, fechar, reabrir e importar outra vez. Continuam três candidatos com os limites editados. Rejeitar ID conflitante, arquivo trocado e marca fora da duração.
3. Exportar o segundo candidato. Decodificar o MP4 até o fim e medir proporção 9:16, duração escolhida, enquadramento e presença do áudio. Testar cancelamento, disco cheio e exportação concorrente para o mesmo nome.
4. Repetir a jornada Podcast e a jornada Streaming. Marcar durante gravação mantém vídeo e áudio contínuos. Queda do worker mantém mesa e mestre íntegros. Avaliar sugestões e recursos extras somente depois desse ensaio.
