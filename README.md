# LOBO · Contos de Um Lobo na Cidade

<!-- LOBO:resumo -->
> Revisão documental 30/12/2026 · Medição de 21/12/2026 · **Demo estimada em [58,02%](docs/projeto/PROGRESSO-GERAL.md)** · r18 candidata à Alfa.
> [P1](docs/projeto/PRIORIDADE-1.md) com 6/6 ajustes locais entregues e retestes pendentes. [P2](docs/projeto/PRIORIDADE-2.md) com 0/13 concluídas. **P2-10 · Exploração e câmeras (Em curso)**.
<!-- /LOBO:resumo -->

Consulte a [fila técnica](docs/projeto/2026-11-29_fila-tecnica-por-blocos_v01.md) e a [Central](scripts/README.md) antes de repetir verificações. A prévia do editor contém alterações posteriores aos pacotes.

[Estado oficial do LOBO](docs/projeto/ESTADO.md) · [Pendências e aceites](docs/projeto/PENDENCIAS.md) · [Progresso da demo](docs/projeto/PROGRESSO-GERAL.md)

A Rota Dourada de A Bola Perdida está aprovada nas fases 1-1 e 1-2. A candidata à Alfa aguarda a validação física final do usuário.

## Histórico de desenvolvimento

> **29/11/2026 — progresso da Pré-Alfa.** A demo integrada foi reestimada em **38,25%** após os avanços nos cenários 3D, na edição pela Unreal e na navegação. Os pacotes Windows e Android ainda são da rodada anterior.

> **28/11/2026 — revisão da Pré-Alfa.** A demo integrada foi reestimada em **34,60%**. O Terminal compartilhado, a História, a Biblioteca, as capas e o Quadro Negro estão integrados no recorte de QA. Retestes de jogo e conteúdo definitivo seguem em aberto.

> **28/11/2026 — Terminal.** Catálogo compartilhado, piloto 2D de QA e câmera 3D por setor com atalho 2D disponíveis no RpgEngineProbe. Consulte a [fila vigente](docs/projeto/FILA-DESENVOLVIMENTO-INDEPENDENTE.md) e os [retestes pendentes](docs/projeto/PENDENCIAS.md).

> **27/11/2026 — Planejamento.** A especificação consolidada foi reconciliada com a Pré-Alfa em um [parecer de arquitetura e UX](docs/projeto/2026-11-27_parecer-arquitetura-lobo_v01.md).

> **Teste da Pré-Alfa.** Use a [lista de pendências por rota](docs/projeto/PENDENCIAS.md) para retestar Terminal, História, Biblioteca, Pub, apresentação de combate e retomada dos saves. A [central de entregas](entregas/NECESSIDADES-ATUAIS.md) reúne os materiais de acabamento.

> **Versão oficial atual: v0.28-pre-alpha.** Compilação para desenvolvimento interno, com save técnico local. [Política de versionamento, acesso e saves](docs/projeto/POLITICA-VERSIONAMENTO.md).

> **Integração23/11:** recursos ligados à HUD; tutorial padrão no Terminal; busca clássica no Lab - Exp; conclusão local própria, PRAÇA/letreiros corrigidos. Código/testes/build e stage92 aprovados; aceites gráficos/I-O real/mobile separados. Demo~28% mantida. Fonte: docs/projeto/INTEGRACAO-VIS-TUTORIAIS-2026-11-23.md. Próximo: aceite da versão integrada, sem depender da arte futura do Terminal.

> **LAB-QA-01C — 22/11:** persistência compartilhada entre HUD Unreal e QA; 16/16 testes isolados, compilação e stage69 aprovados. Formatos/políticas preservados; saves normais intocados. Aceites LQA-09/10 e runtime Unreal isolado de LQA-14 continuam separados. Demo ~28% mantida. Fonte: docs/projeto/LAB-QA-01C-PERSISTENCIA-COMPARTILHADA.md. Próxima frente independente proposta: revisar contratos de áudio/animação sobre eventos existentes, sem repetir AUT-13.

> **LAB-QA-01B — 22/11:** testes de disco em pasta nova de QA, com codecs reais e backend Windows próprio; saves normais intocados. Não equivale a executar IFileManager/interface Unreal. LQA-14 de integração continua adiado. Próximo independente LAB-QA-01C: contrato compartilhado de persistência; aceites visuais em paralelo. Demo ~28% mantida. Detalhes: docs/projeto/LAB-QA-01B-IO-ISOLADO.md.

> **LAB-QA-01 — 22/11:** feedback de ações e recusas integrado; detalhes consultáveis e matriz de 16 aceites preparada. Código/testes não equivalem a aceite visual ou I/O real. Próximo independente: LAB-QA-01B, I/O em diretório isolado; usuário pode preencher a matriz em paralelo. Demo ~28% mantida. Ver docs/projeto/LAB-QA-01-FEEDBACK-E-ACEITES.md.

