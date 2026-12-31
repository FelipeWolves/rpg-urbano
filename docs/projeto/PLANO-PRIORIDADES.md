<!-- LOBO:resumo -->
> Revisão documental 31/12/2026 · Medição de 21/12/2026 · **Demo estimada em [58,02%](PROGRESSO-GERAL.md)** · r18 candidata à Alfa.
> [P1](PRIORIDADE-1.md) com 6/6 ajustes locais entregues e retestes pendentes. [P2](PRIORIDADE-2.md) com 0/13 concluídas. **P2-10 · Exploração e câmeras (Em curso)**.
<!-- /LOBO:resumo -->

## Plano de execução

<!-- LOBO:esforco -->
**P2** · 3 planejadas, 1 em curso, 9 em validação, 0 bloqueadas e 0 concluídas.

**Próxima implementação planejada** · P2-11 · A Bola Perdida, cenas 03–10 (Por cena).

| Esforço das frentes planejadas | Quantidade | Entregas |
|---|---:|---|
| Médio | 1 | P2-13 · Abertura e mixagem |
| Grande | 1 | P2-12 · Editores de fases, personagens e chefes |
| Por cena | 1 | P2-11 · A Bola Perdida, cenas 03–10 |
<!-- /LOBO:esforco -->

A medida de esforço é relativa. Uma frente grande pode exigir várias entregas. A P2-11 representa oito cenas, de 03 a 10, com roteiro, arte, integração e aceite próprios. Na P3 ficam expansões posteriores, ainda sem fila dimensionada.

