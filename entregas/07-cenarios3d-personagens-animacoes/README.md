# Cenários 3D, personagens e animações

**21/12 · [Aceites da P1](../../docs/projeto/PRIORIDADE-1.md#fechamento-da-implementação).** Jackky, Igor, Jovem Lobo e Gib tiveram os ajustes específicos aprovados. A visibilidade do vento melhorou. Preservar as fontes e os ajustes da Unreal antes de qualquer reimportação. [Acabamentos adiados](../../docs/projeto/PRIORIDADE-1.md#acabamento-posterior) e [materiais a revisar](../../docs/regulatorio/ENTRADAS.md). O [planejamento da P2](../../docs/projeto/PRIORIDADE-2.md) inclui o rig do dragão, compatibilidade dos movimentos e evolução do Hub.
> **15/12 · [REG-IA-09T](../../docs/regulatorio/ORIGENS-ATLAS.md).** 17 vínculos técnicos conferidos e sete bases Blender preparadas. Ensaio interno registrado. Exigir acabamento humano documentado e revisão dos direitos de cada versão antes da distribuição.


[Estado oficial do LOBO](../../docs/projeto/ESTADO.md) · [Pendências e aceites](../../docs/projeto/PENDENCIAS.md)

## Inventário integrado

O Hub integra o [mapa EditableHub.umap](../../experiments/unreal/RpgEngineProbe/Content/EditableHub.umap), [Felipe 3D](../../experiments/unreal/RpgEngineProbe/Content/Characters/Lobo/) e as oito peças do [kit urbano do Blender](recebidos/2026-12-13_kit-urbano-blender/MANIFESTO.md). Em [Content/Hub/SceneArt/Props](../../experiments/unreal/RpgEngineProbe/Content/Hub/SceneArt/Props/) estão poste, banco, guarda-corpo reto e de canto, totem, caixa de serviço, floreira e friso, com os materiais e mapas Base, Normal e ORM.

## Quadro de trabalho

- **Blocos** — ART / HUB / AUT-13.
- **Desenvolvimento independente** — Aproveitar os materiais e sinais já aprovados e avançar no feedback provisório compatível com Movimento Reduzido.
- **Validação pendente** — Rever enquadramento e leitura nos próximos pacotes.
- **Próxima decisão** — Validação física final da r18 no S23 Ultra. No Atlas, o aceite atual limita-se à orientação frontal.

[Fila por bloco](../../docs/projeto/2026-11-29_fila-tecnica-por-blocos_v01.md#art--aud) · [Central de recebíveis](../NECESSIDADES-ATUAIS.md)

## Kouryshuu — primeiro chefe PvE

O modelo com a cauda revisada está em jogo no laboratório de pontuação por dano. Na Unreal, as malhas do corpo, das duas asas e da cauda, os materiais e as texturas ficam em `Content/Characters/Kouryshuu`. O Blender de origem permanece em `recebidos/Kouryshuu-pve/Kouryshuu-Asas-Cauda`. Rig, animações e kit próprio são entregas futuras. [Rota e testes](../../docs/projeto/LAB-PVE-04-SCORE-SOBREVIVENCIA.md).

## Recursos 3D separados

Manter a definição do personagem ou chefe, a malha, os materiais, as texturas, o esqueleto e as animações como recursos independentes quando aplicável. A definição ou a cena referencia e combina as peças necessárias. Luzes e efeitos visuais também ficam independentes da malha. Preservar os arquivos de origem, inclusive GLB ou Blender com texturas empacotadas, para permitir reimportação.

Nas fases de coleta de itens ou equipamentos, prever uma apresentação opcional de chefe com a malha oculta, sem movimento visual, representado por luz e efeitos. O encontro continua responsável pelo chefe, pelos alvos, pelo combate e pelas recompensas. Os sinais de alvo e ação devem permanecer legíveis com Movimento Reduzido.

## Refinamento do Hub 3D, Biblioteca e Pub

A [diretriz vigente de acabamento do Hub 3D](Cenarios/2026-12-11_diretriz-acabamento-hub-3d.md), de 11/12/2026, parte da praça em retrato com os modelos atuais. O Portão A cobre composição, materiais, iluminação e toque. O Portão B cobre movimento, desempenho e navegação.

- **Hub 3D** — Fonte com escultura de lobo na Praça, quiosque de cúpula em Games e fachada com colunas e portas de madeira na Biblioteca.
- **Biblioteca** — Estantes de carvalho, arcos de pedra e mesas com livros, pergaminhos e esfera armilar. A claraboia recebe as variações de luz e chuva já existentes.
- **Pub** — Quadro negro de moldura rústica, balcão com garrafas e o conjunto de microfone e violão no palco à direita. O palco e a cortina são reaproveitados.
- **Arquivos** — [Modelos de origem em GLB](Cenarios/cenarios-tripo/tripo-out/). Malhas estáticas, materiais e texturas de cor, superfície e relevo ficam em `Content → Hub → SceneArt` na Unreal. Os módulos importados têm até 6.000 triângulos cada. A decoração é posicionada pelo código de cada rota.
- **Tripo** — Nove gerações de texto para 3D, 30 créditos por peça e 270 no total. Os identificadores e recibos ficam nos arquivos locais `task.json` junto a cada modelo.


**Validação local** — Compilação Win64, carregamento em jogo das nove malhas e capturas em panorama com os materiais novos. O usuário conferiu o Hub 3D, a Biblioteca e o Pub no projeto e aprovou a melhora visual. Seguem na fila as verificações específicas de foco, iluminação em outros horários e Android.

## Piloto modular do Terminal 3D

O piloto de 03/12/2026 adiciona quatro peças à fachada do Terminal no Hub 3D. A fachada marca a entrada, a marquise cobre o acesso, o painel lateral é reutilizado nos dois lados e o banco com luminária fica junto à fachada. A geração consumiu 120 créditos Tripo, 30 por peça.

- **Arquivos** — Os [modelos originais em GLB](Cenarios/terminal-3d/tripo-out/) estão no commit `7dcad7b`. Na Unreal, abra `Content → Hub → TerminalKit` para encontrar malhas, materiais e texturas.
- **Conferido** — Compilação Win64, carregamento das quatro peças, geometria em panorama e vínculos entre materiais e texturas.
- **Validação pendente** — Abrir a [prévia do Hub 3D](../../version_pre_alfa_0.0.0.48.06-previa-hub-3d.cmd), conferir cores e iluminação no panorama e depois a composição na aproximação pela esquerda, centro e direita. A captura automatizada saiu em cinza. EXE e APK anteriores ainda não incluem o piloto.

## Elenco 3D da História — 03/12/2026

**Batalha de teste.** O [atalho do elenco](../../version_pre_alfa_0.0.0.48.06-previa-elenco-batalha.cmd) abre Felipe, Filhote, Dálmata e Michel no mesmo time contra ECO-1 e ECO-2. Os três aliados usam uma habilidade básica provisória e as animações de teste dos rigs. Os kits e as animações de ataque próprios seguem pendentes. Progresso e formações do cenário de QA usam arquivos separados.

Na prévia local, abra **Biblioteca → Atlas Geral** e selecione o retrato do personagem. Arraste para girar e toque no modelo para reproduzir a animação de teste. Com Movimento Reduzido ativo, a rotação continua disponível.

| Personagem | Triângulos do FBX recebido | Fonte editável |
|---|---:|---|
| Gib / Filhote | 10.537 | [Gib-rig-v01.blend](Personagens/Filhote/Filhote%20-%20Gib/Gib-rig-v01.blend) |
| Igor / Dálmata | 21.578 | [Igor-rig-v01.blend](Personagens/Igor/O%20Daltama%20-%20Igor/Igor-rig-v01.blend) |
| Michel / Tigre Branco | 20.419 | [Michel-rig-v01.blend](Personagens/Michel/Michel-rig-v01.blend) |

Cada arquivo Blender tem sua textura empacotada, um esqueleto de 23 ossos e uma animação de teste de dois segundos. Na Unreal, os recursos ficam em `Content/Characters/Elenco`. A importação confirmou o vínculo de cada animação ao esqueleto e do material à malha. As capturas confirmaram Gib e Michel em 1280×720 e Igor na prévia vertical de 640×980. A captura vertical de 450×800 atingiu o limite da área visível da prévia. O usuário confirmou clique e rotação no Atlas. O usuário também confirmou os quatro modelos em campo e o funcionamento da A1 na batalha de teste. Movimentos de ataque individuais e kits próprios do Filhote, do Dálmata e do Michel seguem pendentes. O arquivo pesado do Lobo alado pertence à frente de evolução.

## Projeto jogável no Editor

Abra Abrir-Editor.cmd na raiz do projeto. O atalho abre o mapa EditableHub no RpgEngineProbe. Na lista de atores, use a vista de referência para localizar o cenário. Mova a geometria e as luzes para ajustar a composição. Os sete atores Destino controlam onde aparecem os acessos quando você clica em Jogar. Preserve as tags de cada destino para que o acesso continue ligado à rota.

Durante Jogar, navegue pelo Terminal, Biblioteca, Pub, Games e demais entradas do Hub ou alterne para o panorama. Abra BattleArena no Navegador de Conteúdo quando quiser editar o campo de batalha separadamente. Use os arquivos do projeto para ajustar áreas que ainda são desenhadas pelo C++, como telas 2D, HUD e minijogos. Os catálogos de apresentação ficam em data/presentation na raiz do repositório. Alterações nas cópias em Content/Presentation servem para testes locais e podem ser substituídas no próximo preparo.

## Artes de batalha recebidas

- Campo genérico nas variantes [desktop](recebidos/BG-generico/) e mobile, para validar fundo e contraste da HUD.
- [A Bola Perdida](recebidos/bg-a-bola-perdda/) com os campos identificados como 1–3 e 2–6, cada um em desktop e mobile. A associação aos IDs de fase está pendente.

## Campo de batalha e HUD

O mapa de combate editável está em [BattleArena.umap](../../experiments/unreal/RpgEngineProbe/Content/BattleArena.umap). No Editor, abra BattleArena no navegador de conteúdo e ajuste piso, luzes e pontos Ally_01 a Ally_05, Enemy_01 a Enemy_05 e Boss_01. Para iniciar uma batalha de prévia diretamente no mapa, execute `.scriptsabrir-preview.ps1 -BattleArena` a partir da raiz do projeto. Use `-Editor -BattleArena` para abrir o mapa para edição. A entrada padrão da prévia continua no Hub.

Especificação recebida em 29/11/2026. Arena neutra, pontos de ancoragem, câmera híbrida e HUD podem avançar com manequins provisórios. Modelos finais e mapa editável seguem como entregas posteriores.

[Especificação](recebidos/2026-11-29_especificacao-campo-de-batalha-e-hud_v01.md) · [Fila técnica e critérios de aceite](../../docs/projeto/2026-11-29_fila-tecnica-por-blocos_v01.md#vis--aut-13--aut-16--lab-qa--campo-de-batalha-e-hud).

## Orientações anteriores e histórico

> **Terminal 3D.** O molde atual já tem [câmera por setor e atalho 2D](../../docs/projeto/2026-11-28_terminal-3d-setores-atalho_v01.md), compilados em Win64. Reteste em jogo pendente. Felipe 3D e mapa editável já integrados.

> **27/11/2026.** O refinamento provisório do Hub pode avançar. Para o Terminal futuro, avaliar câmeras por setor e um atalho para os bilhetes. Cena final e pacote opcional ficam para prova de conceito. [Parecer](../../docs/projeto/2026-11-27_parecer-arquitetura-lobo_v01.md).

## Estado e dependências — 23/11/2026

- **O que posso fazer.** Refinar materiais dos sete destinos, movimento ambiental, câmera e presença provisória com fallback leve.
- **O que você pode entregar.** Uma amostra de personagem com rig, materiais e clips, quando disponível.
- **Aceite ou condição para avançar.** Aceitar materiais e formato antes do mapa editável. Personagem e animação finais dependem de assets.

[Central de entregas](../NECESSIDADES-ATUAIS.md). As notas abaixo preservam o histórico.

# 3D e animação — guia vigente

**07/12/2026 · Atualização vigente.** Felipe base sem asas é a referência do piloto de qualidade. No Atlas, a luz e o acabamento de jaqueta, nariz e olho já receberam ajustes locais. Próximos recortes: olhar em close, materiais, repouso e A1. Rig do Kouryshuu segue em bloco próprio. [Direção e critérios](../../docs/projeto/DIRECAO-PRIMEIRA-SESSAO.md).

Atualizado em **22/11/2026**. Demo **~28%**. Sua preparação e o desenvolvimento são frentes paralelas: entregar amostras é suficiente; nada aqui pede para refazer material já definido.

## Sua próxima contribuição

Uma amostra Felipe/Umbra + Terraço: modelo, unidade/escala/pivô, rig, materiais/texturas, lista de clips e origem. Não precisa cidade/elenco inteiro.

## O que posso desenvolver sem sua próxima entrega

Contrato de importação, IDs e cues; placeholders para todos os modos.

## O que depende de aceite ou recurso final

Visual final precisa asset/rig/clips; fluidez real de animação pede aceite após integração.

## Como entregar

Coloque em recebidos/ desta pasta. Nome: AAAA-MM-DD_assunto_v02.md, com ID, versão, substituição/delta, decisão ou hipótese e origem. Pode enviar uma parte pronta por vez. Não apagar versões anteriores. Markdown pode ir ao Git; imagens, vídeos e recursos grandes continuam locais. Não incluir credenciais/dados pessoais.

Cliques únicos, vídeo/skip, esferas e seletor já foram aceitos no recorte Windows testado. Novos HUDs, save real e mobile têm aceites separados. [Central](../NECESSIDADES-ATUAIS.md) · [Progresso](../../docs/projeto/PROGRESSO-GERAL.md) · [Minha fila](../../docs/projeto/FILA-DESENVOLVIMENTO-INDEPENDENTE.md).

<details>
<summary>Guia anterior e histórico — não repetir pedidos já atendidos</summary>

# Cenários 3D, personagem e animação — guia vigente

Atualizado em22/11/2026. **P2 — amostra independente.** Fonte vigente: [mapa das famílias](../../docs/projeto/MAPA-FAMILIAS-E-PRIORIDADES.md). Conteúdo deste guia distingue preparação independente de implementação/aceite. Atualizações de arquivos recebidos ficam preservadas.

## Já recebido — não reenviar

- Direção do Terraço da Vigília e Felipe/Umbra recebida; não pedir novamente protagonista ou arena.
- Escala proposta 1unidade=1cm, material PBR parametrizado e referências frente/lado/costas já orientam produção; propostas técnicas não são orçamento mobile validado.

## Você pode preparar em paralelo

- Entregar uma amostra de personagem/arena, não cidade/elenco inteiro: fonte editável e exportação existente FBX/glTF, escala, pivô/pés, rig e materiais/texturas.
- Clips mínimos idle/ação/impacto/derrota/vitória com início/contato/fim e esqueleto associado. Informar polígonos/texturas quando conhecidos.
- Separar itens fixos/modulares e fases visuais Umbra/Luz/Natureza sem duplicar ficha de personagem.

## Trabalho do desenvolvimento — não precisa virar pesquisa sua

- Preparar importação/IDs, placeholders e ligação dos cues Begin/Impact/State/End.
- Animação não aplica dano nem muda relógio; validar um recurso antes de produzir lotes.

## Dependências e aceites

- Rig precede animação final; orçamento gráfico depende de ensaio no aparelho.
- Imagem/conceito não é malha/rig pronto. Guardar fontes grandes fora do Git e origem no grupo11.

## Como entregar

Use recebidos/ deste grupo. Nome sugerido: AAAA-MM-DD_assunto_v02.md; identifique ID/versão, o que substitui, decisão/proposta/referência e origem. Entrega parcial é válida. Não apagar versões anteriores; Markdown pode ser versionado, imagens/vídeos e fontes grandes ficam locais fora do Git. Não reenviar material já recebido apenas para preencher uma lista.

[Central de necessidades](../NECESSIDADES-ATUAIS.md) · [Retestes](../../docs/projeto/RETESTES-ENTRADA-E-VIDEO.md) · [Escopo técnico entregue](../../docs/projeto/ESC-SIS-PVE-CONSOLIDACAO.md) · [Modelo](../MODELO-ENTREGA.md)

<details>
<summary>Guia anterior — histórico; não preencher novamente o que já foi respondido</summary>

> **Revisão 21/11/2026:** materiais recebidos desta área reconciliados na [consolidação vigente](../../docs/projeto/CONSOLIDACAO-2026-11-21.md). Não reenviar respostas ENT já fechadas. Novos arquivos finais podem continuar em recebidos; implementação e testes permanecem separados. Prioridade atual: abertura padrão Unreal; depois fila AUT.

# Cenários 3D, personagens e animações

**Atualização20/11:** material desta área estudado; [matriz e pendências específicas](../../docs/projeto/REVISAO-ENTREGAS-2026-11-20.md). Guia abaixo preservado como roteiro; não precisa responder novamente o que já entregou. Revisão integrada ao planejamento, não ao código.

Prioridade: **P2 — começar pequeno**. Guia de preparação, não autorização de implementação automática.

## Já existente — não reenviar decisões fechadas

Arena usa formas e câmeras provisórias; personagens/rig/animações finais não implementados.

## O que você pode reunir ou responder

- [ ] Proponha uma arena pequena e um personagem original para a primeira fatia jogável, antes de produzir elenco/cidade inteira.
- [ ] Envie conceitos frente/lado/costas quando possível, escala, materiais, fonte editável e exportação disponível; não precisa escolher ferramenta nova.
- [ ] Se já houver modelo, informe polígonos, texturas, esqueleto/rig e licença, sem assumir orçamento mobile definitivo.
- [ ] Liste idle, ataque, impacto, derrota e vitória; marque início, contato e fim, distinguindo duração visual de tempo da regra.
- [ ] Indique câmera/enquadramento, chão de contato, origem/pivô e itens modulares; não substituir a apresentação clássica preservada.

## Trabalho de desenvolvimento restante

Pipeline de importação, materiais/luz, sincronização por eventos, animação e otimização; validar primeiro recurso antes de lote.

## Dependências e entrega

Conceito/cena independente agora; rig precede animação final; orçamento depende de ensaio mobile.

Coloque documentos/imagens/vídeos desta área em **recebidos/**, nesta pasta. Pode entregar parcialmente; use NÃO SEI / PROPOSTA / REFERÊNCIA / DECISÃO DESEJADA. Copie o modelo geral se ajudar. Não sobrescreva versões anteriores. Desde21/11,Markdown recebido é versionado por autorização do usuário; imagens/vídeos ficam locais, fora doGit.

[Instruções gerais](../README.md) · [Modelo](../MODELO-ENTREGA.md) · [Pendências vigentes](../../docs/projeto/PENDENCIAS.md).

</details>


</details>

## Elenco recebido — 05/12/2026

| Personagem | Resultado da validação | Integração |
|---|---|---|
| Gib / Filhote v02 | A caminhada de prova passou na inspeção visual depois do retargeting com a pose de referência preservada. | Malha, esqueleto, material, textura e repouso em `Content/Characters/Elenco/GibV02`. Usa a ficha e as regras existentes do Gib no Atlas e na batalha de teste. |
| Jackky | A caminhada de prova passou na inspeção visual com a pose de referência preservada. | Malha, esqueleto, material, textura e repouso em `Content/Characters/Elenco/Jackky`. Disponível no Atlas, com ficha de combate pendente. |
| Igor / Mestiço v02 | A malha estica na região dos bolsos durante a caminhada. | Aguardando revisão da geometria e dos pesos nessa região. O Igor / Dálmata anterior segue no jogo. |

A validação de carregamento do Gib v02 e do Jackky na prévia do jogo foi interrompida a pedido. As inspeções de caminhada foram feitas em um projeto de teste separado. O APK r11 foi validado antes dessa integração e não contém os dois modelos novos.

## Organização das fontes — 13/12/2026

As fontes de Felipe, Gib, Igor, Jackky e Michel estão em [Personagens](Personagens/). Os modelos de origem dos cenários estão em [Cenarios](Cenarios/). A inspeção da nova dupla de Jackky recomendou o Smart para o jogo e o HD como fonte de acabamento. O FBX Smart guarda os clipes agree (4 s) e bow (6 s). A textura de cor foi recuperada da exportação original e está ao lado do FBX na pasta .fbm. Veja as [pendências da integração](../../docs/projeto/PENDENCIAS.md#personagens--revisão-das-fontes-em-13122026).

O Smart está integrado como a variante inicial do Jackky no Atlas. Os arquivos derivados ficam em [Smart-integracao](Personagens/Jackky/Smart-integracao/) e preservam a exportação de origem. O HD pode ser consultado por render no Atlas. Os clipes foram exportados também sem malha para a pasta [Movimentos](Personagens/Movimentos/README.md). A validação visual da nova integração no celular está na fila de pendências.