> **Estado vigente · 10/12/2026.** A demo integrada está em **55,72%**. O percurso funcional da Rota Dourada foi aprovado no celular com o APK r13. O próximo aceite é no Editor de Fases. O modelo do aparelho fica a confirmar para o registro formal da Alfa. [Progresso](docs/projeto/PROGRESSO-GERAL.md) · [Validações da r12](docs/projeto/VALIDACAO-PRE-ALFA-R12-2026-12-10.md) · [Autoria na Unreal](docs/projeto/EDITOR-FASES-UNREAL.md)
# RPG Urbano — Mundus Lupis Disco / codinome LOBO

Protótipo original de RPG urbano e musical. Núcleo C++20 independente, apresentação atual na Unreal Engine 5.8.4 e laboratório textual preservado. Demo recortada: Felipe, uma arena e inimigos provisórios; não é o escopo comercial completo.

**[Progresso por área da demo](docs/projeto/PROGRESSO-GERAL.md)** · [Estado](docs/projeto/ESTADO.md) · [Próximas tarefas](docs/projeto/TAREFAS.md) · [Entregas](entregas/README.md)

## Abrir na Unreal sem comandos

1. Abra [RpgEngineProbe.uproject](experiments/unreal/RpgEngineProbe/RpgEngineProbe.uproject), pelo Explorador ou pelo navegador de projetos da Unreal.
2. Alternativa nesta máquina: **Abrir-Editor.cmd**, na raiz. Chama a Unreal diretamente, sem PowerShell, priorizando inglês no editor.
3. O mapa próprio `PrototypeHub` abre para edição. Clique **Play** para mostrar o hub; Batalha leva à arena. Pare Play para voltar a editar.

Compilação, mapa salvo, reabertura normal pelo `.uproject` e Play foram observados em21/11. [Guia completo, evidências e limitações](docs/projeto/UNREAL-PROJETO-ESTAVEL.md). A associação normal usa o idioma preferido atual do editor; localização do jogo é independente.

O projeto fixo está em `experiments/unreal/RpgEngineProbe`, apesar do nome histórico experiments. Edite esse projeto; `build/p` contém snapshots antigos preservados. Source, Config e o mapa próprio são versionados; caches, binários e preferências locais não. Imagens/vídeos não acompanham o Git. Em outro checkout, recursos locais precisam ser fornecidos e o C++ compilado; `scripts/preparar-editor-estavel.ps1` prepara somente recursos ausentes, conferindo hashes e preservando arquivos diferentes.

**version_pre_alfa_0.0.0.48.06-previa-windows.cmd** abre a prévia do projeto estável atual. **version_pre_alfa_0.0.0.48.06-previa-windows-retrato.cmd** abre sua apresentação retrato no Windows; não é um APK. Mudanças C++ precisam de compilação; salvar um mapa não recompila código.

## Organização

| Caminho | Responsabilidade |
|---|---|
| include/rpg / src | Interfaces e implementações canônicas do núcleo |
| app / tests | Executáveis e testes próprios |
| experiments/unreal/RpgEngineProbe | Projeto Unreal estável, apresentação e mapa |
| data | Catálogos e configurações de dados versionados |
| assets / entregas | Recursos locais e materiais recebidos; mídias fora do Git |
| scripts / tools | Automação e verificações próprias |
| docs/projeto | Estado, decisões, tarefas e estimativas |
| docs/batalhas / docs/relatorios | Contratos, aceites e resultados consolidados |
| build | Compilados, snapshots e logs locais ignorados |

O módulo Unreal compila fontes canônicas por unidades de ligação; o núcleo não depende da engine. A apresentação ainda usa Canvas/C++; não é um conjunto completo de Widgets/Blueprints editáveis visualmente. Não migrar para UMG sem avaliar um bloco concreto.

## Testes e laboratório textual

Em ambiente PowerShell que permita scripts: `scripts/testar-combate.ps1`. Não instala ferramentas nem altera a política do Windows. Jogar.cmd e Jogar-Classico.cmd usam o compilado local; seleção/save e recompensa continuam com os contratos do laboratório, não economia comercial.

Histórico:213 testes gerais e suítes incrementais aprovados; ponte anterior11 checkpoints em2 processos. Nesta entrega,11 checkpoints passaram no novo projeto estável, saída0. Não somar esses números nem afirmar que213 rodaram dentro da engine. [Painel de blocos](docs/batalhas/PAINEL-BLOCOS.md).

## Estado e próximo trabalho

Base Team compartilhada no Terminal e piloto Felipe; personagens e saves individuais. Core SIS/REG/HAB e ESC/SIS/PvE entregues em seus escopos; menus/HUD dos modos avançados ainda por integrar. [Fila atual](docs/projeto/FILA-DESENVOLVIMENTO-INDEPENDENTE.md). Save/reabertura, tutorial, resoluções e futuras telas aguardam aceites próprios. O próximo marco Android é o teste em aparelho físico. MCP e clássico ampliado seguem em frentes próprias.

## Colaboração e direitos

[Contribuição](CONTRIBUTING.md) · [Segurança](SECURITY.md) · [Índice](docs/README.md) · [Histórico](CHANGELOG.md).

Commits locais autorizados; push fica com o usuário. Preservar mudanças dele, não acessar instalações de jogos, contas ou conteúdo protegido. Sem licença pública escolhida; recursos de terceiros requerem direitos próprios. Logo atual continua provisória até licença/substituição. O controle de tela foi encerrado a pedido do usuário.
