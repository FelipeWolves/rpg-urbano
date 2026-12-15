# Diretriz de acabamento visual do Hub 3D

[Estado oficial do LOBO](../../../docs/projeto/ESTADO.md) · [Pendências e aceites](../../../docs/projeto/PENDENCIAS.md)

**HUB / VIS / ART / AMB · 13/12/2026.** No Android, o Hub abre em retrato. Panorama pede paisagem, inclusive em Opções. Focar uma área ou entrar num destino restaura o retrato. O iOS permanece em retrato.

A r18 confirmou o Panorama e as opções noturnas. O engasgo entre alas continua aberto. Os pedidos de reteste por rodada abaixo registram o histórico de cada versão.

**Próximo ciclo · 15/12/2026.** Seguir a [evolução visual em seis frentes](2026-12-13_evolucao-visual-hub-3d.md) para as etapas visuais e as câmeras por plataforma. No Windows, planejar exploração com Felipe. No Android, priorizar a aproximação por toque e reservar a abertura isométrica e o mirante para depois.

## Resultado esperado

Ao abrir o LOBO em retrato, o jogador reconhece a praça, entende quais destinos pode tocar e navega com um deslize suave entre as três alas. A cena tem profundidade e silhuetas claras, com materiais e luz próprios da cidade. A água, os letreiros e a câmera dão sinais breves de movimento onde ajudam a leitura.

O [panorama diurno original do LOBO](../../05-hub-identidade-e-arte2d/recebidos/BG-tela-inicial-Prototipo-02/bg_home_middle_day_sunny.png) orienta arquitetura, enquadramento, materiais e atmosfera. As variantes de horário orientam a leitura da mesma praça em outras condições. A tela principal do Dislyte é a referência para profundidade, hierarquia, movimento discreto e integração da interface. A [direção da primeira sessão](../../../docs/projeto/DIRECAO-PRIMEIRA-SESSAO.md) já relaciona essas referências aos destinos do LOBO.

## Base disponível e ponto de intervenção

| Frente | O que já existe | Onde trabalhar |
| --- | --- | --- |
| Praça e marcos | `EditableHub.umap`, fonte do lobo, quiosque, fachada da Biblioteca e kit da fachada do Terminal. Os três marcos citados já têm malha, material e mapas de superfície em `Content/Hub/SceneArt`. | Reusar os modelos e ajustar a instância visual da fonte, do quiosque e da fachada. Preservar as fontes GLB e verificar o canal de oclusão de cada mapa Packed antes de ajustar a intensidade. |
| Montagem e atmosfera | `ProbeHub3D.cpp` usa o mapa editável quando aberto, também monta a cena na rota normal e acrescenta detalhes em jogo. A luz, a exposição e a chuva já variam com o estado do Hub. | Ajustar as âncoras e a composição no mapa quando aplicável e centralizar os ajustes de atmosfera no caminho comum. Conferir no Editor em execução e na entrada normal do jogo. |
| Câmera e interação | A vista focada já tem arrasto horizontal, transição de 0,45 s entre alas e opção Movimento Reduzido. Há aproximação própria do Terminal. | Ajustar o enquadramento e o amortecimento existente. Avaliar aproximações curtas por destino depois de validar foco, toque e retorno. |
| Interface | `WBP_HubNavigation` atende à barra de navegação. Os letreiros 3D e suas áreas de clique são tratados em Canvas, com posições projetadas a partir do mundo. A implementação usa 48 unidades de Canvas para a altura dos letreiros interativos. | Corrigir as margens e a área de toque no Canvas e conferir a barra separadamente. Medir a equivalência a 48×48dp no aparelho e manter cada letreiro associado ao mesmo destino ao reposicioná-lo. |

[Montagem, câmera e letreiros em ProbeHub3D.cpp](../../../experiments/unreal/RpgEngineProbe/Source/RpgEngineProbe/ProbeHub3D.cpp) · [Barra de navegação em ProbeHub.cpp](../../../experiments/unreal/RpgEngineProbe/Source/RpgEngineProbe/ProbeHub.cpp)

