# Fila técnica do LOBO por blocos

**Atualizado em 29/11/2026 · v0.28-pre-alpha.** Este quadro consolida a fila vigente. As siglas e IDs dos contratos foram preservados. Compilação, teste em jogo e aceite do usuário são evidências distintas. A estimativa de 34,60% é a última publicada e não foi recalculada nesta revisão.

## Ordem de implementação disponível

1. **AUT-11 / AUD** — controle de volume da abertura local com as mídias atuais.
2. **AUT-13 / VIS / AUD** — acabamento provisório de ator, alvo, ação e impacto sobre os eventos existentes.
3. **SIS / CIC / AUT-09** — Inventário de QA e integração do consumo único do item literário.
4. **LAB-PVE / CIC** — reaproveitar formações nas preparações PvE que já aceitam elenco configurável.
5. **EXP / CIC** — quando priorizado, ligar seleção e conclusão de fases a um recorte de QA usando o catálogo já entregue.

Os aceites abaixo podem ocorrer em paralelo. EXE e APK ficam para a retomada do empacotamento, conforme combinado.

## AUT-10 / AUT-11

- **Entregue.** Contrato de mídia local, player de abertura, retorno ao Hub, variantes e marcador implementados. O Pixel 7 virtual executou a abertura no recorte documentado.
- **Pode avançar.** Adicionar controle de volume do player local. Preparar a integração de legendas quando o roteiro tiver texto e marcações.
- **Validação.** Volume, áudio, pulo, revisão, falha, segundo plano e retomada do marcador por plataforma.
- **Depende de decisão ou material.** Legendas finais, arte lateral e abertura automática. A prévia YouTube da História é um fluxo separado no bloco EXP. [Player local](AUT-11-PLAYER-LOCAL.md).

## AUT-13

- **Entregue.** Fila de eventos consumida pela HUD com feedback provisório de ator, alvo e fases da ação.
- **Pode avançar.** Refinar a legibilidade e sinais provisórios de início, impacto e fim sobre os eventos existentes.
- **Validação.** Ações em área, efeitos, cancelamento, som opcional, outras proporções e Movimento Reduzido.
- **Depende de material.** Rig, animações, VFX e áudio autorais para acabamento. [Eventos visuais](AUT-13-EVENTOS-VISUAIS.md).

## VIS / AUT-16 / LAB-QA

- **Entregue.** Preparação por área no AUT-16. LAB-QA-01, 01B e 01C cobrem feedback, I/O isolado e persistência compartilhada em seus recortes.
- **Pode avançar.** Organizar casos por rota e plataforma, ampliar mensagens de recusa e verificar regressões específicas quando autorizado.
- **Validação.** Clique e toque, janelas estreitas, foco, Movimento Reduzido, reabertura e recuperação de saves. A validação de I/O em execução na Unreal, LQA-14, permanece adiada.
- **Depende de ambiente.** Execução interativa e aparelho físico para os respectivos aceites. [AUT-16](AUT-16-VERIFICACAO-POR-AREA.md) · [LAB-QA-01C](LAB-QA-01C-PERSISTENCIA-COMPARTILHADA.md).

## SIS / ESC / REG / HAB

- **Entregue.** SIS-02 A, B, C1 e C2 cobrem mapa numérico, aritmética, quantidades e fronteiras. ESC/SIS C1–C6 consolidaram regras dos escudos, efeitos e contratos dos modos. O piloto Felipe e seus efeitos estão em código.
- **Pode avançar.** Exibir efeitos e escudos existentes na inspeção e estruturar catálogo e interfaces de inventário de QA. Reutilizar as regras vigentes nas novas telas.
- **Validação.** Legibilidade dos efeitos e escudos na HUD e inspeção, respostas de ação e integração de novos dados conforme cada entrega.
- **Depende de decisão ou material.** Fichas de novos kits, duração e alcance de novos efeitos, limites de chefes e regras de equipamento e economia. [Consolidação ESC/SIS/PvE](ESC-SIS-PVE-CONSOLIDACAO.md).

## COM / TIME / RES

- **Entregue.** Motor de combate, tempo, AP, recargas e resolução causal vigentes.
- **Pode avançar.** Manutenção, adaptadores e observação por eventos quando outro bloco precisar.
- **Validação.** Regredir o comportamento alterado por cada integração.
- **Depende de contrato.** Mecânicas temporais ou de resolução novas. [Mapa de famílias](MAPA-FAMILIAS-E-PRIORIDADES.md).

## PvE / LAB-PVE / WAVE / SEQ / PAR

