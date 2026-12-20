> **15/12 · [REG-IA-08](../../docs/regulatorio/VISUAL.md).** Registrar a origem da silhueta do Hub e do logo de interface separadamente. Anexar referências privadas de autoria e autorização por versão dos fundos.

# Hub e identidade visual

[Estado oficial do LOBO](../../docs/projeto/ESTADO.md) · [Pendências e aceites](../../docs/projeto/PENDENCIAS.md)

No Android, o Hub abre em retrato. Panorama pede paisagem, inclusive em Opções. Focar uma área ou entrar num destino restaura o retrato. O iOS permanece em retrato.

O [inventário 3D](../07-cenarios3d-personagens-animacoes/README.md) registra os elementos integrados. Manter o Terminal 2D e a paleta autoral nas [seis frentes visuais](../07-cenarios3d-personagens-animacoes/Cenarios/2026-12-13_evolucao-visual-hub-3d.md).

## Quadro de trabalho

- **Blocos** — HUB / VIS / ENG.
- **Desenvolvimento independente** — Manter as rotas do Hub, Terminal, Biblioteca e Games e consolidar estados de navegação.
- **Validação pendente** — O panorama da Biblioteca e o acabamento da estante foram aprovados na prévia. Retestar integração, foco e toque nos próximos pacotes.
- **Sua contribuição ou decisão** — Camadas e arte final do Terminal para acabamento. A arte atual já suporta o piloto.