## Portão A — Praça central, materiais e leitura

1. **Registrar a referência de comparação.** Capturar a cena atual no mesmo enquadramento em retrato, de dia e à noite, com a interface visível. Usar a fonte em primeiro plano, o quiosque e a entrada do Terminal como referências do plano médio e a Biblioteca e a cidade para dar profundidade ao fundo.
2. **Ajustar a câmera.** Usar 20% de respiro no topo, 55% de palco e 25% de área inferior como pontos de partida para enquadrar. As Safe Zones são calculadas pelos limites reais do aparelho. Verificar as alas e a visão panorâmica em desktop depois de acertar o centro em 9:16. Manter a navegação compacta e os acessos sobre o cenário.
3. **Dar acabamento aos materiais.** Diferenciar pedra, metal e vidro pela resposta à luz, pela rugosidade e pela oclusão local. Realçar bordas onde ajudam a reconhecer formas e preservar contraste entre os planos. Usar as texturas e malhas atuais na primeira rodada.
4. **Calibrar luz e pós-processamento.** Usar luz quente lateral e preenchimento frio legível. Reservar o azul-ardósia `#0F172A` / `#1E293B` para a atmosfera noturna, o âmbar `#F59E0B` / `#FACC15` para a luz quente e o ciano `#06B6D4` / `#22D3EE` para sinais e acentos. Conter o bloom e acertar exposição e sombras nos perfis de horário existentes. Fazer uma passagem por amanhecer, entardecer e chuva após a comparação principal de dia e noite.
5. **Conferir letreiros e toque.** Manter texto legível sobre água, vidro e luzes. Reposicionar letreiro e área de toque juntos quando estiverem próximos às bordas, revisar colisões entre acessos e verificar que arrastar a cena e tocar num destino produzem ações distintas.

**Aceite:** aprovar as comparações da praça em retrato, confirmar os três focos e o panorama de desktop e verificar no Galaxy S23 Ultra o contraste, os entalhes e a barra de gestos, áreas de pelo menos 48×48dp e acesso aos destinos sem sobreposição. As capturas Windows permitem iterar antes do teste físico.

## Portão B — Movimento, desempenho e rota