- **Entregue.** LAB-PVE-01 a 06 em código. Ritual, Ondas, Pontuação, Sobrevivência, Equipes Sequenciais e Três Frentes acessíveis nas rotas de QA.
- **Pode avançar.** Ligar formações às preparações que já aceitam seleção, reaproveitar encontros isolados e melhorar a leitura dos resultados conforme o modo.
- **Validação.** LAB-PVE-02 a 06 por modo, com composição, transição, contadores, resultado e retorno ao Terminal. Tutoriais padrão e clássico têm aceites próprios.
- **Depende de ficha.** Chefes, composições, limiares, recompensas e encontros oficiais. [Fila histórica por laboratório](FILA-DESENVOLVIMENTO-INDEPENDENTE.md).

## CIC / AUT-09

- **Entregue.** Formações com três espaços por elenco de QA na preparação, histórico local do Pub e persistência isolada de História, capas e Atlas.
- **Pode avançar.** Catálogo, consulta e quantidades no Inventário de QA. Primeiro item integrado é o de desbloqueio da capa, preservando consumo único e save compatível.
- **Validação.** Salvar, carregar e aplicar formação. Reabrir histórico e conferir vitória, derrota, abandono e recibos. Conferir recuperação de saves e retomada de capa e correlação.
- **Depende de regra.** Economia, drops, equipamentos, recompensas reais e presets de produção compartilhados. [Formações, Pub e acervo](2026-11-29_formacoes-pub-acervo_v01.md).

## HUB / VIS

- **Entregue.** TerminalCore, bilhetes, seleção de setores, acesso 2D/3D, panorama da Biblioteca, Compêndios, Atlas, Sociograma e rotas de Pub e Games. Panorama e estante da Biblioteca aprovados na prévia.
- **Pode avançar.** Refinar somente estados e rotas já autorizados. Manter âncoras e retornos independentes de posição.
- **Validação.** Entrada, retorno, janela estreita, toque, foco e Movimento Reduzido nos próximos pacotes. Revalidar Biblioteca, Terminal, Games e Lab - Exp em 2D e 3D.
- **Depende de direção ou material.** Arte em camadas para o acabamento do Terminal. Mapa editável e presença 3D do Felipe permanecem adiados.

## EXP

- **Entregue.** Piloto História QA, busca do acervo com filtros, catálogos de fases e vídeos, histórico do Pub e cinco pilotos de Games. Ritmo tem quatro faixas e relógio de áudio em código.
- **Pode avançar.** Ligar seleção e conclusão de fases a um recorte de QA. Associar conteúdo recebido por ID.
- **Validação.** Fluxos História → Atlas, histórico do Pub e busca em Windows e Android. O YouTube segue com teste de reprodução e incorporação pendente. Em Games, verificar toque e os cinco jogos nos próximos pacotes.
- **Depende de conteúdo.** Fases oficiais, personagens-chave, nomes de partes, Volume 5 e caçadas definitivas. A versão musical de Ritmo permanece pausada até faixa, mapa e calibração.

## ART / AUD

- **Entregue.** Materiais e sinais ambientais provisórios do Hub 3D receberam aceite na prévia. Áudio provisório de impacto usa os eventos de combate.
- **Pode avançar.** Volume da abertura, tratamento de sinais provisórios e preparação de recursos para integração posterior.
- **Validação.** Áudio, leitura visual e desempenho por plataforma.
- **Depende de material.** Arte, clips, rig, efeitos e faixas autorizadas. Ritmo musical, mapa editável e Felipe 3D permanecem adiados.

## FUN / ENG

- **Entregue.** Base técnica, preparação de pacote e recortes AUT-12, AUT-14 e AUT-15 documentados.
- **Pode avançar.** Manter os manifestos e a rastreabilidade de código, arte e dados. Reutilizar os adaptadores existentes.
- **Validação.** Compilar a implementação e conferir os arquivos preparados. Empacotamento, execução e aceite seguem evidências próprias.
- **Depende de decisão.** Mudanças de infraestrutura ou de arquitetura fora da Pré-Alfa atual. [Consolidação AUT-12–16](CONSOLIDACAO-AUT-12-16.md).

## AMB / Distribuição

- **Entregue.** Pacotes internos Windows e Android. APK código 4 abriu com Vulkan no Pixel 7 virtual. Os recursos posteriores estão nas prévias.
- **Pode avançar.** Preparar roteiro e manifesto para quando a distribuição for retomada.
- **Validação.** Próximos EXE, APK e aparelho físico. Conferir instalação, rotação, áreas seguras, toque, áudio, save e desempenho.
- **Depende de autorização ou material.** Distribuição externa, loja, serviços, Patreon, PvP online, backend e MCP têm frentes próprias. [Pacote atual](2026-11-28_pre-alfa-34-60_v01.md) · [Android](ANDROID-DEPENDENCIAS.md).

[Pendências por rota](PENDENCIAS.md) · [Recebíveis](../../entregas/NECESSIDADES-ATUAIS.md)