[Fila por bloco](../../docs/projeto/2026-11-29_fila-tecnica-por-blocos_v01.md#hub--vis) · [Central de recebíveis](../NECESSIDADES-ATUAIS.md)

## Orientações anteriores e histórico

> **Terminal 2D.** A arte provisória está integrada no [piloto de QA](../../docs/projeto/2026-11-28_terminal-2d-piloto-qa_v01.md). A arte final em camadas é uma entrega de acabamento. Os aceites em jogo e por toque seguem no roteiro.

> **Terminal 2D — 27/11/2026.** A composição visual já chegou e libera a prévia funcional. Camadas separadas são opcionais para esta etapa e úteis no acabamento. [Recebimento e critérios de teste](../../docs/projeto/2026-11-27_terminal-2d-referencia-visual_v01.md).

> **27/11/2026.** A arte final do Terminal libera a integração visual. Quando disponíveis, incluir fundo, modais, moldura de bilhete, retrato, ícones sem texto e autoria. Os pontos clicáveis podem ser indicados separadamente. [Parecer](../../docs/projeto/2026-11-27_parecer-arquitetura-lobo_v01.md).

## Estado e dependências — 23/11/2026

- **O que posso fazer.** Preparar integração, manter os acessos atuais e avançar com feedback visual provisório.
- **O que você pode entregar.** Prioridade de entrega. Enviar a imagem final do Terminal e, se possível, indicar os pontos clicáveis e a autoria.
- **Aceite ou condição para avançar.** A integração da tela final depende dessa arte. Revisar leitura e toque depois.

[Central de entregas](../NECESSIDADES-ATUAIS.md). As notas abaixo preservam o histórico.

> **Biblioteca e Lab - Exp.** A composição visual deve permitir reposicionar o acesso externo do Lab - Exp sem alterar a Biblioteca. A Ala Geral é definitiva e a Ala Privada é experimental. [Diretriz de arquitetura](../../docs/projeto/2026-11-23_arquitetura-biblioteca-atlas-lab-exp_v01.md).

> **Halo/mouse23/11:** glow por mascara Gaussiana dos glifos, texto nitido; GameOnly substituido por GameAndUI/DoNotLock e foco explicito. Fonte/brilho anterior preservados. Ponteiro10/10, build e stage101 aprovados; confinamento real/clique/halo aguardam reteste. Fonte docs/projeto/HUB-HALO-E-MOUSE-2026-11-23.md. Demo~28% mantida.

> **Reteste23/11:** usuário aceitou logo, PRAÇA e direção tipográfica. Letreiros agora Light/menores, hover só luminoso no padrão; alto contraste preservado. Content/Presentation excluído da importação automática apenas no projeto. Build/stage93 aprovados; acabamento e supressão do aviso aguardam reteste. Fonte docs/projeto/HUB-LETREIROS-E-IMPORTACAO-2026-11-23.md. Demo~28% mantida.

> **Integração23/11:** recursos ligados à HUD; tutorial padrão no Terminal; busca clássica no Lab - Exp; conclusão local própria, PRAÇA/letreiros corrigidos. Código/testes/build e stage92 aprovados; aceites gráficos/I-O real/mobile separados. Demo~28% mantida. Fonte: docs/projeto/INTEGRACAO-VIS-TUTORIAIS-2026-11-23.md. Próximo: aceite da versão integrada, sem depender da arte futura do Terminal.

> **Ícones22/11:** 17ícones transparentes preparados em assets/runtime/ui/2026-11-22-v02/, logo/avatar nomeados e catálogo conferido; não integrados à HUD. Sangramento inicial do inimigo aprovado para tutorial e validado no núcleo; sequência guiada/variante/save ainda pendentes. Fonte docs/projeto/VIS-ICONS-PNG-2026-11-22.md. Demo~28% mantida.

> **Recebidos22/11:** 5documentos e19imagens novos revisados; originais preservados, sem integração. Tutorial padrão requer fechar debuff prévio para Sangramento, ordem guiada, variante jovem e persistência isolada. Ícones JPG/caminhos e status353×307 diferem das fichas; avatar recebido chama-se portrait-felipe-v01.png. Ver docs/projeto/RECEBIMENTO-NOVIDADES-2026-11-22.md. Demo~28% mantida.

# Hub e arte 2D — guia vigente

**07/12/2026 · Atualização vigente.** Hub 3D em retrato com visão central ajustada. Os letreiros são a navegação dos dois hubs. O Terminal ilustrado abre pelas duas rotas e leva A Bola Perdida pelo Trem Regional. Terminal 3D adiado. [Direção e critérios](../../docs/projeto/DIRECAO-PRIMEIRA-SESSAO.md).

Atualizado em **22/11/2026**. Demo **~28%**. Sua preparação e o desenvolvimento são frentes paralelas: entregar amostras é suficiente; nada aqui pede para refazer material já definido.

## Sua próxima contribuição

Ícones/retratos/estados de habilidades e efeitos, textos e arquivos por ID; origem/licença. Panorama só se houver mudança real.

## O que posso desenvolver sem sua próxima entrega

Rotas locais, painéis e HUD provisórios com recursos atuais.

## O que depende de aceite ou recurso final

Arte final depende de recursos; implementação de navegação não precisa esperar. Logo externa continua provisória até regularização/substituição.

## Como entregar

Coloque em recebidos/ desta pasta. Nome: AAAA-MM-DD_assunto_v02.md, com ID, versão, substituição/delta, decisão ou hipótese e origem. Pode enviar uma parte pronta por vez. Não apagar versões anteriores. Markdown pode ir ao Git; imagens, vídeos e recursos grandes continuam locais. Não incluir credenciais/dados pessoais.

Cliques únicos, vídeo/skip, esferas e seletor já foram aceitos no recorte Windows testado. Novos HUDs, save real e mobile têm aceites separados. [Central](../NECESSIDADES-ATUAIS.md) · [Progresso](../../docs/projeto/PROGRESSO-GERAL.md) · [Minha fila](../../docs/projeto/FILA-DESENVOLVIMENTO-INDEPENDENTE.md).

<details>
<summary>Guia anterior e histórico — não repetir pedidos já atendidos</summary>

# Hub, identidade e arte 2D — guia vigente

Atualizado em22/11/2026. **P1 navegação; P2 arte em paralelo.** Fonte vigente: [mapa das famílias](../../docs/projeto/MAPA-FAMILIAS-E-PRIORIDADES.md). Conteúdo deste guia distingue preparação independente de implementação/aceite. Atualizações de arquivos recebidos ficam preservadas.

## Já recebido — não reenviar

- Panorama, variantes de clima/horário e sete pontos recebidos: Terminal, Arena, Pub, Praça, Games, Lab e Biblioteca.
- Cormorant/Lora, codinome LOBO e separação fundo/widgets já definidos; não reenviar a mesma imagem ou redesenhar tudo.

## Você pode preparar em paralelo

- Produzir em paralelo ícones/estados de botão e retrato do piloto, com fonte editável e origem.
- Se revisar o panorama: nova versão, o que mudou, áreas seguras, coordenadas/zonas dos acessos e recortes. Destinos futuros permanecem bloqueados.

## Trabalho do desenvolvimento — não precisa virar pesquisa sua

- Estabilizar cliques/retorno de painéis e destinos com os recursos atuais.
- Conectar somente sistemas realmente disponíveis; preparar novos acessos por rota sem inventar lojas/PvP.

## Dependências e aceites

- Aceite por resolução/recorte é visual; não foi obtido só por compilar.
- Origem de cada recurso de marca continua registrada no grupo11.

## Como entregar

Use recebidos/ deste grupo. Nome sugerido: AAAA-MM-DD_assunto_v02.md; identifique ID/versão, o que substitui, decisão/proposta/referência e origem. Entrega parcial é válida. Não apagar versões anteriores; Markdown pode ser versionado, imagens/vídeos e fontes grandes ficam locais fora do Git. Não reenviar material já recebido apenas para preencher uma lista.

[Central de necessidades](../NECESSIDADES-ATUAIS.md) · [Retestes](../../docs/projeto/RETESTES-ENTRADA-E-VIDEO.md) · [Escopo técnico entregue](../../docs/projeto/ESC-SIS-PVE-CONSOLIDACAO.md) · [Modelo](../MODELO-ENTREGA.md)

<details>
<summary>Guia anterior — histórico; não preencher novamente o que já foi respondido</summary>

> **Revisão 21/11/2026:** materiais recebidos desta área reconciliados na [consolidação vigente](../../docs/projeto/CONSOLIDACAO-2026-11-21.md). Não reenviar respostas ENT já fechadas. Novos arquivos finais podem continuar em recebidos; implementação e testes permanecem separados. Prioridade atual: abertura padrão Unreal; depois fila AUT.

# Hub, identidade, menus e arte 2D

**Atualização20/11:** material desta área estudado; [matriz e pendências específicas](../../docs/projeto/REVISAO-ENTREGAS-2026-11-20.md). Guia abaixo preservado como roteiro; não precisa responder novamente o que já entregou. Revisão integrada ao planejamento, não ao código.

Prioridade: **P2 — produção independente**. Guia de preparação, não autorização de implementação automática.

## Já existente — não reenviar decisões fechadas

Mundus Lupis Disco / codinome LOBO; Cormorant Garamond + Lora, sem Cinzel. Dois acessos definidos, terceiro adiado. Logo e panorama existentes, sem necessidade de reenviar.

## Sugestão de título em avaliação — 20/12/2026

**שִׁירַת עוֹלְמוֹת • τοῦ Λύκου**

*Shirat Olmot toû Lýkou*

Em português, o autor propôs *As Músicas dos Mundos do Lobo* ou *Os Cantos dos Mundos do Lobo*.

Até a decisão final, o projeto mantém o título *Mundus Lupis Disco* e o codinome `LOBO`.

## O que você pode reunir ou responder

- [ ] Entregue imagem final ou revisão com versão nova, zonas de recorte, posições dos acessos e áreas que não podem sumir em retrato.
- [ ] Informe se existe imagem mobile distinta para o hub e como deve se relacionar com a atual; não confundir com vídeo vertical ou arte lateral do player.
- [ ] Liste menus/destinos futuros, botão voltar, estados bloqueados e texto de cada painel, sem inventar loja/backend já funcional.
- [ ] Ícones, retratos e logo de maior resolução/vetor podem ser entregues separadamente, com fonte editável quando existir.
- [ ] Informe autoria/licença por recurso; a logo obtida do site tem distribuição ainda não auditada.

## Retratos recebidos

Filhote, Igor/Dálmata e Michel/Tigre Branco na pasta [recebidos](recebidos/). São três PNGs quadrados de 1254 × 1254 para as próximas integrações na HUD e no acervo. Conferir os IDs dos personagens ao vincular.

## Referência para a praça do Hub 3D

A arte panorâmica da tela inicial do LOBO é a referência para composição, arquitetura e atmosfera. A [diretriz de acabamento do Hub 3D](../07-cenarios3d-personagens-animacoes/Cenarios/2026-12-11_diretriz-acabamento-hub-3d.md) relaciona a arte aos recursos da Unreal e aos testes por etapa.

## Panorama do Pub

A arte recebida em 29/11/2026 é usada na entrada do Pub pelos dois Hubs. Na visão focada, cada recorte exibe seu próprio acesso. O Quadro Negro abre as caçadas e o histórico. Bar e Performance ficam disponíveis para prévia da navegação.

[Imagem recebida](recebidos/2026-11-29_pub/pub-panorama.jpg).

## Trabalho de desenvolvimento restante

Aplicar catálogo/layout responsivo, ícones e retratos; UI de chefe/auxiliares, rolagem e navegação. Validar em resoluções reais.

## Dependências e entrega

Arte pode avançar agora; limite visual mobile depende das medições. Não substituir originais recebidos.

Coloque documentos/imagens/vídeos desta área em **recebidos/**, nesta pasta. Pode entregar parcialmente; use NÃO SEI / PROPOSTA / REFERÊNCIA / DECISÃO DESEJADA. Copie o modelo geral se ajudar. Não sobrescreva versões anteriores. Desde21/11,Markdown recebido é versionado por autorização do usuário; imagens/vídeos ficam locais, fora doGit.

[Instruções gerais](../README.md) · [Modelo](../MODELO-ENTREGA.md) · [Pendências vigentes](../../docs/projeto/PENDENCIAS.md).

</details>


</details>