1. **Começar com duas animações.** Ondulação ou rolagem de UV na água e pulso discreto no quiosque ou no acesso do Terminal, reaproveitando os sinais já existentes. Verificar a leitura em câmera parada e durante a troca de alas. Em Movimento Reduzido, manter os sinais e a água estáticos e usar a troca direta de enquadramento.
2. **Refinar as transições.** Usar a transição lateral existente como base. Se o acesso ganhar aproximação própria, usar 0,35–0,50 s como faixa inicial de teste e conferir que o toque navega uma vez, que a tela abre sem demora perceptível e que Voltar recupera a ala correta. A entrada do Terminal mantém o painel 2D nas duas rotas do Hub.
3. **Usar o aparelho virtual como referência de fluidez aceitável.** No Pixel 7 virtual do projeto, buscar fluidez de mediana a aceitável para navegar, deslizar e abrir destinos. Os gestos devem responder sem engasgos recorrentes e sem exigir que o jogador toque de novo. Repetir as comparações com a mesma resolução, configuração gráfica, horário e percurso. Registrar tempo de quadro típico, picos durante a movimentação e resposta ao toque. Se o teste ficar ruim, ajustar primeiro as opções de nuvens, partículas e sombras. A meta em quadros por segundo pode ser definida a partir da primeira medição reproduzível.
4. **Confirmar o acabamento no Galaxy S23 Ultra.** Usar o aparelho físico, que tem margem maior que o ambiente virtual para este projeto, para validar qualidade visual, toque e estabilidade no uso real. Registrar os resultados à parte, pois a execução virtual depende também da configuração do computador e do emulador. A aprovação no S23 Ultra não substitui o critério de fluidez do virtual.
5. **Protótipo de câmera baixa.** Comparar a câmera aprovada com uma alternativa em retrato, com o ponto de vista um pouco abaixo da linha da fachada do Terminal e o olhar levemente para cima. Usar a fonte como primeiro plano, Terminal e quiosque no plano intermediário e edifícios ao fundo. Deixar o céu aparecer pelas aberturas entre os volumes. Conferir se marquise, trilhos e quiosque encobrem entradas ou letreiros. O primeiro teste é de enquadramento fixo em cada ala, com o deslize horizontal existente. Um gesto vertical para olhar para cima fica para avaliação própria.
6. **Mapear o vento antes de animar partículas e folhas.** A chuva atual tem inclinação visual fixa em Canvas, modulada pela intensidade de chuva. Na inspeção do código e dos recursos do Hub não foi encontrada uma fonte de vento ligada à vegetação ou a emissores de partículas. Criar um estado visual compartilhado de direção, intensidade e rajadas por condição de tempo. Usar o mesmo rumo para folhas soltas e partículas, com velocidades distintas. Fazer copas, faixas e folhas presas balançarem sem deslocar os troncos. Avaliar o contorno e o contraste das folhas e partículas perto e longe, a densidade, a repetição, a cintilação e a leitura dos letreiros. Em Movimento Reduzido, manter uma composição estática.
7. **Aprimorar o céu diurno e noturno.** O mapa de entrada já contém atmosfera e nuvens volumétricas, e a HUD desenha estrelas e Lua em Canvas. A Lua atual usa uma fase aproximada calculada pela data. Conferir o movimento e o material das nuvens na execução antes de ligar sua deriva à direção geral do vento, com velocidade própria. Na noite, calibrar exposição, variar brilho e tamanho das estrelas e deixar nuvens encobrirem o brilho celeste de forma coerente. Preferir uma representação leve das nuvens como opção para a configuração de menor custo, caso a volumetria comprometa a fluidez no virtual. Verificar céu limpo, parcialmente nublado e chuva, com os controles sempre legíveis.
8. **Limitar as camadas do primeiro teste.** Validar câmera e céu com as condições existentes, depois fazer um piloto de vento com uma copa e um conjunto pequeno de folhas ou partículas. Expandir a quantidade conforme o resultado no virtual. O protagonista na praça segue como extensão posterior.

**Aceite:** verificar a câmera baixa de dia e à noite, a leitura dos destinos, o deslize e o toque, com e sem Movimento Reduzido. Registrar fluidez aceitável no aparelho virtual e fazer o aceite de qualidade no S23 Ultra. Verificar Hub → Terminal 2D → Trem Regional → História → Livro 1 → *A Bola Perdida*, incluindo conclusão, recompensa e retomada após reabrir. O interior 3D do Terminal segue adiado. [Perfil Android virtual do projeto](../../../docs/projeto/ANDROID-DEPENDENCIAS.md)

### Comparação visual do céu

- **Horizonte.** Usar silhuetas urbanas distantes e um gradiente atmosférico para suavizar a junção entre a cidade e o céu. Conferir a linha do horizonte com a câmera baixa, no centro e nas aberturas entre os edifícios.
- **Nuvens.** Comparar duas camadas leves, uma alta e fina e outra mais baixa e recortada. Usar velocidades próprias por camada, seguindo a direção geral do vento. À noite, deixar visíveis sobretudo as bordas próximas à Lua e preservar áreas de céu escuro.
- **Estrelas.** Testar a projeção das estrelas em posições fixas no céu, acompanhando a orientação da câmera. Variar tamanho e intensidade, destacar poucas estrelas e reduzir o brilho quando encobertas por nuvens.
- **Luz noturna.** Usar preenchimento frio suave nas fachadas e nos telhados e luz quente nas entradas. Conferir que a arquitetura e os acessos continuam legíveis com o céu escuro.