- **P1** · Seis ajustes locais entregues. Conferir pacotes e aparelhos conforme o [roteiro por tópico](VALIDACOES-P1-P2.md#consulta-por-tópico).
- **P2-01 a 03** · Validar escudos, habilidades e formações. Reabrir implementação se surgir uma falha reproduzível.
- **P2-04** · A a C cobrem dados e equipamento, D e E são simulações e F e G tratam das fichas e do Terminal. Faltam os aceites por ambiente. Os valores experimentais ainda não estão liberados para o jogo.
- **P2-05** · [Garra do Kouryshuu](PRIORIDADE-2.md#p2-05a--diagnóstico-do-kouryshuu) em validação no Editor. Vitrine preservada. P2-06 e P2-07 em validação. P2-08 em validação no Editor. A transferência do Gib continua isolada. P2-09 em validação nas três alas. P2-10 em curso com exploração e câmera.

[Ordem completa com esforço](TAREFAS.md#acompanhamento-da-p2) · [Dependências e critérios](PRIORIDADE-2.md#fila-de-execução)

Uma frente de implementação por vez. Acompanhar os retestes da [P1](PRIORIDADE-1.md) separadamente, sem transformar cada aceite pendente em nova implementação.

1. P2-01 a 04 tornam proteção, habilidades, formação e equipamento visíveis.
2. P2-05 a 08 tratam do chefe, resultados, equipes e movimentos.
3. P2-09 e 10 concentram cenário e exploração. [BIB-HD-01](PRIORIDADE-2.md#bib-hd-01--biblioteca) com prévia HD no Editor e referência arquivada. [Terminal HD](PRIORIDADE-2.md#ter-hd-01--terminal-e-praça) integrado no Editor com duas vias. Comparar antes de otimizar. Validar zoom e percurso superior. Avançar com câmera e colisões, locomoção e escada, controles, proximidade e retorno. O [interior modular](TERMINAL-MODULAR.md) depende das peças e terá ensaio próprio antes de ampliar bairros.
4. P2-11 a 13 organizam história, autoria e áudio.

[Quadro de tarefas](TAREFAS.md) · [Critérios por entrega](PRIORIDADE-2.md) · [Medição](PROGRESSO-GERAL.md)

## Referências de ciclos anteriores

> **03/12/2026 — Piloto narrativo 2D.** Planejar uma fatia de A Bola Perdida do acesso pela História ao pós-batalha. Priorizar a integração com as rotas existentes e o contrato de dados, seguidos da apresentação em duas proporções e do aceite com Movimento Reduzido. O resultado do piloto orienta a ampliação a outros contos. [Fila técnica](2026-11-29_fila-tecnica-por-blocos_v01.md#exp--cic--cenas-de-história-e-diálogos-2d).

> **28/11/2026 — revisão da Pré-Alfa.** A demo integrada foi reestimada em **34,60%**. O Terminal compartilhado, a História, a Biblioteca, as capas e o Quadro Negro estão integrados no recorte de QA. Retestes de jogo e conteúdo definitivo seguem em aberto.

> **28/11/2026 — Terminal na Pré-Alfa.** O [TerminalCore](2026-11-28_terminalcore-mapa-navegacao_v01.md) compartilha catálogo e retorno de sessões entre 2D e 3D. O usuário aceitou o visual das faixas e a seta Voltar com mouse nos dois moldes. O [piloto 2D de QA](2026-11-28_terminal-2d-piloto-qa_v01.md) e a [câmera por setor com atalho 2D](2026-11-28_terminal-3d-setores-atalho_v01.md) compilaram em Win64. Os retestes em jogo, o toque e a geração de novos pacotes continuam na fila.

> **27/11/2026 — Terminal e arquitetura.** A [revisão técnica](2026-11-27_parecer-arquitetura-lobo_v01.md) separa o código existente das novas frentes. AUT-13, QA em janela e Hub 3D provisório seguem disponíveis com os recursos atuais. A revisão orientou os primeiros cortes do Terminal. A interface final do Terminal depende da arte. Hardware mínimo, regras comerciais, provedor, dados de conta e cupons ainda precisam de validação ou decisão. Naquele levantamento, a estimativa da demo era 28,43%.

> **Prioridades vigentes em 23/11/2026.** Apresentação de combate por AUT-13, preparação dos aceites em janela e refinamento do Hub 3D avançam com o material atual. A tela final do Terminal depende da imagem. O mapa editável segue após o aceite dos materiais provisórios e a decisão de formato. Os [afazeres](FILA-DESENVOLVIMENTO-INDEPENDENTE.md) e a [central de entregas](../../entregas/NECESSIDADES-ATUAIS.md) separam execução, materiais e aceites.

# Prioridades da Pré-Alfa

**10/12/2026.** O próximo aceite é a [Rota Dourada](ROTA-DOURADA-BOLA-PERDIDA.md) de ponta a ponta no S23 Ultra com a r12 e perfil limpo. Em paralelo, validar criação e edição de fases e persistência dos ajustes da vitrine no [Editor da Unreal](EDITOR-FASES-UNREAL.md). Para os recortes independentes, use a [fila por bloco](FILA-DESENVOLVIMENTO-INDEPENDENTE.md).

## Plano histórico de 19/11

19/11/2026. Revisão do implementado primeiro; prioridade por dependência/risco e menor incremento útil. Não são estimativas de prazo ou consumo. [Plano histórico](historico/2026-11-18/PLANO-PRIORIDADES.md.txt).

Não há revisão obrigatória identificada nos blocos encerrados. A ponte Windows já tem compilação e execução equivalentes ao standalone; não reabrir sem mudança/falha pertinente.

| Ordem | Área/bloco | Próxima entrega delimitada | Dependência |
|---|---|---|---|
| 1 | VIS-01 / escudo | Inspecionar pacote atualizado após autorização; escudo comum já implementado | ESC-01–07 fechados;1/5/resoluções e aceite visual continuam pendentes |
| 2 | ENG-01 — distribuição | Windows limpo, pré-requisitos e comportamento do pacote atualizado | Pacote básico aprovado nesta máquina; sem distribuição final validada |
| 3 | Localização | Definir e validar português no produto, separado do editor | Fluxo visual e textos traduzíveis; inglês mantido no ambiente Unreal |
| 4 | Multiplataforma | Primeiro teste Android, depois fluxo iOS conforme ferramentas/dispositivos | Não adiar decisões de escala/interface até arte final |
| 5 | ART-01 | Direção visual e um personagem original | Arena provisória suficiente para testar |
| 6 | AUD-01 | Pequeno conjunto próprio/licenciado e integração | Fluxo demonstrável; pode anteceder arte quando necessário |
| 7 | EXP-01 | Uma fase ou trecho rítmico | Escopo e aceites definidos antes de expandir |

HAB-01/CIC-01 mínimos estão concluídos. Novas famílias PvE, passivas, condições, inventário, servidor e ATB opcional devem receber contratos próprios; não entrar silenciosamente na tarefa de editor/arena.

## Próxima ação concreta

ESC-01 a ESC-07 fechados e implementados em [ESCUDO-PADRAO.md](ESCUDO-PADRAO.md). Priorizar aceite VIS-01–03 com autorização de abertura. REG/SIS continuam contratos futuros; lista central evita repetir perguntas encerradas. Não reabrir R04/SEQ/PAR nem mudar defesa atual por proposta do documento.


Fechar o aceite visual do VIS-01 conforme VIS-01C.md, preservando o fluxo3×3 já observado; pacote Windows básico já gerado, aberto e encerrado com saída0. Ver ENG-01-PACOTE-RUNTIME.md. Manter inglês como padrão de trabalho Unreal. Diagnóstico em ENG-01-GRAFICO-DIAGNOSTICO.md. Localização do jogo em português será uma tarefa independente; definir estratégia e validar no produto, sem presumir idioma pela configuração do editor. Futuro uso de programa exige autorização específica. Nenhuma execução nesta entrega documental. Não instalar plugin/SDK, alterar toolset ou abrir serviços por antecipação. Preservar fonte única do núcleo e adaptadores separados de apresentação/persistência.

A engine não garante migração sem retrabalho. Não escolher preview por novidade nem inferir desempenho gráfico/mobile dos testes de console ou da commandlet NullRHI.
