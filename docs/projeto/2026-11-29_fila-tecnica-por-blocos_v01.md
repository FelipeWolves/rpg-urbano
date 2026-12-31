# Fila técnica do LOBO por blocos

<!-- LOBO:resumo -->
> Revisão documental 31/12/2026 · Medição de 21/12/2026 · **Demo estimada em [58,02%](PROGRESSO-GERAL.md)** · r18 candidata à Alfa.
> [P1](PRIORIDADE-1.md) com 6/6 ajustes locais entregues e retestes pendentes. [P2](PRIORIDADE-2.md) com 0/13 concluídas. **P2-10 · Exploração e câmeras (Em curso)**.
<!-- /LOBO:resumo -->

## Sequência vigente

A [fila da P2](PRIORIDADE-2.md#fila-de-execução) define ordem, dependências e aceite. O [mapa de famílias](MAPA-FAMILIAS-E-PRIORIDADES.md) separa manutenção de implementação. Os [resultados da P1](PRIORIDADE-1.md#fechamento-da-implementação) não encerram testes de pacote.

- **VIS / ESC / HAB / ENG / SIS / CIC** — validar P2-01 a 03 e concluir a conferência da P2-04. [Roteiro por assunto e ambiente](VALIDACOES-P1-P2.md#consulta-por-tópico).
- **PvE / LAB-PVE / WAVE / SEQ / PAR / ART** — avançar do ataque do chefe aos resultados e frentes. Reusar os laboratórios aceitos.
- **HUB / VIS / ENG / AMB** — manter o Terminal ilustrado. Calibração de vento por clima e horário reservada à etapa de acabamento.
- **EXP / CIC / FUN / AUD** — conteúdo por cena, autoria e mixagem condicionados aos respectivos insumos.
- **REG-IA** — conferir as duas entradas do Hub antes de novo pacote. Resultado experimental por versão e distribuição continuam separados.

## Notas por rodada

> **15/12 · [REG-IA-09T](../regulatorio/ORIGENS-ATLAS.md).** 17 vínculos técnicos conferidos e sete bases Blender preparadas. Ensaio interno registrado. Exigir acabamento humano documentado e revisão dos direitos de cada versão antes da distribuição.

> **15/12 · [REG-IA-10](../regulatorio/DISTRIBUICAO.md).** Revisão por loja concluída. Distribuição bloqueada. Antes de enviar a terceiros, excluir experimentais, verificar direitos e registrar aprovação do pacote e do canal.

> **15/12 · [REG-IA-09](../regulatorio/ENTRADAS.md).** Controle de ensaio por versão integrado ao gerador interno. Manter registro de entrada e resultado. Conferir manualmente cada pacote e seus direitos antes de qualquer distribuição.

> **15/12 · [REG-IA-08](../regulatorio/VISUAL.md).** Central Visual disponível. Listagens da r18 verificadas separadamente. REG-IA-09 permanece planejada.

> **15/12 · [REG-IA-07](../regulatorio/MIDIA.md).** Central Midia disponível. Próxima frente prevista REG-IA-08, logo, fundos, fontes e avisos.

> **15/12 · [REG-IA-06](../regulatorio/AUTORIA.md).** Controle de 20 BLEND, 38 FBX e 14 GLB implementado. Revisão humana pendente. Próxima frente planejada REG-IA-07, áudio e vídeo.


**15/12 · [REG-IA-04](../regulatorio/PREVENCAO.md).** Triagem e testes isolados disponíveis. Manter revisão de entradas e controles da ferramenta. REG-IA-06 após aceite.

**15/12 · [REG-IA-05](../regulatorio/RECUPERACAO.md).** Recuperação local conferida. Manter a revisão de origem das 14 fichas do REG-IA-03 e as diferenças da próxima candidata no REG-IA-02D.

**15/12 · [REG-IA-02C](../regulatorio/LICENCAS.md#reg-ia-02c).** 14 documentos locais referenciados. Validar empacotamento na próxima candidata.

**15/12 · [REG-IA-02B](../regulatorio/LICENCAS.md#reg-ia-02b).** Inspeção Android concluída. Avaliar IAP, serviços de jogos e backup antes da distribuição.

**15/12 · [REG-IA-02A](../regulatorio/LICENCAS.md#reg-ia-02a).** Investigação Windows registrada. A decisão comercial sobre o CEF aguarda comprovação.

**15/12 · REG-IA-02 · Ordem de execução.** Antes do REG-IA-03, revisar libwebsockets e CEF/FFmpeg (02A), SDKs e permissões Android (02B), consolidar avisos e entregar a [tela de licenças e créditos](TAREFAS.md) (02C), depois automatizar a detecção de mudanças nas dependências (02D). O uso do APK de teste segue sem login obrigatório.

**15/12 · [REG-IA · Governança](../regulatorio/LICENCAS.md).** REG-IA-01 aceito. REG-IA-02 com levantamento executado e revisão comercial pendente. REG permanece reservado ao combate.

[Estado oficial do LOBO](ESTADO.md) · [Pendências e aceites](PENDENCIAS.md). A r18 aguarda a decisão física final. Os pedidos de reteste das rodadas anteriores são históricos quando já houver aceite posterior.

**13/12 · ART / VIS / AUT-13 · Reteste do Atlas.** Aceite restrito à vista frontal inicial de todo o elenco. Investigar o tecido esticado na corrida do Gib v02, os blocos de textura no Igor Mestiço v02 e no Jovem Lobo e as interpenetrações entre mãos e roupa do Jackky Smart. Ampliar a automação para detectar esses defeitos em capturas e na malha deformada. Após as correções, retirar do Atlas os dois pilotos do Lobo, com textura e sem textura. Consulte os [critérios de investigação e validação](PENDENCIAS.md#reteste-do-atlas--aceite-e-investigação-em-13122026).

**13/12 · ART / VIS / AUT-13 · Personagens.** Jackky Smart integrado no Atlas com novo avatar, dois gestos, correção dos pesos do casaco e um nível de detalhe leve. Gib v02 e Igor Mestiço receberam materiais com textura vinculada. As variantes do elenco estão disponíveis no Atlas, e os movimentos compartilháveis têm pasta própria. Próximo aceite nos dois Androids: textura, toque, giro e troca de detalhe. Movimentos próprios de combate seguem na fila. Consulte a [revisão das fontes](PENDENCIAS.md#personagens--revisão-das-fontes-em-13122026).

**13/12 · r18 no Galaxy S23 Ultra.** Abertura, save, equipamento, bola, navegação, clima/escoamento, A1 e deslize dos livros confirmados. Pendências por rota: vento e passagem das nuvens no S23 Ultra, flashes no gesto rápido, vitrine e áudio do Kouryshuu, giro e visibilidade no Atlas. A entrada jogável pelo Lab-Exp, pendente na r18, foi implementada na P1. Resta conferir o pacote e obter o aceite físico. A vitrine oficial deve ser publicável para todos os aparelhos e para produção. Consulte o [retorno do S23 Ultra](PENDENCIAS.md#retorno-da-r18-no-galaxy-s23-ultra).

**13/12 · HUB / VIS / AMB · Candidata r18 entregue.** O Panorama Android volta a pedir paisagem e o foco, retrato. Em Opções, o seletor Horário do Hub agora oferece noite clara, noite com chuva e noite com tempestade numa sequência direta. A versão também inclui a A1 do Felipe já aprovada na prévia Windows. No Pixel 7 virtual, o usuário aprovou a rotação do Panorama e as opções de horário da r18 e relatou ter testado a A1. O engasgo entre alas continua em investigação.

**13/12 · HUB / VIS / AMB · Android virtual r17.** Roteiro aceito no Pixel 7 virtual. Revisar rotação do Panorama 3D para paisagem e retorno ao retrato ao focar, incluir noite clara, chuva e tempestade nos testes e investigar o engasgo breve entre alas. [Detalhes do aceite e reteste](../../entregas/07-cenarios3d-personagens-animacoes/Cenarios/2026-12-11_diretriz-acabamento-hub-3d.md#aceite-no-pixel-7-virtual--android-código-17).

**13/12 · HUB / VIS / ART.** Acabamento da praça, Jovem Lobo em repouso, monotrilho e marcadores aceitos na candidata com Android código 17. O EXE abriu o Hub e a instalação no Android virtual foi confirmada. A confirmação por aparelho e as medições de fluidez continuam em AMB. No bloco seguinte, a mistura da A1 do Felipe foi integrada e conferida na prévia em retrato e paisagem. A avaliação visual da passada e do contato das patas continua aberta. [Diretriz do Hub](../../entregas/07-cenarios3d-personagens-animacoes/Cenarios/2026-12-11_diretriz-acabamento-hub-3d.md)

**11/12 · Candidata r15.** Chuva global e escoamento nas três alas concluídos no pacote. Em validação: os pontos de drenagem, o vento e o desempenho no Pixel 7 virtual e no S23 Ultra. Consulte o [registro da r15](VALIDACAO-ALFA-R15-2026-12-11.md).

**11/12 · Candidata r14.** Chuva local, vento, copas e folhas integrados à praça. EXE e APK foram gerados na mesma revisão. Próximo aceite de AMB e HUB: conferir os perfis de GPU e a fluidez no Pixel 7 virtual e no S23 Ultra. Consulte o [registro da r14](VALIDACAO-ALFA-R14-2026-12-11.md).

**Prioridade após a r13.** A [Rota Dourada de A Bola Perdida](ROTA-DOURADA-BOLA-PERDIDA.md) fechou o recorte 1-1/1-2 no celular, com persistência, recompensa única, selo equipado e bônus após reabrir. O próximo aceite é criar, salvar, reabrir e testar uma fase na Unreal. A legibilidade em tela pequena segue adiada.

**Medição de 10/12/2026.** [Estimativa ponderada da demo: 55,72%](PROGRESSO-GERAL.md). Os contratos e IDs existentes seguem abaixo. A [direção da primeira sessão](DIRECAO-PRIMEIRA-SESSAO.md) governa a ordem de execução. Aceites históricos correspondem aos cortes indicados.

## Recorte anterior da implementação

| Bloco | Integrado na prévia Windows | Próxima implementação | Validação ou dependência |
|---|---|---|---|
| AUT-10 / AUT-11 / AUD | Sonhando em duas orientações. Chegada ao hub na r12 no EXE e no Android virtual | Revisar transições, volumes e emendas | Som, pulo e retorno no S23 Ultra. |
| HUB / VIS | Hub 3D de entrada em retrato, grade retirada dos dois hubs e Terminal 2D nas duas rotas | [Seis frentes](../../entregas/07-cenarios3d-personagens-animacoes/Cenarios/2026-12-13_evolucao-visual-hub-3d.md) em ordem, com evidências em retrato e horizontal. HUB-MOB-01 para aproximação por toque. HUB-PC-01 a 03 para locomoção, vistas e minimapa. HUB-MOB-02 e 03 futuros. Manter o Terminal ilustrado. | Aguardar autorização para gerar pacotes ou instalar no virtual. Aceite físico pelo usuário no S23 Ultra. Terminal 3D adiado. |
| EXP / CIC | 1-1 e 1-2 concluídas no celular pela rota de História | Desenvolver as próximas cenas do Volume 1 | Cenas 03–10 e recompensas autorais. |
| SIS / ESC / CIC / AUT-09 | Persistência, selo equipado, 31 PV e item único aprovados na r13 | Evoluir apresentação do inventário e da progressão em recorte próprio | Economia definitiva e recompensas dos próximos encontros. |
| VIS / AUT-13 / ART | Alvo e habilidade em duas interações no padrão. Atlas responsivo com troca de personagem. | Acabamento do Felipe por partes e uma A1 completa com pose, contato e retorno | A1 direta em retrato e paisagem verificada. Validar corpo inteiro e close, movimentos e orientação do elenco. |
| LAB-PVE / ART / AUD | Vitrine e laboratório do Kouryshuu no recorte anterior | Rig de cabeça, asas e cauda, preparação e impacto do primeiro ataque | Confirmar 12 ações, resultado e recibo na rota atual. |
| AMB / LAB-QA | EXE r12 e APK r13. Rota funcional, som e desempenho percebido aprovados no celular | Concluir a validação física final da r18 no S23 Ultra | Legibilidade adiada. [Aceite da r13](ROTA-DOURADA-BOLA-PERDIDA.md). |
| FUN / ENG | Editor de Fases e Personagens e Chefes em Tools → LOBO. Abertura das abas aprovada | Validar edição completa e persistência dos ajustes | Publicação por capítulo, catálogo ampliado e seleção de equipe. |

## Contratos por bloco e histórico
## HUB / VIS — Fundo panorâmico do Terminal (adiado)

Usar o fundo urbano noturno da tela 2D de bilhetes como base do Terminal em vista panorâmica. Estender a composição pelas laterais com arquitetura, pontes, trilhos e iluminação coerentes com a arte atual. Preservar as proporções da área central e manter letreiros, bilhetes e navegação como elementos interativos. Retomar quando solicitado.

## HUB / VIS — Interior do Pub 3D

- **Prévia.** Pub em tijolo e madeira com quadro, balcão e palco. A entrada pelo Hub 3D abre o salão no desktop. O cabeçalho alterna o salão e o panorama 2D.
- **Aceite.** Conferir os três acessos na visão geral e individualmente no foco, transições e retorno ao Hub, além do retorno do Quadro Negro e das telas provisórias de Bar e Performance.

## HUB / VIS — Acabamento da praça 3D

- **Prévia.** O Hub principal recebeu pavimento em placas, água na fonte, árvores floridas, postes, detalhes no vidro e na marquise do Terminal, escadaria e estandartes da Biblioteca e toldo listrado no Pub, guiados pela arte do panorama.
- **Aceite.** Conferir a leitura dos destinos durante o dia, à noite e nos recortes focados. Os detalhes são montados ao jogar, inclusive quando a prévia parte do EditableHub.

## HUB / VIS — Interior da Biblioteca 3D

- **Prévia.** Salão de leitura provisório com estantes, pilares, claraboia e porta de Compêndios. Entrar pelo Hub 3D no desktop abre o salão. Na Biblioteca desktop, o botão do cabeçalho alterna 2D e 3D. Mobile conserva o panorama.
- **Aceite.** Salão 3D aprovado pelo usuário. Acabamento rústico acrescentado com arcos e alvenaria, carvalho escuro, ferragens de latão e peças de leitura. Conferir o acabamento no panorama e nos três recortes focados.

## HUB / VIS — Horário e clima no panorama

- **Prévia local.** Relógio do dispositivo alterna amanhecer (05h–07h), dia (07h–17h), entardecer (17h–19h) e noite (19h–05h). O entardecer usa a arte de amanhecer com tonalidade mais quente.
- **Teste em jogo.** No Hub, abra Opções para percorrer os horários e simular céu limpo, chuva ou tempestade. À noite, chuva e tempestade compartilham a arte chuvosa. Confirme o alinhamento dos acessos nos três recortes focados e no panorama. Os controles valem pela sessão atual.
- **Hub 3D.** Compartilha o relógio e os controles de teste do panorama. Luz, cor e chuva mudam em jogo. Movimento Reduzido aplica as trocas de imediato e mantém a chuva estática. Conferir no Hub editável e na prévia 3D, nos enquadramentos focado e panorâmico.
- **Próximo corte.** Seleção de cidade e consulta de clima real, com fallback para o relógio e sem uso de GPS.

## HUB / VIS — Edição na Unreal

- **Disponível.** Abrir-Editor.cmd abre EditableHub. Cenário 3D, luzes e sete pontos de navegação podem ser movidos no Editor. BattleArena abre separadamente no Navegador de Conteúdo. Compilação e abertura sem janela passaram.
- **Primeiro corte em UMG.** A barra inferior usa Content/UI/WBP_HubNavigation. No Designer, editar rótulos, aparência, ordem e espaçamento dos cinco botões. Os nomes internos Nav_Left, Nav_Center, Nav_Right, Nav_View e Nav_Options ligam os botões ao Hub. O asset foi salvo e reaberto em uma segunda execução da Unreal. Verificar clique e toque em jogo.
- **Próximos cortes de edição.** Migrar a faixa de destinos e os menus 2D para UMG, seguidos da HUD e das telas internas por rota. Preservar as ligações com o núcleo de combate, catálogos, saves e regras de validação. Conferir o modo Jogar no Editor e a edição seguida de reabertura.
- **Roteiro atual.** [Como abrir e editar](../../entregas/07-cenarios3d-personagens-animacoes/README.md#projeto-jogável-no-editor).

## VIS / ART / AUT-13 — Artes de combate recebidas em 30/11

1. **Fundo genérico.** Usar primeiro as variantes desktop (1678 × 937) e mobile (937 × 1679) como fundo das arenas de teste Padrão e Clássica na prévia. Conferir enquadramento, contraste e áreas livres da HUD.
2. **A Bola Perdida.** Quatro fundos em pares desktop (2752 × 1536) e mobile (1536 × 2752), identificados como campo 1–3 e campo 2–6. Na prévia, o tutorial Padrão usa o primeiro par na onda Centelha e o segundo em Rajada e Trovão. A associação ao catálogo definitivo de fases continua pendente.
3. **Retratos.** Filhote, Igor/Dálmata e Michel/Tigre Branco, todos em 1254 × 1254. Visíveis no Atlas Geral e associados aos IDs correspondentes para aparecer no painel do turno quando fizerem parte do elenco ativo.

[Fundos](../../entregas/07-cenarios3d-personagens-animacoes/README.md#artes-de-batalha-recebidas) · [Retratos](../../entregas/05-hub-identidade-e-arte2d/README.md#retratos-recebidos).

## VIS / AUT-13 / AUT-16 / LAB-QA — Campo de batalha e HUD

**Base disponível.** A prévia já tem arena Padrão em profundidade, câmera lateral Clássica, marcadores provisórios, leitura de HP/escudo e efeitos, controles de habilidades e indicadores locais de chefe e turnos. Usar esses fluxos como base da adaptação.

1. **VIS / ART — Arena e âncoras.** Mapa editável BattleArena salvo e carregado na Unreal. Inclui piso, iluminação, estrado de chefe e 11 pontos editáveis. No Padrão, o mapa usa os pontos para posicionar as esferas provisórias. A apresentação consulta os sockets da malha, quando disponíveis, com posições calculadas a partir do volume do marcador como apoio. Falta conferir o enquadramento em jogo e validar a troca por malha e animação com a arte final.
2. **VIS / AUT-16 — Câmera híbrida.** Adaptar a câmera Padrão para 9:16 e 16:9, com chefe no terço superior, aliados na base, área segura e espaço para o rodapé. Preservar o enquadramento e os comandos do Clássico lateral. Verificar cinco combatentes por lado, janelas estreitas, toque e Movimento Reduzido.
3. **AUT-13 / VIS — HUD.** No topo, ligar HP percentual, limiares de fase, passivas inspecionáveis, ciclos, ondas e controles disponíveis. No campo, ligar o anel do turno aos pés, impactos ao torso e placas ao topo da cabeça, com nível, elemento, HP, escudo distinto e contadores de status. No rodapé Padrão, exibir retrato, nome, nível, A1/A2/A3 com passiva, recarga ou bloqueio, e iniciativa prevista por AP. Reusar o estado e os eventos C++20 para que a apresentação preserve AP, resultado e relógio de combate.
4. **LAB-QA / AUT-16 — Aceite.** Cobrir encontro de equipe, ondas e chefe em 9:16 e 16:9. Conferir sobreposição entre HUD e alvos, transições de turno e fase, pausa e velocidade, inspeção de passivas, escudo, estados e retorno. Verificar equivalência do resultado com Movimento Reduzido e regressão do Clássico.

**Primeiro corte da HUD na prévia.** O modo Padrão tem painel de chefe com HP percentual, escudo em faixa separada no painel e no campo, rodapé de AP atual e cartões de habilidade ajustados para telas estreitas. A fila de AP mostra valores atuais em ordem decrescente. Ainda faltam previsão de turnos, limiares e inspeção de passivas do chefe, nível e elemento, e validação da leitura em jogo.

A montagem provisória pode começar com os recursos atuais. O mapa editável está integrado. Malhas, rigs e clipes finais seguem em acabamento. [Especificação recebida](../../entregas/07-cenarios3d-personagens-animacoes/recebidos/2026-11-29_especificacao-campo-de-batalha-e-hud_v01.md).

## VIS / AUT-13 — Fatia 3D

- **Pode avançar.** Preparar o roteiro de importação e aceite de uma arena pequena e um personagem. Cobrir câmera Padrão e Clássica, contato dos pés, materiais escaláveis e eventos de início, impacto e fim da animação. Verificar que velocidade visual e pulo preservam o resultado e o relógio de combate.
- **Adiado.** Produção e integração do Terraço da Vigília e de Felipe/Umbra. Para retomar, conferir formato editável, vistas em pose neutra, malha com esqueleto, materiais, clipes e direitos de uso. O mapa editável do Hub segue como frente própria. [Entrega 3D](../../entregas/07-cenarios3d-personagens-animacoes/README.md).

## AUT-10 / AUT-11

- **Entregue.** Contrato de mídia local, player de abertura, volume local persistente de 0 a 100%, retorno ao Hub, variantes e marcador implementados. O Pixel 7 virtual executou a abertura no recorte documentado.
- **Pode avançar.** Preparar a integração de legendas quando o roteiro tiver texto e marcações.
- **Validação.** Volume, áudio, pulo, revisão, falha, segundo plano e retomada do marcador por plataforma.
- **Depende de decisão ou material.** Legendas finais, arte lateral e abertura automática. A prévia YouTube da História é um fluxo separado no bloco EXP. [Player local](AUT-11-PLAYER-LOCAL.md).

## AUT-13

- **Entregue.** Fila de eventos consumida pela HUD com ator, tipo de ação, fases e destaque dos alvos atingidos. A HUD mostra o nome de um alvo ou a quantidade quando houver vários.
- **Corrida do elenco.** Clipes do Gib v02, Michel e Igor ligados à prévia de batalha. Clipe do Felipe disponível no Editor. Conferir a passada e o giro na arena e preparar a transição do Felipe para a Garra.
- **Pode avançar.** Refinar sinais provisórios adicionais conforme a leitura da HUD em jogo.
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
- **Aceite em jogo.** Ritual com Felipe, Ritual do Chefe, Laboratório de Equipe e Três Frentes aprovados pelo usuário no recorte testado. As três frentes foram testadas com sucesso.
- **Pode avançar.** Reaproveitar encontros isolados e melhorar a leitura dos resultados. A preparação do Ritual é o primeiro acesso a formações. As demais composições de laboratório conservam os contratos atuais.
- **Validação.** LAB-PVE-02 a 06 por modo, com composição, transição, contadores, resultado e retorno ao Terminal. Tutoriais padrão e clássico têm aceites próprios.
- **Depende de ficha.** Chefes, composições, limiares, recompensas e encontros oficiais. [Fila histórica por laboratório](FILA-DESENVOLVIMENTO-INDEPENDENTE.md).

## Editor de Fases na Unreal

- **Status.** Aba Editor de Fases disponível em Tools → LOBO, junto de Personagens e Chefes. O teste abriu ambas, carregou a arena base e a classe da vitrine. Publicação por capítulo, seleção de equipe e catálogo ampliado seguem pendentes. [Guia](EDITOR-FASES-UNREAL.md)
- **Primeira versão.** Criar cópia da arena, editar as ondas e os dois Ecos iniciais, validar, salvar o mapa e jogar a prévia com Felipe. As posições continuam editáveis pelos pontos de ancoragem do mapa.
- **Teste e publicação no jogo.** Carregar a fase na prévia da Unreal com progresso de teste isolado. Dar a opção de vincular a fase validada a um capítulo.
- **Critério de aceite.** Criar uma fase a partir do exemplo, editar e salvar, reabrir a fase, concluir o combate de teste e abrir a fase pelo capítulo vinculado, sem editar código.
- **Extensões futuras.** Objetivos especiais, chefes e recompensas.

## CIC / AUT-09

- **Entregue.** Formações com três espaços por elenco de QA na preparação, histórico local do Pub e persistência isolada de História, capas e Atlas.
- **Pode avançar.** Inventário de QA consulta o item de desbloqueio da capa no save literário. O consumo único segue no fluxo da capa. Ampliação do catálogo aguarda novos itens definidos.
- **Validação.** Salvar, carregar e aplicar formação. Reabrir histórico e conferir vitória, derrota, abandono e recibos. Conferir recuperação de saves e retomada de capa e correlação.
- **Depende de regra.** Economia, drops, equipamentos, recompensas reais e presets de produção compartilhados. [Formações, Pub e acervo](2026-11-29_formacoes-pub-acervo_v01.md).

## HUB / VIS

- **Entregue.** TerminalCore, bilhetes, seleção de setores, acesso 2D/3D, panorama da Biblioteca, Compêndios, Atlas, Sociograma e rotas de Pub e Games. Panorama e estante da Biblioteca aprovados na prévia.
- **Pode avançar.** Refinar somente estados e rotas já autorizados. Manter âncoras e retornos independentes de posição.
- **Validação.** Entrada, retorno, janela estreita, toque, foco e Movimento Reduzido nos próximos pacotes. Revalidar Biblioteca, Terminal, Games e Lab - Exp em 2D e 3D.
- **Depende de direção ou material.** Arte em camadas para o acabamento do Terminal. EditableHub e Felipe 3D estão integrados.

## EXP / CIC — Cenas de História e diálogos 2D

**Estado** — Especificação recebida para análise em 03/12/2026. O piloto História QA, a estante e o catálogo de vídeos são pontos de partida. [Especificação recebida](../../entregas/10-universo-conteudo-textos/recebidos/2026-12-02_especificacao-cenas-historia-dialogo-2d_v01.md).

1. **Mapeamento** — Levantar onde a seleção da História na Biblioteca e no Terminal abre a sessão PvE, onde são resolvidos os modos de apresentação e as margens seguras, e como o resultado volta à História e ao save. Conferir a relação com o tutorial existente e com as prévias de vídeo.
2. **Contrato narrativo** — Definir carregamento por `scene_id`, versão e validação de dados, slots esquerdo/centro/direito, expressões, referências opcionais e ações de saída. Resolver formato de autoria (JSON ou DataTable), prioridade dos fundos por proporção e comportamento para dados ou recursos ausentes. Mapear IDs de encontro, arena e formação ao catálogo existente e definir a política de pulo e retomada.
3. **Apresentação** — Prototipar controlador e widget separados em quatro camadas (fundo, retratos, diálogo e transição), com referências assíncronas. Aplicar 16:9 e 9:16, áreas seguras, contraste, Movimento Reduzido, revelação de texto, avanço, reprodução automática, histórico e pulo.
4. **Integração piloto** — Usar A Bola Perdida com Felipe e O Filhote como recorte de QA. Ligar entrada, cena, batalha e pós-batalha pelas rotas existentes. Preservar o tutorial já acessível e o progresso local.
5. **Aceites pendentes** — Exercitar clique e toque, áreas seguras, Movimento Reduzido, as duas proporções e transições de saída. Conferir que avanço e pulo disparam a saída uma única vez e que falhas de recursos mantêm uma rota de retorno. Texto definitivo, fundos, retratos e áudio finais ficam na entrega de conteúdo.

Os nomes de classes, IDs e falas do exemplo orientam o protótipo e precisam ser reconciliados com o projeto antes do uso.

## EXP

- **Entregue.** Piloto História QA, busca do acervo com filtros, catálogos de fases e vídeos, histórico do Pub e cinco pilotos de Games. Ritmo tem quatro faixas e relógio de áudio em código.
- **Pode avançar.** Associar conteúdo recebido por ID. A trilha de QA já exercita entrada em combate, desbloqueio e conclusão por fases.
- **Validação.** Fluxos História → Atlas, histórico do Pub e busca em Windows e Android. O YouTube segue com teste de reprodução e incorporação pendente. Em Games, verificar toque e os cinco jogos nos próximos pacotes.
- **Depende de conteúdo.** Fases oficiais, personagens-chave, nomes de partes, Volume 5 e caçadas definitivas. A versão musical de Ritmo permanece pausada até faixa, mapa e calibração.

## ART / HUB / VIS — Piloto modular do Terminal 3D

- **Entregue** — Fachada, marquise, painel lateral e banco com luminária no Hub 3D. Os recursos da Unreal podem ser editados em `Content/Hub/TerminalKit`.
- **Validação pendente** — Conferir materiais em cores, iluminação e enquadramento no panorama e nos três setores focados. Registrar o aceite antes de estender o piloto a outros mapas. [Entrega e roteiro](../../entregas/07-cenarios3d-personagens-animacoes/README.md#piloto-modular-do-terminal-3d).

## ART / VIS — Elenco 3D da História

- **Integração local.** Gib, Igor e Michel no Atlas Geral, cada um com malha, textura, esqueleto e animação de teste próprios.
- **Aceite no Atlas.** O usuário confirmou clique e rotação dos personagens na prévia local. A verificação em outras proporções e no Android segue na fila.
- **Batalha de teste.** O usuário confirmou os quatro modelos em campo e a A1 no combate de teste. Os movimentos de ataque individuais do Filhote, do Dálmata e do Michel seguem pendentes.
- **Pendências de combate.** Definir atributos, habilidades e encontros de cada personagem antes de liberar a seleção em batalha. As asas do Lobo seguem na frente de evolução.

**LAB-PVE-04 — Kouryshuu.** Primeiro chefe PvE de pontuação por dano integrado ao laboratório em Win64. Aceite pendente da janela completa e do recibo. A apresentação opcional dos chefes de coleta segue como frente futura. [Roteiro](LAB-PVE-04-SCORE-SOBREVIVENCIA.md).

## ART / VIS / PvE — Apresentação de chefes de coleta

- **Diretriz** — Manter a definição do chefe, a malha, os materiais, as texturas, o rig, as animações, as luzes e os efeitos como recursos independentes.
- **Planejado** — Configurar por encontro a apresentação opcional sem malha visível e sem deslocamento visual, usando luz e efeitos no ponto do chefe.
- **Aceite futuro** — Conferir identificação, alvo, sinais de ações e fases, Movimento Reduzido e fluxo de recompensas quando as fases de coleta forem implementadas. [Diretriz de arte 3D](../../entregas/07-cenarios3d-personagens-animacoes/README.md#recursos-3d-separados).

## ART / AUD

- **Entregue.** Materiais e sinais ambientais provisórios do Hub 3D receberam aceite na prévia. Áudio provisório de impacto usa os eventos de combate.
- **Pode avançar.** Volume da abertura, tratamento de sinais provisórios e preparação de recursos para integração posterior.
- **Validação.** Áudio, leitura visual e desempenho por plataforma.
- **Depende de material.** Arte, clips, rig, efeitos e faixas autorizadas. Mapa editável e Felipe 3D integrados.

## FUN / ENG

- **Entregue.** Base técnica, preparação de pacote e recortes AUT-12, AUT-14 e AUT-15 documentados.
- **Pode avançar.** Manter os manifestos e a rastreabilidade de código, arte e dados. Reutilizar os adaptadores existentes.
- **Validação.** Compilar a implementação e conferir os arquivos preparados. Empacotamento, execução e aceite seguem evidências próprias.
- **Depende de decisão.** Mudanças de infraestrutura ou de arquitetura fora da Pré-Alfa atual. [Consolidação AUT-12–16](CONSOLIDACAO-AUT-12-16.md).

## AMB / Distribuição

- **Entregue.** EXE e APK r12. Abertura nas duas orientações do Windows e no Android virtual com GPU do computador. [Validações da r12](VALIDACAO-PRE-ALFA-R12-2026-12-10.md)
- **Pode avançar.** Preparar roteiro e manifesto para quando a distribuição for retomada.
- **Validação.** Percurso completo, retenção de progresso, toque, áreas seguras, áudio e desempenho no S23 Ultra.
- **Depende de autorização ou material.** Distribuição externa, loja, serviços, Patreon, PvP online, backend e MCP têm frentes próprias. [Pacote atual](VALIDACAO-PRE-ALFA-R12-2026-12-10.md) · [Android](ANDROID-DEPENDENCIAS.md).

[Pendências por rota](PENDENCIAS.md) · [Recebíveis](../../entregas/NECESSIDADES-ATUAIS.md)
## Clássico e equipamentos — diretrizes de 04/12

[Documento mestre recebido](../../entregas/04-modos-pve-e-classico/recebidos/2026-12-04_documento-mestre-modo-classico-ff9_v01.docx). A base Atacar, Defender e inspeção de VIS-01 serve de regressão. O perfil de regras Clássico continua independente do layout e o Padrão mantém suas regras.

**Piloto de prontidão.** ATB clássico com relógio inteiro e ordem por tempo pronto, velocidade e slot. Wait é o padrão, Active pode ser selecionado com `-ClassicATB=Active`. O HUD Padrão lê o AP do núcleo e realça o combatente da vez. O Active preserva a ordem dos combatentes prontos pelo pulso de chegada, pela velocidade registrada nesse pulso e pelo slot. A seleção de comandos continua por turno. O núcleo já inclui SP de Defender, Silêncio por categoria e carga de Limite. Os kits, o menu de habilidades executáveis e o envio de comandos simultâneos seguem na expansão.

1. **SIS / ENG — Núcleo Clássico.** Começar pelo ATB inteiro de 0 a 10.000, desempate por tempo pronto, SPD e slot, modos Wait/Active e recusas atômicas. Depois integrar dano inteiro, fileiras, afinidades, SP, consumíveis e Limite. Rodar regressões com seeds fixas e comparar sequências entre layouts.
2. **CIC / SIS — Dados e progressão.** Conferir os dois JSON já presentes. Validar cinco slots clássicos, vínculos de habilidade, AP persistente e Cristais. Integrar cobertura, guarda e contra-ataque na ordem definida. Fichas Clássicas e recibos ficam no contexto Clássico.
3. **VIS / ENG — Apresentação.** HUD Clássico com cinco comandos e indicadores de HP, SP, ATB, Limite, fileira e guarda. Tela unificada com seis slots no Padrão, cinco no Clássico e aba de mochila. Prever filtros, aprimoramento, unicidade física e confirmação de transferência. Manter nomes de exibição editáveis durante o desenvolvimento, com IDs estáveis.
4. **LAB-QA / AUT-16 — Aceite.** Piloto com Felipe, Filhote, Michel e Dálmata contra três oponentes. Validar vitória, Fichas, AP, save, teclado, controle e toque em 16:9 e 9:16, com Movimento Reduzido. Confirmar regressão do Padrão.
5. **Comandos e Silêncio.** Itens é sempre a última opção. Quando Especial estiver disponível, aparece no topo. Silêncio bloqueia Habilidades e Magias. Técnicas marciais são físicas e continuam disponíveis sob Silêncio.
6. **Carga de Limite por dano.** A perda de 1,5% dos PV máximos concede 100 pontos de Limite, equivalentes a 1% da barra de 10.000 pontos. Com arredondamento para baixo por evento, use `floor(dano_real_em_PV * 20_000 / (PV_max * 3))`. Esse cálculo substitui a expressão da seção 3.2 do documento recebido.
7. **Nomenclatura pendente.** Resolver a correspondência entre o perfil `Team` atual e `Standard_Teams` antes de mudar interfaces ou formatos persistidos.

### Retrato mobile e direção de visão

Android e iOS usam retrato em todo o aplicativo. As opções panorâmicas são de enquadramento interno. Na Unreal, o `ClassicViewPattern` pode ser definido via Preferências, em `[RpgPrototype] ClassicViewPattern` no DefaultGame.ini, ou por `-ClassicViewPattern=Auto|PortraitStacked|HorizontalSide`. A linha de comando prevalece. O modo Auto usa a proporção da janela no desktop e retrato empilhado no mobile. A escolha pertence à apresentação. A ordem confirmada dos comandos mantém Itens por último e coloca Especial no topo quando disponível.

O piloto usa o Canvas existente para câmera, tabela e menu. As gavetas usam a inspeção e a paginação disponíveis. A mochila de combate, os kits, a fileira tática no núcleo e a migração para o widget UMG seguem na expansão. O aceite de Safe Zones, 48dp e retrato em todos os subsistemas deve cobrir Android e iOS nativos, além da prévia da Unreal.