O primeiro comparativo usa a câmera aprovada como referência e a câmera baixa com horizonte suavizado e duas camadas leves de nuvens como proposta, de dia e à noite, com o HUD visível. A configuração leve também serve de opção para o aparelho virtual se as nuvens volumétricas comprometerem a fluidez.

### Composição aprovada no conceito

A [imagem conceitual de dia e à noite](../recebidos/2026-12-11_hub-conceito/conceito-hub-dia-noite.png), gerada a partir das capturas do jogo, é a referência aprovada para profundidade e distribuição dos destinos no modo focado. O centro mantém a fonte em primeiro plano e o Terminal como destino principal. A borda da Biblioteca pode aparecer como pista da ala esquerda, com o letreiro e o alvo de toque associados ao foco dessa ala. Arena e Pub ganham leitura na ala direita. Distribuir os demais destinos pelos recortes onde são mais legíveis, reaproveitando o deslize e os botões de ala. Conferir que cada destino permanece acessível na rota correspondente, inclusive por toque.

No primeiro protótipo, usar as malhas atuais e avaliar a altura de câmera, a separação dos planos, a linha do horizonte e o número de letreiros visíveis por vista. A densidade de detalhes das superfícies, dos modelos e da iluminação na imagem conceitual orienta refinamentos posteriores. A comparação de enquadramento pode ser aprovada com o cenário atual em jogo.

## Primeiro lote executável

Ajustar câmera, luz e três materiais da praça central com os recursos existentes. Entregar duas comparações em retrato, de dia e à noite, com a mesma câmera e HUD, e conferir as alas no Windows. Registrar por rodada a mudança, a evidência e o aceite pendente. Com a praça aprovada, aplicar o padrão às alas e avançar para o movimento ambiental.


## Primeiro lote integrado à prévia Windows — 11/12/2026

A praça ganhou uma câmera focada mais aberta, com a fonte inteira em primeiro plano e Terminal, quiosque e Biblioteca no mesmo recorte central. O horizonte da rota normal recebeu volumes mais discretos. Os três materiais de praça usam as texturas originais, com ajuste de cor e resposta de superfície. Os GLB de origem usam o verde para rugosidade e o azul para metal e não declaram mapa de oclusão. À noite, o céu escurece e a iluminação da praça preserva a leitura do piso e dos marcos. Os letreiros respeitam margem lateral no recorte disponível e os controles superiores se ajustam à largura focada.

A comparação antes e depois foi capturada no Windows em 540 × 960, com o HUD e Movimento Reduzido, de dia e à noite. As alas também foram conferidas em retrato ao amanhecer e ao entardecer. A verificação automatizada em perfil isolado confirmou o retorno ao caminho com as duas fases salvas e, após reabrir o jogo, o selo equipado e o bônus de PV. Essa verificação exercita a história a partir de suas funções de teste. O percurso manual a partir do toque no Terminal continua no aceite.

O Portão A está em validação. Faltam a leitura no aparelho, a zona real de toque, a passagem com chuva e o aceite visual. As novas microanimações e a medição de desempenho pertencem ao Portão B.

## Protótipo da câmera baixa — prévia Windows

A câmera focada foi rebaixada e inclina levemente para cima. A praça mantém a fonte em primeiro plano e acrescenta uma faixa de edifícios distantes atrás do horizonte existente. No centro, os acessos são Praça, Terminal e Games. À esquerda, Biblioteca e Lab - Exp. À direita, Arena PvP e Pub. Cada ala mostra e recebe toques somente nos seus letreiros. Na visão panorâmica, a câmera também foi baixada e recuada para manter as duas alas no quadro. O olhar sobe levemente, e os sete destinos aparecem juntos. O letreiro da Biblioteca ganhou espaço em relação ao do Terminal.

