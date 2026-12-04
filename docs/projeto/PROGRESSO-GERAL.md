> **28/11/2026 — História QA e AUT-13.** O piloto narrativo usa um mapa fictício, as sessões PvE existentes e save separado. O acabamento de combate mostra ator, alvo e fases da ação. O aceite visual e de áudio e o teste de retomada em jogo seguem no [roteiro de reteste](2026-11-28_historia-qa-e-aut13_v01.md).

> **28/11/2026 — Terminal na Pré-Alfa.** O [TerminalCore](2026-11-28_terminalcore-mapa-navegacao_v01.md) compartilha catálogo e retorno de sessões entre 2D e 3D. O usuário aceitou o visual das faixas e a seta Voltar com mouse nos dois moldes. O [piloto 2D de QA](2026-11-28_terminal-2d-piloto-qa_v01.md) e a [câmera por setor com atalho 2D](2026-11-28_terminal-3d-setores-atalho_v01.md) compilaram em Win64. Os retestes em jogo, o toque e a geração de novos pacotes continuam na fila. Essas entregas entraram na revisão ponderada de 34,60%. Os aceites de execução continuam pendentes.

> **27/11/2026 — Terminal e arquitetura.** A [revisão técnica](2026-11-27_parecer-arquitetura-lobo_v01.md) separa o código existente das novas frentes. AUT-13, QA em janela e Hub 3D provisório seguem disponíveis com os recursos atuais. A revisão orientou os primeiros cortes do Terminal. Os novos pacotes seguem em etapa futura. A interface final do Terminal depende da arte. Hardware mínimo, regras comerciais, provedor, dados de conta e cupons ainda precisam de validação ou decisão. Naquele levantamento, a estimativa da demo era 28,43%.

> **Prioridades vigentes em 23/11/2026.** Apresentação de combate por AUT-13, preparação dos aceites em janela e refinamento do Hub 3D avançam com o material atual. A tela final do Terminal depende da imagem. O mapa editável segue após o aceite dos materiais provisórios e a decisão de formato. Os [afazeres](FILA-DESENVOLVIMENTO-INDEPENDENTE.md) e a [central de entregas](../../entregas/NECESSIDADES-ATUAIS.md) separam execução, materiais e aceites.

> **Versão oficial atual: v0.28-pre-alpha.** A estimativa ponderada neste painel é da demo integrada. As versões e mudanças de fase seguem o escopo completo de produção e os critérios da [política oficial](POLITICA-VERSIONAMENTO.md).

> **23/11/2026.** O Hub 3D teve o enquadramento e o deslize aceitos no teste do usuário. O APK abriu no Pixel 7 virtual e confirmou toque, vídeo e rotação. [Testes Android](ANDROID-DEPENDENCIAS.md)

> **Halo/mouse23/11:** glow por mascara Gaussiana dos glifos, texto nitido; GameOnly substituido por GameAndUI/DoNotLock e foco explicito. Fonte/brilho anterior preservados. Ponteiro10/10, build e stage101 aprovados; confinamento real/clique/halo aguardam reteste. Fonte docs/projeto/HUB-HALO-E-MOUSE-2026-11-23.md. Demo~28% mantida.

> **Reteste23/11:** usuário aceitou logo, PRAÇA e direção tipográfica. Letreiros agora Light/menores, hover só luminoso no padrão; alto contraste preservado. Content/Presentation excluído da importação automática apenas no projeto. Build/stage93 aprovados; acabamento e supressão do aviso aguardam reteste. Fonte docs/projeto/HUB-LETREIROS-E-IMPORTACAO-2026-11-23.md. Demo~28% mantida.

> **Integração23/11:** recursos ligados à HUD; tutorial padrão no Terminal; busca clássica no Lab - Exp; conclusão local própria, PRAÇA/letreiros corrigidos. Código/testes/build e stage92 aprovados; aceites gráficos/I-O real/mobile separados. Demo~28% mantida. Fonte: docs/projeto/INTEGRACAO-VIS-TUTORIAIS-2026-11-23.md. Próximo: aceite da versão integrada, sem depender da arte futura do Terminal.

> **LAB-QA-01C — 22/11:** persistência compartilhada entre HUD Unreal e QA; 16/16 testes isolados, compilação e stage69 aprovados. Formatos/políticas preservados; saves normais intocados. Aceites LQA-09/10 e runtime Unreal isolado de LQA-14 continuam separados. Demo ~28% mantida. Fonte: docs/projeto/LAB-QA-01C-PERSISTENCIA-COMPARTILHADA.md. Próxima frente independente proposta: revisar contratos de áudio/animação sobre eventos existentes, sem repetir AUT-13.

> **LAB-QA-01B — 22/11:** testes de disco em pasta nova de QA, com codecs reais e backend Windows próprio; saves normais intocados. Não equivale a executar IFileManager/interface Unreal. LQA-14 de integração continua adiado. Próximo independente LAB-QA-01C: contrato compartilhado de persistência; aceites visuais em paralelo. Demo ~28% mantida. Detalhes: docs/projeto/LAB-QA-01B-IO-ISOLADO.md.

