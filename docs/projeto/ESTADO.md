> **30/11/2026 — progresso da Pré-Alfa.** A demo integrada foi reestimada em **42,90%** após a integração do Lobo 3D na batalha e o aceite da galeria do Atlas. Os pacotes Windows e Android ainda são da rodada anterior.

> **28/11/2026 — revisão da Pré-Alfa.** A demo integrada foi reestimada em **34,60%**. O Terminal compartilhado, a História, a Biblioteca, as capas e o Quadro Negro estão integrados no recorte de QA. Retestes de jogo e conteúdo definitivo seguem em aberto.

> **28/11/2026 — Terminal na Pré-Alfa.** O [TerminalCore](2026-11-28_terminalcore-mapa-navegacao_v01.md) compartilha catálogo e retorno de sessões entre 2D e 3D. O usuário aceitou o visual das faixas e a seta Voltar com mouse nos dois moldes. O [piloto 2D de QA](2026-11-28_terminal-2d-piloto-qa_v01.md) e a [câmera por setor com atalho 2D](2026-11-28_terminal-3d-setores-atalho_v01.md) compilaram em Win64. Os retestes em jogo, o toque e a geração de novos pacotes continuam na fila.

> **27/11/2026 — Terminal e arquitetura.** A [revisão técnica](2026-11-27_parecer-arquitetura-lobo_v01.md) separa o código existente das novas frentes. AUT-13, QA em janela e Hub 3D provisório seguem disponíveis com os recursos atuais. A revisão orientou os primeiros cortes do Terminal. A interface final do Terminal depende da arte. Hardware mínimo, regras comerciais, provedor, dados de conta e cupons ainda precisam de validação ou decisão. Naquele levantamento, a estimativa da demo era 28,43%.

> **Prioridades vigentes em 23/11/2026.** Apresentação de combate por AUT-13, preparação dos aceites em janela e refinamento do Hub 3D avançam com o material atual. A tela final do Terminal depende da imagem. O mapa editável segue após o aceite dos materiais provisórios e a decisão de formato. Os [afazeres](FILA-DESENVOLVIMENTO-INDEPENDENTE.md) e a [central de entregas](../../entregas/NECESSIDADES-ATUAIS.md) separam execução, materiais e aceites.

> **LAB-PVE-06 — 22/11:** [três frentes com chefe único](LAB-PVE-06-FRENTES-COMPARTILHADAS.md) no Terminal, página3, ataques locais e especial global. Contadores por frente e limite global, sem limite local novo. LAB01–06 em código; aceites02–06 pendentes. Próximo recomendado LAB-QA-01/aceites. Demo ~28% mantida.

> **LAB-PVE-05 — 22/11:** [três equipes sequenciais no Terminal](LAB-PVE-05-EQUIPES-SEQUENCIAIS.md), variantes de chefe fixo/faseado, HP contínuo e HUD. Janela4ações totais/equipe é fixture explícita. Aceites02–05 pendentes; próximo06frentes compartilhadas. Demo ~28% mantida.

> **LAB-PVE-04 — 22/11:** [score/sobrevivência e recibo no Terminal](LAB-PVE-04-SCORE-SOBREVIVENCIA.md). Acessos na página2; janela12ações e meta3turnos naturais são parâmetros de laboratório. Aceites visuais02–04 pendentes; próximo05equipes sequenciais. Demo ~28% mantida.

> **LAB-PVE-03 — 22/11:** [ondas e fases no Terminal](LAB-PVE-03-ONDAS-FASES.md), com HUD/contadores e consulta de transições. Nova integração aguardando aceite visual; LAB-PVE-02 também não teve aceite informado ainda. Próximo LAB-PVE-04, score/sobrevivência. Demo ~28% mantida.

> **LAB-PVE-02 — 22/11:** [Ritual local integrado ao Terminal](LAB-PVE-02-RITUAL-TERMINAL.md), com objetivo, HUD, resultado e tentativas isoladas. Código/testes/build; aceite visual da nova rota pendente. Próximo LAB-PVE-03, ondas/fases. Demo ~28% mantida.

> **LAB-PVE-01 entregue — 22/11:** [observação e contrato de HUD](LAB-PVE-01-CONTRATO-HUD.md), sem nova tela/rota habilitada. Próximo: **LAB-PVE-02, Ritual no Terminal**; não depende de nova entrega. Demais itens da fila continuam planejados. Progresso global ~28% mantido.

# Estado vigente do projeto

07/12/2026. **Demo integrada em aproximadamente 51%** (50,94% ponderados, faixa de 48% a 54%). [Estimativa por área e critérios](PROGRESSO-GERAL.md).

Windows: projeto padrão Unreal compilado; hub com Terminal e piloto Felipe na Arena PvP temporária. Ambos são testes locais, sem PvP online. Base Team comum, kits individuais e saves/sessões separados. Terminal com PV 8.000–14.000; clássico preservado fora da frente atual.

Usuário aprovou cliques únicos, vídeo/skip, esferas, seletor e batalha Felipe até o fim com recargas. Não reabrir por rotina. Novas telas, save real, tutorial específico, matriz de resolução e mobile não estão abrangidos por esse aceite.

Core ESC/SIS/PvE e SIS/REG/HAB têm implementação/testes; modos avançados ainda não têm todos seus acessos/HUD. Próximo desenvolvimento é LAB-PVE-01 e depois Ritual no Terminal, conforme FILA-DESENVOLVIMENTO-INDEPENDENTE.md. Pode avançar com placeholders e dados existentes.

O usuário pode preparar conteúdo final nas 12 pastas entregas/*/recebidos. Prioridade: ficha de um encontro; ícones/retratos/textos; amostra 3D e áudio. Não precisa entregar tudo para o código avançar.

Android e MCP continuam adiados. Sem tela/editor/jogo/instalações/rede nesta revisão documental. Commits locais; push do usuário. Relatórios datados e Git preservam histórico, sem confundir estado anterior com fila atual.

[Progresso](PROGRESSO-GERAL.md) · [Tarefas](TAREFAS.md) · [Pendências](PENDENCIAS.md) · [Recebíveis](../../entregas/NECESSIDADES-ATUAIS.md) · [Base comum](BASE-COMUM-LABORATORIOS.md).