As capturas de retrato confirmaram os três recortes no Windows, com o centro de dia e à noite.

## Primeiro acabamento do céu — prévia Windows

O material editável `M_HubSky`, em `Content/Hub/SceneArt`, desenha o gradiente do horizonte e duas camadas de nuvens com velocidades diferentes. Lua e estrelas ficam em direções fixas no mundo. A cobertura de nuvens atenua o brilho celeste e a lua mantém a fase aproximada pela data. O relógio e a intensidade de chuva ajustam o material. Movimento Reduzido congela a deriva das nuvens.

Conferidos em execução no Windows o retrato diurno e noturno, a vista diurna com movimento, a tempestade em panorama e a noite no mapa editável. Este recorte troca a renderização volumétrica das nuvens do Hub por uma composição em material. A deriva usa uma direção provisória. Faltam integrar o vento das folhas e partículas, validar o material e medir a fluidez no Android virtual e conferir o acabamento no S23 Ultra.

A deriva das duas camadas de nuvens ficou mais perceptível. A fonte usa o material editável M_HubFountain_Water, com reflexos circulares animados nas áreas de água. Os dois efeitos compartilham o tempo de ambientação do Hub e congelam com Movimento Reduzido. Dois instantes separados por cinco segundos na prévia Windows confirmaram o deslocamento das nuvens, a variação dos reflexos na bacia e a estabilidade das áreas de pedra. A fluidez no Android segue pendente.

## Chuva, vegetação e qualidade por aparelho

### Chuva com escoamento expansível

A meta é representar a água percorrendo a geometria da praça, com resposta à inclinação e aos desníveis. A primeira entrega cobre a marquise do Terminal, um trecho de piso ligado a uma área baixa e a bacia da fonte. Os três pontos devem permanecer editáveis na Unreal. A chuva aparece no espaço 3D, a marquise protege o espaço coberto e descarrega pela borda, o piso molha e acumula água nas depressões, e impactos sobre a fonte e as poças geram ondulações que partem do ponto atingido. Conferir também a transição de solo seco para molhado e a redução da poça quando a chuva para.

A base compartilhada registra altura, inclinação, limites, tipo de superfície, permeabilidade e saídas de drenagem. O fluxo pode começar por ligações manuais entre trechos, com acumulação, transbordo e drenagem. A evolução usa a mesma representação de altura e conexões para derivar o caminho a partir da geometria e ampliar a cobertura do mapa. O estado de água e os eventos de impacto emitem posição e intensidade para os materiais e efeitos próximos. A quantidade de gotas visíveis e de colisões individuais é ajustada por qualidade gráfica, preservando o sentido do escoamento e as áreas cobertas nos perfis mais leves. Validar onde a água chega, onde acumula, por onde escoa e como a fonte responde.

### Árvores reconhecíveis em qualquer distância

A árvore deve ser reconhecível pela copa irregular, pelos ramos e pela distribuição de folhas, inclusive no fundo do Hub. Usar texturas de folhas de referência fotográfica quando disponíveis, com cor, recorte e rugosidade coerentes com a espécie escolhida. Árvores próximas usam grupos de folhas recortadas e clareiras entre os ramos. Árvores distantes usam menos grupos ou uma representação recortada da mesma copa, preservando a silhueta. Conferir a árvore em retrato e panorama, de dia e à noite. Folhas no chão se concentram junto aos canteiros, cantos e obstáculos, com variação de orientação, tamanho e resposta ao molhado. Começar por uma árvore e um trecho de piso, com verificação explícita da silhueta nas versões próxima e distante.

### Ajuste automático de qualidade