> **LAB-QA-01 — 22/11:** feedback de ações e recusas integrado; detalhes consultáveis e matriz de 16 aceites preparada. Código/testes não equivalem a aceite visual ou I/O real. Próximo independente: LAB-QA-01B, I/O em diretório isolado; usuário pode preencher a matriz em paralelo. Demo ~28% mantida. Ver docs/projeto/LAB-QA-01-FEEDBACK-E-ACEITES.md.

> **LAB-PVE-06 — 22/11:** [três frentes com chefe único](LAB-PVE-06-FRENTES-COMPARTILHADAS.md) no Terminal, página3, ataques locais e especial global. Contadores por frente e limite global, sem limite local novo. LAB01–06 em código; aceites02–06 pendentes. Próximo recomendado LAB-QA-01/aceites. Demo ~28% mantida.

> **LAB-PVE-05 — 22/11:** [três equipes sequenciais no Terminal](LAB-PVE-05-EQUIPES-SEQUENCIAIS.md), variantes de chefe fixo/faseado, HP contínuo e HUD. Janela4ações totais/equipe é fixture explícita. Aceites02–05 pendentes; próximo06frentes compartilhadas. Demo ~28% mantida.

> **LAB-PVE-04 — 22/11:** [score/sobrevivência e recibo no Terminal](LAB-PVE-04-SCORE-SOBREVIVENCIA.md). Acessos na página2; janela12ações e meta3turnos naturais são parâmetros de laboratório. Aceites visuais02–04 pendentes; próximo05equipes sequenciais. Demo ~28% mantida.

> **LAB-PVE-03 — 22/11:** [ondas e fases no Terminal](LAB-PVE-03-ONDAS-FASES.md), com HUD/contadores e consulta de transições. Nova integração aguardando aceite visual; LAB-PVE-02 também não teve aceite informado ainda. Próximo LAB-PVE-04, score/sobrevivência. Demo ~28% mantida.

> **LAB-PVE-02 — 22/11:** [Ritual local integrado ao Terminal](LAB-PVE-02-RITUAL-TERMINAL.md), com objetivo, HUD, resultado e tentativas isoladas. Código/testes/build; aceite visual da nova rota pendente. Próximo LAB-PVE-03, ondas/fases. Demo ~28% mantida.

> **22/11 — LAB-PVE-01:** snapshot de encontro e contrato de HUD implementados/testados; mapeamento das demais pontes documentado. Sem novas telas ou aceite visual, percentuais mantidos. Próximo LAB-PVE-02. [Entrega](LAB-PVE-01-CONTRATO-HUD.md).

# Progresso geral do projeto

Atualizado em **04/12/2026**, após a integração do Kouryshuu ao laboratório PvE e a confirmação do caminho da prévia local na Unreal 5.8.

**Demo integrada: aproximadamente 48% (faixa orientativa de 45% a 51%).** Soma ponderada de **48,06%**, um avanço de **0,44 ponto percentual** sobre os 47,62% da revisão anterior. A estimativa mantém os mesmos pesos e o mesmo escopo.

O denominador é a primeira demo com Felipe, uma arena, apresentação e teste em celular-alvo. Não mede o jogo comercial, elenco/campanha completos, multiplayer ou lojas. Estimativas de maturidade; não são medição de horas nem promessa de prazo.

