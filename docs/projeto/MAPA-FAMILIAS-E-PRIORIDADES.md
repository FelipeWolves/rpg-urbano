# Quadro vigente — 29/11/2026

A [fila técnica por blocos](2026-11-29_fila-tecnica-por-blocos_v01.md) é a referência atual. A ordem de implementação começa por AUT-11 / AUD e AUT-13 / VIS. Consulte cada bloco para ver tarefas disponíveis, aceites e dependências. Abaixo ficam os registros anteriores.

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

Atualizado em22/11/2026 após os aceites Windows. **Demo ~28%**, ponderação em PROGRESSO-GERAL.md. Percentuais por família se sobrepõem: não somar nem tirar média. VIS22→30, ENG45→50, HUB20→30; demais estimativas mantidas por ausência de nova evidência no respectivo escopo.

| Sigla e significado | Estimativa | Prioridade | Próximo desenvolvimento possível | Dependência |
|---|---:|---|---|---|
| VIS — Visual e interação | 40% | P1 | HUD dos modos e feedback de ações/efeitos, com recursos provisórios. | Não requer nova arte para código; cada tela nova recebe aceite posterior. |
| ENG — Integração Unreal | 58% | P1 | Adaptar controladores PvE ao projeto padrão e expor snapshots/eventos para UI. | Pode avançar sem MCP, Android ou recursos finais. |
| HUB — Central de navegação | 45% | P1 | Terminal, Biblioteca e Pub já acessíveis pelos dois Hubs. Validar retorno e navegação no novo pacote. | Código com placeholders independente; conteúdo final depende de amostras. |
| PvE — Encontros e chefes | 70% | P1 | Ritual, Pontuação e Sobrevivência integrados no Terminal. História e Pub já reutilizam encontros. Reteste por rota pendente. | Regras dos controladores prontas; integração independente de arte final; aceite após UI. |
| WAVE — Ondas | 75% | P1 | Conectar contador de ondas e resumo de limpeza/cura ao encontro; usar WaveV2 já testado. | Um encontro integrado; conteúdo definitivo não impede a primeira versão. |
| CIC — Ciclo de jogo e persistência | 37% | P1 | Definir identidade de encontro/modo nos dados e preparar persistência versionada de resultados/recibos; manter idempotência. | Definições econômicas para recompensas finais; armazenamento local pode avançar sem lojas/servidor. |
| HAB — Habilidades | 65% | P1/P2 | Organizar catálogo/dados do kit recebido e descrições; facilitar novos kits sobre os executores existentes. | Fichas novas somente para habilidades não definidas; não exigir o elenco inteiro. |
| SIS — Sistemas gerais | 60% | P1/P2 | Formalizar dados e validação de atributos/resultados e interfaces de inventário/equipamento; separar sistemas por responsabilidade. | Pode estruturar contratos técnicos; regras novas de produto precisam de decisão antes da execução funcional. |
| ESC — Escudos | 80% | P2 / integração | Reutilizar Standard/Silver e ligar suas camadas/descrições ao HUD e à inspeção. | Novos tipos de escudo dependem de ficha; os dois atuais não dependem de pesquisa nova. |
| REG — Regras e contratos de combate | 80% | P2 / sob demanda | Garantir motivos de recusa e resultados observáveis; validar apenas novas regras que entrem no recorte. | Não depende de pesquisa para os contratos já fechados; regra inédita exige definição. |
| SEQ — Equipes sequenciais | 75% | P2 / após Ritual e ondas | Preparar apresentação da equipe ativa, troca e resultado, usando o coordenador e a política v2. | Interface de um encontro e seus resultados integrada primeiro. |
| PAR — Frentes paralelas locais | 70% | P2 / depois de SEQ | Preparar seleção/indicadores de frente, HP global e sinalização de área local/global. | Experiência de uma frente e seleção de alvos estáveis. |
| ART — Arte e animação | 15% | P2 / paralelo | Preparar convenções de nomes, escala, pivô, importação e pontos de conexão; usar placeholders existentes. | Recursos autorais/licenciados para acabamento; planejamento e placeholders não dependem deles. |
| AUD — Áudio, música e vozes | 5% | P2 / paralelo | Estruturar canais/volumes e eventos de áudio; preparar preferências, mute e movimento/ciclo de vida sem áudio final. | Sons/músicas/vozes próprios para integração final e teste auditivo. |
| EXP — Expansão: eventos, campanha e DJ | 18% | P3 | Piloto de História, estante, Atlas, capas e caçadas integrados. Eventos autorais e DJ seguem em aberto. | Recorte e regras de cada experiência; dados narrativos recebidos devem ser reutilizados. |
| AMB — Ambiente e ferramentas | 75% | P2 / quando retomar mobile | Manter ambiente Windows; não instalar MCP nem retomar Android nesta frente. | APK de desenvolvimento e atualização do emulador nesta entrega. Aparelho físico e lojas seguem etapas próprias. |
| COM — Motor de combate | 85% | Manutenção | Reutilizar o motor; adicionar adaptadores ou casos apenas quando a entrega exigir. | Nenhuma nova pesquisa para a base entregue. |
| TIME — Tempo, AP, recargas e extras | 90% | Manutenção | Conectar indicadores/pausa ao relógio existente sem criar relógios concorrentes. | Nova mecânica temporal exige contrato; atuais não precisam ser pesquisadas novamente. |
| RES — Resolução causal e R04 | 90% | Manutenção | Consumir a fila de eventos na apresentação, mantendo o core como autoridade. | Não depende de novas entregas para as regras vigentes. |
| FUN — Fundação e organização inicial | 100% | Manutenção | Manter arquitetura, decisões e instruções atualizadas conforme entregas reais. | Somente mudanças de direção que sejam efetivamente aprovadas. |

AUT significa tarefas autônomas de preparação/integração que atravessam várias famílias; AUT-01–16 foram entregues em recortes próprios, com aceites residuais específicos, não uma nova fila para repetir. PESQ significa pesquisa, sem percentual fixo. PvE: jogador contra ambiente; AP: pontos/barra de ação; HUD: informações exibidas durante a batalha; MCP: ponte de ferramentas opcional, vinculada a ENG/AMB, não família de gameplay. SIS/REG/HAB não estão por iniciar; catálogo completo e extensões continuam abertos.

P1 libera a demo. P2 amplia ou prepara frentes paralelas. P3 é expansão posterior. Manutenção preserva o escopo encerrado e só repete testes quando uma alteração concreta justifica. FUN100% refere-se à fundação inicial, não ao projeto inteiro.

Ordem imediata: adaptadores/HUD PvE → Ritual → ondas/fases → ScoreAttack/Survival → sequenciais → frentes paralelas. Feedback e documentação acompanham cada entrega. Clássico, Android e instalação de MCP não entram nessa sequência.

[Progresso](PROGRESSO-GERAL.md) · [Fila detalhada](FILA-DESENVOLVIMENTO-INDEPENDENTE.md) · [Preparação do usuário](../../entregas/NECESSIDADES-ATUAIS.md).
