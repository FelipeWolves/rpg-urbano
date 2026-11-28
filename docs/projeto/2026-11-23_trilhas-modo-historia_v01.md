> As seis capas recebidas e a proposta de seleção por livro estão no [acervo de capas literárias](2026-11-28_capas-literarias_v01.md).

# Modo História — trilhas orientadas a dados

Diretriz de design de 23/11/2026. O piloto de QA está descrito no [roteiro de Último Embarque](2026-11-28_historia-qa-e-aut13_v01.md). A rota do Trem Regional / Metropolitano permanece como acesso futuro de produção. As [diretrizes LOBO](2026-11-23_diretrizes-desenvolvimento-lobo_v01.md) concentram o mapa de telas e modos, e a [política oficial](POLITICA-VERSIONAMENTO.md) define as fases, o acesso e os saves.

## Contrato proposto

O motor deve renderizar histórias curtas, médias e longas a partir de dados. JSON, DataTable e structs C++ são opções para definir no contrato de Campanha. Capítulos novos devem ser configuráveis sem lógica específica por capítulo.

| Nível | Dados |
|---|---|
| Livro | BookId para livro ou arco |
| História | StoryId, Title e MapBackgroundAsset para o fundo do mapa 2D |
| Parte | PartIndex e PartTitle opcionais para histórias longas |
| Linha narrativa | NarrativeLine com Luminosa, Crepuscular ou Sombria |

Cada linha declara Nodes[]. Cada nó tem NodeId, NodeType (Dialogue, Combat, Hybrid ou Boss), Position2D (X e Y normalizados de 0 a 1), NextNodeIds[], EncounterId, DialogueId, StarsEarned (0 a 3) e MilestoneRewards[]. O contrato de Campanha deve explicitar os campos aplicáveis a cada tipo e separar estrelas obtidas pelo jogador da definição do nó.

## Catálogo de livros e progresso por capítulo

| Livro | Estado | Contos agrupados | Entradas contando partes e cenas | Com 2 partes | Com 3 partes ou cenas | Com 4 partes |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 1 | Fechado | 18 | 22 | 0 | 2 | 0 |
| 2 | Fechado | 16 | 22 | 3 | 0 | 1 |
| 3 | Fechado | 9 | 15 | 2 | 2 | 0 |
| 4 | Fechado | 12 | 20 | 1 | 0 | 2 |
| 5 | Em andamento | A definir | A definir | A definir | A definir | A definir |

Os quatro livros fechados têm **55 títulos de contos** e **79 entradas** ao contar separadamente as partes e cenas de cada conto dividido. Um conto agrupado corresponde a um capítulo. Cada capítulo terá sua própria lista de fases jogáveis. A lista de títulos e divisões já está no catálogo C++. A contagem de 20 entradas do Livro 4 inclui os dois segmentos listados sob Perseguição. A coluna de partes mantém a divisão formal já informada para o livro. A classificação desses dois segmentos fica em aberto. Os nomes de partes e cenas ainda ausentes e a divisão em fases aguardam o roteiro.

O progresso do capítulo é a quantidade de fases distintas concluídas dividida pela quantidade de fases definidas, vezes 100. Exemplo: 3 de 5 fases = 60%; o capítulo fica completo ao concluir 5 de 5. Repetições e estrelas não aumentam a contagem. O percentual de um capítulo ainda sem fases fica indefinido.

> **Estante de História em QA.** No RpgEngineProbe, abra **Terminal → Trem Regional → História (QA)**. Para diagnóstico, `-StoryQA` com **F3** continua disponível. A estante exibe as capas do autor dos cinco livros. Os quatro volumes fechados abrem as respectivas listas de contos, e o Volume 5 aparece como **Em andamento**. A ficha de cada conto lista as divisões recebidas e mostra **Nome a definir** nas lacunas. O Trem Regional é o acesso às fases jogáveis dos contos. As fases oficiais ainda aguardam adaptação e aparecem como **Fases a definir**. O encontro disponível neste recorte é o piloto Último Embarque.

> **Roteiro em jogo.** Conferir as cinco capas em janela larga e estreita, avançar e voltar na lista de contos, abrir uma ficha com divisões sem nome e retornar à mesma página. Na estante, abrir **Último Embarque (QA)**, completar uma fase e voltar para conferir o contador da linha ativa. O Volume 1 oferece Capas (QA) para testar desbloqueio e seleção da edição física. Consulte o [roteiro das capas](2026-11-28_capas-literarias_v01.md).

## Interface e navegação

- Traçar conexões luminosas a partir de NextNodeIds[] e trocar a cor e os nós visíveis conforme a linha ativa.
- Permitir deslocamento suave em mapas extensos e centralizar no próximo nó desbloqueado, respeitando Movimento Reduzido.
- Exibir seletores de linha e dificuldade no topo. Mostrar nós bloqueados, disponíveis e concluídos com estrelas. Exibir progresso por estrelas e marcos resgatáveis no rodapé.

## Obtenção de personagens e fases canônicas

Ao menos os quatro primeiros personagens devem ser obtidos pela conclusão de histórias específicas. O mesmo fluxo é preferencial para personagens recorrentes. Eventos canônicos desbloqueiam a fase correspondente do personagem. Os dados do elenco devem comportar personagens de outros mundos e futuras colaborações.

## Piloto futuro e aceite

Um capítulo de demonstração com 6 a 8 nós, cobrindo diálogo, combate, híbrido e chefe, com suporte a partes e variação de linha. Reusar o combate atual e o save isolado de QA.

Ao executar, verificar a troca entre linhas, o deslocamento e a centralização, os estados dos nós, a persistência de estrelas e o resgate de marcos. Confirmar que uma alteração nos dados modifica a trilha sem exigir código novo e que o save de QA fica isolado.