O Galaxy S23 Ultra é a referência física para testar o acabamento do perfil alto. O Pixel 7 virtual é a referência de navegação com fluidez aceitável. O orçamento final depende de medições em ambos. A configuração Android no projeto já habilita Vulkan. No Android, a qualidade inicial é selecionada pelo perfil de GPU da Unreal. O emulador usa o perfil leve e o Hub ajusta a quantidade de pingos da chuva ao nível de efeitos. A seleção e a fluidez ainda precisam ser conferidas no Pixel 7 virtual e no Galaxy S23 Ultra. [Perfis Android e conferência pelo log](../../../docs/projeto/ANDROID-DEPENDENCIAS.md#qualidade-gráfica-automática-por-gpu).

Partir dos perfis de dispositivo e das regras de escalabilidade da Unreal para selecionar um nível inicial pela GPU e pelas capacidades detectadas. Usar um nível leve como ponto de partida para o emulador e conferir seu comportamento nas opções de QA. Registrar perfil inicial, nível aplicado e tempos de quadro em repouso, durante o deslize e sob chuva. Se a medição justificar um ajuste automático em execução, reduzir um nível depois de lentidão sustentada, usando um intervalo de estabilidade para evitar alternância constante.

Nos perfis mais leves, reduzir densidade e distância das gotas, alcance dos respingos, quantidade de folhas, custo de sombras e reflexos. Preservar a leitura da água nas áreas baixas, a reação aos impactos próximos, a silhueta reconhecível das árvores, a navegação e as zonas de toque. Conferir o S23 Ultra em sessão prolongada e repetir o teste no virtual sob a mesma resolução e configuração do emulador.

[Perfis de dispositivo e escalabilidade Android na Unreal](https://dev.epicgames.com/documentation/en-us/unreal-engine/customizing-device-profiles-and-scalability-in-unreal-engine-projects-for-android)

O piloto da praça usa a malha SM_HubPracaArvore em um canteiro ao lado da fonte. A malha tem tronco e galhos próprios, folhas modeladas em grupos, 6.140 triângulos e dois materiais com cor por vértice. A [origem editável no Blender](../recebidos/2026-12-11_arvore-piloto/HubPracaArvore.blend) fica na pasta de entregas 3D. Após o aceite do piloto, seis árvores da praça receberam essa malha, com variações de altura, largura e rotação. Elas compartilham uma malha e dois materiais por meio de instâncias. Conferir o custo no Android antes de ampliar a vegetação. O piloto de vento e folhas entrou na candidata r14. A folhagem recortada e os galhos das seis árvores reaproveitam a geometria já aprovada. Os materiais deslocam a copa em função da altura e preservam a base. Folhas soltas seguem o vento com deriva e oscilação. Folhas pousadas aparecem perto das árvores. A deriva acumulada das nuvens usa o mesmo vento, com duas velocidades de camada. O perfil leve reduz a quantidade de folhas e gotas. Movimento Reduzido fixa o céu e a precipitação na composição corrente, deixa as copas em repouso e mantém as folhas pousadas.

### Piloto de chuva em espaço 3D · r14

A chuva para na marquise, encontra o piso descoberto e chega à bacia da fonte. O bordo da marquise descarrega sobre o trecho de piso rebaixado. O trecho usa inclinação, acúmulo e drenagem local. A água se espalha em lâminas baixas e recua quando para de chover. Os contatos próximos exibem ondulações que partem da posição de impacto. A versão usa superfícies analíticas na praça. A conexão com a topografia inteira, os respingos maiores e a evolução do material molhado ficam em etapa posterior.

Em `EditableHub`, a pasta **Clima da praça** no Outliner tem quatro pontos editáveis. No mapa normal, os mesmos pontos de referência vêm da montagem da praça. As dimensões e as inclinações do piloto ficam em `ProbePlazaWeather.h`; o fluxo entre trechos fica em `ProbePlazaWeather.cpp`.

| Ponto | Ajuste |
| --- | --- |
| HubRainCanopy | Centro e altura da cobertura que intercepta as gotas. |
| HubRainDrainEdge | Borda que descarrega no piso. |
| HubRainLowPaving | Centro do trecho de piso que recebe e acumula água. |
| HubRainBasin | Centro e altura da água na fonte. |

A validação Android deve comparar a mesma ala em chuva e tempo seco no Pixel 7 virtual e no Galaxy S23 Ultra. A seleção do nível é registrada sob `LOBO_GPU_PROFILE`.

## Chuva e escoamento em todo o Hub · r15

A precipitação 3D é distribuída em coordenadas do mundo pelas alas esquerda, central e direita. O panorama e os três focos veem a mesma tempestade e o mesmo estado da água. A distância da câmera ajusta o tamanho visual dos pingos próximos. A quantidade de instâncias acompanha o nível de efeitos da GPU.

O modelo usa nove superfícies de piso, 17 captações de cobertura e trilhos, e 944 células ativas. A água de uma cobertura pode chegar a outra cobertura ou ao piso. O piso repassa água às células vizinhas de menor nível, acumula nas depressões, transborda e drena pelas bordas. A bacia continua respondendo aos impactos com ondulações. Os degraus e a cota inferior do Pub fazem parte do modelo. Os quatro pontos editáveis da r14 continuam ajustando a marquise, a bacia, o ponto baixo do piso e a descarga do Terminal.

As captações e os pisos usam formas analíticas mapeadas para a geometria atual. Ao mudar a arquitetura, conferir cobertura, bordas, inclinações e pontos baixos em `ProbePlazaWeather.cpp` e no mapa editável. O modelo é do exterior do Hub 3D. As árvores registram a posição de cada instância de malha como origem das folhas, e as nuvens, copas e folhas continuam usando o mesmo vento.

As capturas Windows cobriram o panorama e os focos esquerdo, central e direito. Os logs registraram água acumulada e em movimento nas três alas e seis origens de folhas. O próximo aceite mede a apresentação e a fluidez no Android e revê a drenagem com clima alternado.

## Acabamento do percurso da fonte ao Terminal

O trecho central recebeu lajes de pedra com chanfros e juntas, um anel segmentado junto à fonte, um canteiro moldado e uma grelha de bronze e ferro junto ao ponto baixo do piso. As quatro peças são editáveis no mesmo [arquivo do Blender](../recebidos/2026-12-12_piso-praca-blender/PracaPiso-LOBO.blend). A pasta também guarda as malhas FBX e as texturas PNG. Os recursos da Unreal ficam em `/Game/Hub/SceneArt`.

As lajes compartilham uma malha de 108 triângulos e duas texturas de 512 × 512, de cor e relevo. O material usa o parâmetro `Umidade` para escurecer a pedra e suavizar a rugosidade sob chuva. A mudança aparece principalmente junto ao aro da fonte e ao ponto baixo, com menos intensidade junto à marquise. A pedra clareia gradualmente quando o tempo seca. O escoamento continua sendo calculado pelas superfícies do Hub.

O acabamento entra no panorama e nos focos do Hub 3D. A prévia Windows confirmou 59 lajes, o anel, o canteiro e a grelha no panorama e no foco central, com capturas de tempo seco e chuva. A etapa de validação em aparelho mantém o Galaxy S23 Ultra e o Pixel 7 virtual como referências.

## Kit urbano e iluminação das três alas

O lote inclui poste, banco, módulos reto e de canto de guarda-corpo, totem, caixa de serviço, floreira e friso. As peças usam instâncias por malha, um atlas compartilhado e luzes sem sombras dinâmicas. O [manifesto do kit](../recebidos/2026-12-13_kit-urbano-blender/MANIFESTO.md) registra as contagens. O Blender, os FBX e os mapas ficam junto ao manifesto. O custo no Tripo.ai foi de zero créditos.

O checkpoint A abrange a praça de dia, a praça sob chuva noturna e o panorama de todas as alas, sempre em retrato e paisagem. A revisão em aparelho físico do novo acabamento permanece na fila. O Galaxy S23 Ultra foi confirmado como o aparelho do aceite físico anterior da Rota Dourada.

## Praça em movimento e marcadores do Hub 3D · 13/12/2026

O checkpoint A foi aprovado. A praça central agora tem o Jovem Lobo ao lado da fonte. O modelo usa os ossos do tórax e da cabeça para respirar e olhar ao redor. Movimento Reduzido mantém uma respiração menor e desativa os movimentos de cabeça, o deslocamento do monotrilho e a pulsação dos totens. O fluxo da fonte, o brilho dos totens, as folhas, as nuvens e a chuva usam os materiais e os efeitos existentes. O trem cruza o trecho elevado à direita. A transição entre alas mantém a duração de 0,45 s.

Os destinos usam marcadores 2D projetados a partir dos pontos editáveis do mapa. Cada marcador tem ícone, nome e uma ligação ao ponto de origem quando deslocado. A projeção respeita a área visível, separa os alvos para evitar toques ambíguos e aplica área mínima de toque de 48 × 48 ajustada pela escala da interface. O foco mostra os destinos da própria ala. O Terminal mantém acesso à interface 2D.

A prévia em Windows registrou praça diurna, chuva noturna e panorama em retrato e paisagem. O log da chuva confirmou o escoamento nas três alas. No Galaxy S23 Ultra, verificar leitura e toque dos marcadores, fluidez da mudança de ala e do ambiente, Movimento Reduzido e escoamento sob chuva. O Android virtual recebe a instalação sem abrir o jogo.

### Entrega candidata `0.5.56-alfa-candidata-hub-3d-animado-e-marcadores`

O script local gerou o Windows e o Android (`versionCode 17`) no mesmo snapshot de trabalho. A pasta da versão contém o manifesto, os logs das duas plataformas e os hashes SHA-256. O EXE empacotado confirmou a inicialização do kit, do céu e do rig do Jovem Lobo. A prévia final também registrou Movimento Reduzido em retrato e paisagem. A instalação no Pixel 7 virtual foi concluída com sucesso via ADB. O usuário deu o aceite do acabamento do Hub nesta candidata em 13/12/2026. O registro do aceite fica vinculado à build de código Android 17. A mensagem de aceite não informou o aparelho usado nem resultados individuais de fluidez, toque ou drenagem.

### Aceite no Pixel 7 virtual · Android código 17

O usuário informou que os pontos do roteiro do Android virtual estão aprovados e registrou três itens para a próxima revisão do Hub 3D.

- **HUB / AMB · Orientação do panorama.** Ao tocar em Panorama, a câmera centraliza e a tela fica em retrato. O comportamento esperado é abrir o panorama em paisagem e voltar ao retrato ao tocar em Focar área. O panorama é uma exceção de orientação do Hub. Comparar com o [reteste anterior no Pixel 7 virtual](../../../docs/projeto/ANDROID-DEPENDENCIAS.md).
- **HUB / VIS · Cenários noturnos.** A rodada de teste deixou de fora noite clara, noite com chuva e noite com tempestade. Incluir os três cenários na próxima conferência.
- **HUB / AMB · Fluidez.** Houve um breve engasgo ao transitar entre as alas. Reproduzir no virtual, identificar em que momento ocorre e conferir novamente após o ajuste.


### Revisão do Panorama e noites de teste

No Android, a opção Panorama do Hub pede orientação horizontal. Focar área ou abrir um destino pede retrato. O menu Opções mantém a orientação do Hub enquanto está aberto. Em Opções, o botão Horário do Hub passa por noite clara, noite com chuva e noite com tempestade antes de voltar ao relógio local. No Hub 3D, os três estados têm precipitação distinta. No Hub 2D, chuva e tempestade à noite compartilham a ilustração disponível. O engasgo entre alas continua na fila de AMB.

**Aceite da r18 no Pixel 7 virtual.** O usuário testou e aprovou o Panorama e as opções de horário do Hub. A fluidez entre alas segue na fila de AMB.
