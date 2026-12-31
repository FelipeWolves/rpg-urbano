# Mapa de famílias e prioridades

<!-- LOBO:resumo -->
> Revisão documental 31/12/2026 · Medição de 21/12/2026 · **Demo estimada em [58,02%](PROGRESSO-GERAL.md)** · r18 candidata à Alfa.
> [P1](PRIORIDADE-1.md) com 6/6 ajustes locais entregues e retestes pendentes. [P2](PRIORIDADE-2.md) com 0/13 concluídas. **P2-10 · Exploração e câmeras (Em curso)**.
<!-- /LOBO:resumo -->

## Situação por família

As famílias compartilham trabalho. A numeração aponta para a fila da P2. Somente as 14 áreas de [Progresso geral](PROGRESSO-GERAL.md) compõem a estimativa da demo.

| Sigla | Família | Entregue ou preservado | Próxima conferência ou entrega |
|---|---|---|---|
| VIS | Visual e interação | Quatro vistas, marcadores e orientação frontal. | P2-01 a 03. Escudos, alvos e leitura no aparelho. |
| ENG | Integração Unreal | Lab-Exp acessível, sessão restaurada no editor. | P1 em pacote. P2-03, 10 e 12. |
| HUB | Navegação | Panorama, horários e vento mais perceptível. | Flashes, nuvens e gesto rápido. P2-09 e 10. |
| PvE | Encontros e chefes | Elemental repetível e enquadramento do dragão aprovado. | Holograma e som. P2-05 e 06. |
| WAVE | Ondas | Coordenador e laboratório disponíveis. | P2-06, transição e resultados. |
| CIC | Ciclo e persistência | Duas fases, selo único e retorno com 31 PV máximos aprovados. | P2-04 e 11, manter o save. |
| HAB | Habilidades | A1 de Felipe confirmada. | P2-02, consulta, passivas e recargas. |
| SIS | Sistemas | Inventários separados, prévia do Selo e fichas por modo. | P2-04B/C/F, conferir persistência, atributos e separação entre modos. |
| ESC | Escudos | Regras Standard e Silver preservadas. | P2-01, camadas, leitura e duração. |
| REG | Regras de combate | Contratos comuns de defesa e resolução já fechados. | Manutenção sob demanda, sem reabrir por motivo visual. |
| SEQ | Equipes sequenciais | Laboratório de equipe aceito no recorte anterior. | P2-07, equipe ativa e troca. |
| PAR | Frentes locais | Três frentes testadas pelo jogador. | P2-07, alcance e PV global. |
| ART | Arte e animação | Quatro correções do Atlas com aceites específicos. | Repouso e texturas. P2-05, 08 e 11. |
| AUD | Áudio | Som da rota aprovado, ajustes de impacto no editor. | Reteste do chefe e P2-13. |
| EXP | Campanha | 1-1 e 1-2 concluídas e retomadas. | P2-11, conteúdo autoral de 03 a 10. |
| AMB | Ambiente e ferramentas | r18 testada parcialmente. Evidência local de vento. | Aceite da r18 e reteste da P1 separados. |
| COM | Motor de combate | Resolução independente da câmera. | Manutenção por alteração de regra. |
| TIME | Tempo e recargas | ATB verificado no editor. | Regressão por mudança de tempo ou interação. |
| RES | Resolução causal | R04 preservado. | Manutenção por alteração de causalidade. |
| FUN | Fundação e organização | Edição local e reabertura automatizadas no Windows. | P2-12, ampliar catálogo e validar autoria manual. |

## Histórico e referências

> **28/11/2026 — revisão por família.** Estimativas revistas com as entregas de Terminal, História, Atlas, capas, Pub e AUT-13. Famílias de combate mantêm as estimativas onde o contrato central já estava estável. Os percentuais por família não são somáveis.

