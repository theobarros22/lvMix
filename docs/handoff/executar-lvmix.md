# Handoff para o chat de execução

O diretório local previsto é `J:\PROJETOS\lvMix`; o remoto público é [theobarros22/lvMix](https://github.com/theobarros22/lvMix). Esta entrega contém desenho, plano e contratos. Os testes do produto e o instalador são entregas dos próximos marcos.

## Prompt para copiar

> Atue como integrador do lvMix. Abra o checkout local em J:\PROJETOS\lvMix e confirme remoto, branch, estado do Git e SHA de main. Leia a revisão 5 do plano, a especificação da mesa e o desenho. Implemente em branches codex/lvmix-<frente>, com agentes separados para contratos/motor, interface, Fast Clipper e QA/AppSec. Comece por M0 e C1 em paralelo. Leia o estudo SMIX/OBS e compare libobs oficial com GStreamer antes de escolher o backend para M1. Mantenha a mesa compacta e o contrato de sessão como referência para os testes. Peça ao responsável pela bancada a configuração real quando necessária. Torne reproduzíveis os testes sintéticos enquanto a homologação física está pendente. Preserve alterações existentes e atribuições. Integre somente após revisão cruzada no mesmo SHA. Entregue resultados por marco, distinguindo simulação de ensaio em hardware.

## Fontes de verdade

- [Plano mestre e todos os gates](../superpowers/plans/2026-12-05-arquitetura-lvmix.md)
- [Desenho da janela](../design/mesa-compacta.png) e [contrato da pós-produção](../design/mesa-e-cortes.md)
- [Tablet e celular: desenhos, gateway privado e matriz de bancada](../design/controle-movel.md)
- [Fast Clipper fixado para análise e implementação](https://github.com/theobarros22/fast-clipper/tree/f6fc041333adec29291f74de294cee8fb2ff8fdc)

- [Estudo SMIX/OBS, preparação da sessão e atualização transacional](../references/smix-obs.md)

## Primeira rodada coordenada

| Frente | Primeiro trabalho | Entrega e revisor |
|---|---|---|
| Motor e contratos | Provar prévia, tomada idempotente e marca no relógio da gravação. Gerar mídia com contador, flash e bipe. | Schema, fixtures e arquivo decodificável. QA mede PTS no arquivo. |
| Mesa compacta | Preparar a janela desktop em WinUI 3 com simulador do contrato. Ensaiar câmera, tela, seleção, corte, mute, marca e gaveta em notebook. | Capturas dos dois perfis, caminhos pelo teclado e teste de estados. Motor revisa comandos; operador revisa legibilidade. |
| Fast Clipper | Fixar a dependência na revisão indicada, preservar a licença e criar o importador transacional e testes de reimportação. | Três candidatos persistentes e um corte revisado com áudio. QA verifica os arquivos e o estado depois de reiniciar. |
| Controle móvel | R1 parte do simulador em paralelo a M0. R2 prova pareamento e transporte; R3 depende de M2/M3 e dispositivos reais. | Interface e gateway entregam ações restritas, QA testa quedas e disputa com o PC; operador confirma legibilidade pelo toque. |
| QA e AppSec | Definir bancada, dados sintéticos, destino privado de ensaio e teste das falhas de disco, rede e worker. | Manifesto e matriz de aprovação. Um segundo agente reproduz cada falha. |

O integrador sela a primeira rodada quando a mesa simulada, o motor e o importador concordarem sobre identidade da gravação, tempo de cada marca e autoridade para colocar uma fonte no ar. A liberação do piloto exige os gates adicionais do plano mestre.