A especificação de cenas de História e diálogos 2D entrou no planejamento em 03/12. O piloto de A Bola Perdida está na fila do bloco EXP / CIC. A contribuição desse piloto à demo será revista quando a cena jogável e o fluxo até o pós-batalha estiverem integrados. [Fila técnica](2026-11-29_fila-tecnica-por-blocos_v01.md#exp--cic--cenas-de-história-e-diálogos-2d).

| Área | Progresso | Peso | Evidência / limite |
|---|---:|---:|---|
| Código core | 65% | 20% | Núcleo de combate e PvE testados, com catálogo narrativo, Atlas e caçadas em QA. Conteúdo de produção pendente. |
| Integração Unreal | 78% | 10% | Kouryshuu importado em quatro malhas, com materiais e texturas separados. Prévia Win64 compilada e caminho do projeto recente da Unreal conferido. Pacotes e estabilidade prolongada do Editor a verificar. |
| Front / interface | 53% | 10% | Cliques e rotação dos personagens no Atlas aprovados. A1 conferida na batalha de teste. Toque e áreas seguras em novos pacotes pendentes. |
| Hub / navegação | 62% | 7% | Melhora visual do Hub 3D, do Pub e da Biblioteca aprovada na prévia. Setores em foco e regressão de navegação seguem na fila. Terminal aguardando decisão. |
| Arte 2D | 32% | 5% | Panorama, arte provisória do Terminal e seis capas autorais integrados. Arte final em camadas pendente. |
| Cenários 3D | 42% | 10% | Nove módulos novos em jogo no Hub, Biblioteca e Pub, com materiais conferidos. Acabamento dos demais mapas, outros horários e desempenho ainda pendentes. |
| Personagens / rig / animação | 45% | 12% | Lobo, Filhote, Dálmata e Michel aprovados em campo. Os três aliados usam rigs de teste e A1 provisória. Kouryshuu está em campo com malhas estáticas. Rig, movimentos próprios e kits finais seguem pendentes. |
| VFX / cinematics / vídeo | 15% | 5% | Player, hover e skip aceitos no recorte anterior. Novos pacotes e apresentação final a validar. |
| Áudio / música | 5% | 5% | Sinal provisório de impacto por AUT-13. Áudio autoral, música e teste auditivo pendentes. |
| Conteúdo / tutorial | 27% | 5% | Tutoriais existentes, sete nós fictícios de História, 55 contos catalogados e caçadas de QA. Kouryshuu é o primeiro chefe identificado no laboratório de pontuação. Fases oficiais pendentes. |
| Progressão / save | 37% | 5% | História, capas, item único e recibos do Atlas com formatos de QA. Retomada pela Unreal e economia final pendentes. |
| Mobile / otimização | 15% | 4% | APK anterior validado no Pixel 7 virtual. Nova compilação e aparelho físico exigem reteste. |
| QA integrado | 72% | 1% | Usuário confirmou Atlas, elenco em campo e A1, melhora dos três cenários, Ritual com Felipe, Ritual do Chefe, Laboratório de Equipe e Três Frentes. Carregamento e primeiro ataque contra Kouryshuu conferidos na prévia. Aceite manual da janela completa e do recibo pendente. |
| Documentação | 90% | 1% | Roteiros, catálogo, pendências por rota e política de distribuição reconciliados. |

Avanço ponderado em pontos percentuais. Integração Unreal +0,20, personagens e animação +0,12, conteúdo +0,10 e QA integrado +0,02. O modo reaproveita as regras existentes de pontuação. Progressão e save seguem em 37%, com o recibo no recorte de QA e a economia final pendente. Mobile segue em 15% com base na validação do pacote anterior. [Fila técnica e aceites](2026-11-29_fila-tecnica-por-blocos_v01.md).

## Concluído no recorte atual

- Core de batalha: ponto fixo, funil, controles, Bleed/Poison, Felipe A1/A2/A3, escudos, ondas, score, fases e frentes em código e testes; nem todos têm interface integrada.
- Windows: abertura padrão do projeto, entrada com clique único, seleção/troca de alvos, recargas, placeholders e seletor; usuário aprovou os últimos ajustes no cenário testado.
- Vídeo: início com um clique e skip/hover aprovados; marca de assistido vinculada ao binário, sem apagar saves.
- Hub: Terminal genérico e piloto Felipe via Arena PvP temporária, ambos locais e com sessões/saves isolados. Nenhum PvP online implementado.
- Base Team comum para ambos; limite 200 ações/empate. Kits individuais preservados. Clássico fora desta frente.

## Ainda depende de aceite seu

Persistência real de equipe/progresso/preferências após fechar e reabrir; backup/recuperação; tutorial específico; resoluções/formações e acessibilidade amplas; futuras telas dos modos. Não repetir aceites de clique/vídeo/seletor por rotina. Compilação/teste nativo não substitui essas provas.

## Ainda depende de entregas ou decisões suas

Recursos finais 3D/rig/animações, áudio/voz, ícones/retratos e direitos, roteiro final e kits/encontros novos cujas regras não foram definidas. Pode enviar uma amostra parcial por área; não precisa completar tudo. Arte provisória e dados de laboratório permitem desenvolver os fluxos antes.

## Próximos passos independentes das entregas

1. Mapear os adaptadores dos modos já implementados e o contrato de dados do HUD, sem duplicar combate.
2. Integrar no Terminal um encontro Ritual simples com estados de objetivo e resultado.
3. Mostrar ondas e fases; depois ScoreAttack/Survival e resumo de score.
4. Integrar trocas sequenciais; depois frentes paralelas/chefe compartilhado, que exigem apresentação mais complexa.
5. Melhorar feedback de ações/efeitos/recusas e preparar a matriz de aceite de save/tutorial/resoluções.

Esta lista é planejamento, não execução nesta atualização. A próxima rodada Android exige aparelho físico. Instalações, MCP e controle de tela ficam em frentes próprias. Regras inéditas não serão inventadas para desbloquear conteúdo final.

[Dependências e sua preparação](../../entregas/NECESSIDADES-ATUAIS.md) · [Fila do desenvolvimento](FILA-DESENVOLVIMENTO-INDEPENDENTE.md) · [Famílias e siglas](MAPA-FAMILIAS-E-PRIORIDADES.md) · [Pendências](PENDENCIAS.md).

Histórico de percentuais e estados anteriores permanece no Git e nos relatórios datados. Este painel substitui notas acumuladas que ainda diziam cliques/vídeo reabertos, tutorial inexistente ou AUT por iniciar. Nenhum teste, build ou jogo foi executado nesta revisão documental.

> Recursos22/11 preparados: 17icones transparentes e logo/avatar; fontes preservadas, catálogo e11gruposPilot aprovados. HUD e tutorial narrativo ainda não integrados. Demo~28% mantida; ver VIS-ICONS-PNG-2026-11-22.md.