> **28/11/2026 — Terminal na Pré-Alfa.** O [TerminalCore](2026-11-28_terminalcore-mapa-navegacao_v01.md) compartilha catálogo e retorno de sessões entre 2D e 3D. O usuário aceitou o visual das faixas e a seta Voltar com mouse nos dois moldes. O [piloto 2D de QA](2026-11-28_terminal-2d-piloto-qa_v01.md) e a [câmera por setor com atalho 2D](2026-11-28_terminal-3d-setores-atalho_v01.md) compilaram em Win64. Os retestes em jogo, o toque e a geração de novos pacotes continuam na fila.

> **27/11/2026 — Terminal e arquitetura.** A [revisão técnica](2026-11-27_parecer-arquitetura-lobo_v01.md) separa o código existente das novas frentes. AUT-13, QA em janela e Hub 3D provisório seguem disponíveis com os recursos atuais. A revisão orientou os primeiros cortes do Terminal. A interface final do Terminal depende da arte. Hardware mínimo, regras comerciais, provedor, dados de conta e cupons ainda precisam de validação ou decisão. Naquele levantamento, a estimativa da demo era 28,43%.

> **Prioridades vigentes em 23/11/2026.** Apresentação de combate por AUT-13, preparação dos aceites em janela e refinamento do Hub 3D avançam com o material atual. A tela final do Terminal depende da imagem. O mapa editável segue após o aceite dos materiais provisórios e a decisão de formato. Os [afazeres](FILA-DESENVOLVIMENTO-INDEPENDENTE.md) e a [central de entregas](../../entregas/NECESSIDADES-ATUAIS.md) separam execução, materiais e aceites.

> **Fila vigente de 23/11.** Próximo corte: fade dos letreiros e arraste do panorama, seguidos de validação em janela. Mapa editável e deslocamento lateral da câmera 3D aguardam avaliação. A ordem, os aceites e as dependências estão na [fila de desenvolvimento](FILA-DESENVOLVIMENTO-INDEPENDENTE.md).

> **Integração23/11:** recursos ligados à HUD; tutorial padrão no Terminal; busca clássica no Lab - Exp; conclusão local própria, PRAÇA/letreiros corrigidos. Código/testes/build e stage92 aprovados; aceites gráficos/I-O real/mobile separados. Demo~28% mantida. Fonte: docs/projeto/INTEGRACAO-VIS-TUTORIAIS-2026-11-23.md. Próximo: aceite da versão integrada, sem depender da arte futura do Terminal.

> **LAB-QA-01C — 22/11:** persistência compartilhada entre HUD Unreal e QA; 16/16 testes isolados, compilação e stage69 aprovados. Formatos/políticas preservados; saves normais intocados. Aceites LQA-09/10 e runtime Unreal isolado de LQA-14 continuam separados. Demo ~28% mantida. Fonte: docs/projeto/LAB-QA-01C-PERSISTENCIA-COMPARTILHADA.md. Próxima frente independente proposta: revisar contratos de áudio/animação sobre eventos existentes, sem repetir AUT-13.

> **LAB-QA-01B — 22/11:** testes de disco em pasta nova de QA, com codecs reais e backend Windows próprio; saves normais intocados. Não equivale a executar IFileManager/interface Unreal. LQA-14 de integração continua adiado. Próximo independente LAB-QA-01C: contrato compartilhado de persistência; aceites visuais em paralelo. Demo ~28% mantida. Detalhes: docs/projeto/LAB-QA-01B-IO-ISOLADO.md.

> **LAB-QA-01 — 22/11:** feedback de ações e recusas integrado; detalhes consultáveis e matriz de 16 aceites preparada. Código/testes não equivalem a aceite visual ou I/O real. Próximo independente: LAB-QA-01B, I/O em diretório isolado; usuário pode preencher a matriz em paralelo. Demo ~28% mantida. Ver docs/projeto/LAB-QA-01-FEEDBACK-E-ACEITES.md.

> **LAB-PVE-06 — 22/11:** [três frentes com chefe único](LAB-PVE-06-FRENTES-COMPARTILHADAS.md) no Terminal, página3, ataques locais e especial global. Contadores por frente e limite global, sem limite local novo. LAB01–06 em código; aceites02–06 pendentes. Próximo recomendado LAB-QA-01/aceites. Demo ~28% mantida.

> **LAB-PVE-05 — 22/11:** [três equipes sequenciais no Terminal](LAB-PVE-05-EQUIPES-SEQUENCIAIS.md), variantes de chefe fixo/faseado, HP contínuo e HUD. Janela4ações totais/equipe é fixture explícita. Aceites02–05 pendentes; próximo06frentes compartilhadas. Demo ~28% mantida.

> **LAB-PVE-04 — 22/11:** [score/sobrevivência e recibo no Terminal](LAB-PVE-04-SCORE-SOBREVIVENCIA.md). Acessos na página2; janela12ações e meta3turnos naturais são parâmetros de laboratório. Aceites visuais02–04 pendentes; próximo05equipes sequenciais. Demo ~28% mantida.

> **LAB-PVE-03 — 22/11:** [ondas e fases no Terminal](LAB-PVE-03-ONDAS-FASES.md), com HUD/contadores e consulta de transições. Nova integração aguardando aceite visual; LAB-PVE-02 também não teve aceite informado ainda. Próximo LAB-PVE-04, score/sobrevivência. Demo ~28% mantida.

> **LAB-PVE-02 entregue em código:** Ritual no Terminal e ponte Team/PvE, sem novas regras de dano. Aceite visual pendente; próximos ondas/fases em LAB-PVE-03. Percentuais mantidos.

> **22/11 — LAB-PVE-01:** snapshot de encontro e contrato de HUD implementados/testados; mapeamento das demais pontes documentado. Sem novas telas ou aceite visual, percentuais mantidos. Próximo LAB-PVE-02. [Entrega](LAB-PVE-01-CONTRATO-HUD.md).

# Famílias, siglas e prioridades

Atualizado em 10/12/2026. Demo em **55,72%** pelo painel ponderado. As estimativas por família sobrepõem escopos e preservam as notas das frentes sem nova evidência. [Painel da demo](PROGRESSO-GERAL.md)

| Sigla e significado | Estimativa | Prioridade | Próximo desenvolvimento possível | Dependência |
|---|---:|---|---|---|
| VIS — Visual e interação | 53% | P2 | Mapa e interação do percurso aprovados no celular. Legibilidade fica para acabamento. | HUD e demais telas seguem com aceites próprios. |
| ENG — Integração Unreal | 74% | P1 | Armazenamento Android corrigido na r13. Validar o ciclo de edição de uma fase. | Vínculo com capítulos e catálogo ampliado. |
| HUB — Central de navegação | 62% | P2 | Percurso Hub 3D → Terminal 2D → Trem Regional → História aprovado no celular. | Outros destinos e Terminal 3D seguem em frentes próprias. |
| PvE — Encontros e chefes | 73% | P2 | Combate do Elemental concluído e repetido no celular. Kouryshuu segue em validação no seu próprio fluxo. | Kits, rig e recompensas de produção. |
| WAVE — Ondas | 78% | P1 | Ondas já editáveis no rascunho. Testar salvar, reabrir e concluir uma fase criada na aba. | Múltiplos inimigos por onda e seleção de equipe. |
| CIC — Ciclo de jogo e persistência | 57% | P1 | Save, retomada, 31 PV e recompensa única aprovados na r13. | Economia e progressão das próximas fases. |
| HAB — Habilidades | 65% | P1/P2 | Organizar catálogo/dados do kit recebido e descrições; facilitar novos kits sobre os executores existentes. | Fichas novas somente para habilidades não definidas; não exigir o elenco inteiro. |
| SIS — Sistemas gerais | 63% | P1/P2 | Conferir a entrega de recompensa e apresentação no inventário. Preservar as regras dos dois perfis. | Economia, catálogo e balanceamento definitivo. |
| ESC — Escudos | 80% | P2 / integração | Reutilizar Standard/Silver e ligar suas camadas/descrições ao HUD e à inspeção. | Novos tipos de escudo dependem de ficha; os dois atuais não dependem de pesquisa nova. |
| REG — Regras e contratos de combate | 80% | P2 / sob demanda | Garantir motivos de recusa e resultados observáveis; validar apenas novas regras que entrem no recorte. | Não depende de pesquisa para os contratos já fechados; regra inédita exige definição. |
| SEQ — Equipes sequenciais | 75% | P2 / após Ritual e ondas | Preparar apresentação da equipe ativa, troca e resultado, usando o coordenador e a política v2. | Interface de um encontro e seus resultados integrada primeiro. |
| PAR — Frentes paralelas locais | 70% | P2 / depois de SEQ | Preparar seleção/indicadores de frente, HP global e sinalização de área local/global. | Experiência de uma frente e seleção de alvos estáveis. |
| ART — Arte e animação | 28% | P2 / paralelo | Jovem Lobo com textura e corrida na arena. Retarget do clipe e rig do Kouryshuu seguem em aberto. | Arte autoral e validação de movimento. |
| AUD — Áudio, música e vozes | 13% | P2 / paralelo | Som audível e adequado no percurso da r13. | Mixagem final, licenças e áudio do restante do jogo. |
| EXP — Expansão: eventos, campanha e DJ | 33% | P1 História / P3 expansão | Etapas 1-1 e 1-2 aprovadas no celular. Seguir com o Volume 1. | Cenas 03–10, outros contos, eventos e DJ. |
| AMB — Ambiente e ferramentas | 86% | P2 / físico | APK r13 com percurso e desempenho percebido aprovados. S23 Ultra confirmado. Validação final da r18 em aberto. | Distribuição pública, lojas e testes mais amplos. |
| COM — Motor de combate | 85% | Manutenção | Reutilizar o motor; adicionar adaptadores ou casos apenas quando a entrega exigir. | Nenhuma nova pesquisa para a base entregue. |
| TIME — Tempo, AP, recargas e extras | 90% | Manutenção | Conectar indicadores/pausa ao relógio existente sem criar relógios concorrentes. | Nova mecânica temporal exige contrato; atuais não precisam ser pesquisadas novamente. |
| RES — Resolução causal e R04 | 90% | Manutenção | Consumir a fila de eventos na apresentação, mantendo o core como autoridade. | Não depende de novas entregas para as regras vigentes. |
| FUN — Fundação e organização inicial | 100% | Manutenção | Manter arquitetura, decisões e instruções atualizadas conforme entregas reais. | Somente mudanças de direção que sejam efetivamente aprovadas. |

AUT significa tarefas autônomas de preparação/integração que atravessam várias famílias; AUT-01–16 foram entregues em recortes próprios, com aceites residuais específicos, não uma nova fila para repetir. PESQ significa pesquisa, sem percentual fixo. PvE: jogador contra ambiente; AP: pontos/barra de ação; HUD: informações exibidas durante a batalha; MCP: ponte de ferramentas opcional, vinculada a ENG/AMB, não família de gameplay. SIS/REG/HAB não estão por iniciar; catálogo completo e extensões continuam abertos.

P1 libera a demo. P2 amplia ou prepara frentes paralelas. P3 é expansão posterior. Manutenção preserva o escopo encerrado e só repete testes quando uma alteração concreta justifica. FUN100% refere-se à fundação inicial, não ao projeto inteiro.

Ciclo de autoria a acompanhar — criar uma fase na Unreal, salvar, reabrir e jogar. A Rota Dourada da r13 passou funcionalmente no celular.

[Progresso](PROGRESSO-GERAL.md) · [Fila detalhada](FILA-DESENVOLVIMENTO-INDEPENDENTE.md) · [Preparação do usuário](../../entregas/NECESSIDADES-ATUAIS.md).
