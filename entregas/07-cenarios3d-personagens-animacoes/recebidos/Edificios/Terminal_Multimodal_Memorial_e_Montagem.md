# Terminal Multimodal da Cidade
## Memorial conceitual e diretrizes de montagem modular — v0.1

**Projeto:** Livros do Lobo / Mundus Lupis Disco  
**Data:** 30/12/2026  
**Estado:** concepção para blockout 3D, não projeto executivo.

Este registro consolida as decisões autorais tomadas nesta conversa. As distribuições das pranchas são **propostas de implantação**, não aceites de dimensões internas, engenharia, capacidade ou malhas definitivas. Não altera o repositório do jogo nem substitui validação no editor.

## 1. Identidade arquitetônica

Grande complexo intermodal cuja escala comunica a dimensão da Cidade. Estação terminal para trens convencionais, monotrilho e metrô; o terminal municipal de ônibus é externo, coberto e conectado pelo fundo do edifício.

- Estética: estrutura clássica, sóbria, segmentada e monumental, com pilares, vidro contemporâneo, madeira nobre nas laterais, metal e pedra. Fachadas anterior e posterior na mesma linguagem.
- Vidro frontal, traseiro e lateral permite iluminação natural transversal, além de claraboias planas. Sem abóbada.
- Varandas externas segmentadas, acessíveis, com parapeito e vistas; não uma varanda única.
- Átrio amplo central, lateralmente delimitado pelos mezaninos, com vegetação planejada, caminhos e permanência. Preservar corredor direto e desimpedido da praça ao terminal de ônibus.
- Jardim suspenso ocupando praticamente toda a cobertura, com caminhos geométricos, vegetação planejada, descanso e iluminação natural para o interior.
- Iluminação noturna predominantemente fria/contemporânea, com luz quente seletiva em madeira, comércio e áreas de acolhimento.
- Paleta **Clássico Sóbrio**. Amostras propostas para testes: pedra #A6A8AA; madeira #624631; vidro #63849B; metal #BFC7CE; sombra azul #0B1729; vegetação #54734B. Não são aprovação final de materiais.
- Ornamento: **usar o símbolo oficial do jogo fornecido pelo autor**, sem redesenhar signos arbitrariamente: medalhão metálico na fachada, mosaico de pedra/metal no piso e elemento ornamental de vidro na cobertura. Os três usos foram aprovados; dimensões e posições exatas serão testadas.

## 2. Escala de referência e cotas

Envelope inicial: **250 m × 110 m**, 27.500 m² de projeção máxima; +35 m acima do térreo e −16 m abaixo, total vertical 51 m. Não equivale à área construída real, pois há vazios, jardins e áreas abertas.

Unreal: 1 m = 100 cm. Origem proposta no centro da fachada frontal ao nível térreo: X lateral (−12500 a +12500 cm), Y profundidade (0 a 11000 cm), Z cota (−1600 a +3500 cm). Frente = Y 0, fundos = Y 11000. Cotas conceituais entre níveis; espessuras de laje, pé-direito líquido, vigas, instalações e folgas serão definidos. Não tratar a altura nominal como altura livre.

| Nível | Base (m) | Limite (m) | Faixa (m) | Base Unreal (cm) |
|---|---:|---:|---:|---:|
| Jardim suspenso | +30 | +35 | 5 | +3000 |
| Monotrilho | +21 | +30 | 9 | +2100 |
| Trens convencionais | +11 | +21 | 10 | +1100 |
| Térreo / saguão | 0 | +11 | 11 | 0 |
| Mezanino subterrâneo | −7 | 0 | 7 | −700 |
| Metrô | −16 | −7 | 9 | −1600 |

O limite +35 m é o envelope conceitual do jardim, incluindo vegetação e elementos leves; não implica uma caixa fechada de 5 m. A biblioteca existente não tem escala comparativa validada. Confirmar altura e posição no hub em testes de câmera.

## 3. Organização espacial

**Orientação:** olhando a estação da praça frontal, terminal de ônibus ao fundo. Esquerda e direita seguem esse ponto de vista. Nas plantas, fundos no topo e frente embaixo.

| | Lado esquerdo | Centro | Lado direito |
|---|---|---|---|
| Fundo | Monotrilho terminal | Eixo do saguão | Circulação vertical |
| Frente | Circulação vertical | Eixo do saguão | Trens convencionais terminal |

A matriz representa **âncoras funcionais**, não quadrantes estanques. Uma plataforma de 180–210 m não cabe confinada ao quadrante direito. Proposta: estender a faixa ferroviária convencional em largura pelo nível +11 m, reservando o vazio do átrio na faixa central/posterior. O eixo público permanece contínuo no térreo sob a estrutura elevada. As linhas do monotrilho e dos trens saem por lados opostos e nunca se fundem. O metrô possui infraestrutura subterrânea própria.

### 3.1 Térreo — 0 m
- Entrada ampla pela praça, atravessando um grande saguão até a saída traseira, diretamente para o terminal municipal de ônibus coberto.
- Eixo livre (sem catracas ou bloqueios); ilhas de vegetação e permanência laterais à passagem.
- Comércio em volumes simples fechados, acessíveis pelo saguão.
- Núcleos de escadas fixas, rolantes e elevadores nos lados, conectando mezaninos superiores. Entrada do metrô parte do térreo, por circulação dedicada.
- Mosaico institucional proposto em área lateral do átrio.

### 3.2 Trens convencionais — +11 m
- Estação terminal regional/metropolitana: duas vias paralelas, duas plataformas laterais externas às vias, **sem plataforma central**, até duas composições.
- Trilhos chegam e saem pelo lado direito, sobre viaduto com áreas urbanas utilizáveis abaixo.
- Bilheteria própria antes das catracas; acesso às plataformas, mezanino público livre.
- Composições quase integralmente internas; eventualmente apenas a cabine na extremidade de saída fica aparente fora (não um carro completo).
- Referência inicial: 8 carros, comprimento hipotético de 170–200 m; faixa reservada ~210 m. Validar modelo definitivo, folgas e fim de via.

### 3.3 Monotrilho — +21 m
- Uma via/viga, uma composição por vez, duas plataformas laterais, terminal. Composição inteira interna quando estacionada.
- Saída pelo lado esquerdo, oposta ao viaduto convencional. Viga elevada com referência visual ao monotrilho de São Paulo; pilares intercalados com árvores altas.
- Trajeto atrás da biblioteca, composição discreta acima do telhado. Validar ao colocar ambos os modelos no hub.
- Bilheteria própria, catracas próximas à plataforma.
- Reserva inicial ~70–75 m para trem hipotético ~60 m. Validar com asset definitivo.

### 3.4 Jardim suspenso — +30 m
- Cobertura predominantemente ajardinada, caminhos geométricos, canteiros planejados, varandas segmentadas, descanso e comércio discreto.
- Claraboias planas, alinhadas com o átrio; sem cúpula. Impermeabilização e drenagem apenas como linguagem visual nesta fase.
- Claraboia ornamental com o símbolo oficial; alinhamento com mosaico é sugestão, não requisito.

### 3.5 Mezanino subterrâneo — −7 m
- Entrada a partir do térreo, circulação dedicada e conexão acessível até a plataforma.
- Bilheteria, controles e distribuição **somente do metrô**. Não centralizar bilheterias de outros modais.
- Predominantemente arquitetônico; comércio eventual não é requisito.

### 3.6 Metrô — −16 m
- Estação terminal: plataforma central (ilha), duas vias laterais, duas faces de embarque.
- Acesso à ilha pelo mezanino subterrâneo com escadas, rolantes e elevador. Sem entrada direta dos níveis superiores por fora do saguão.
- Não prever lojas na plataforma. Sentido do túnel e geometria de reversão pendentes; planta mostra orientação horizontal e fim de linha apenas como proposta.
- Reserva ~140 m para trem hipotético de 6 carros e ~130 m. Validar asset definitivo.

## 4. Montagem modular para Unreal

Estratégia: **blockout antes do HD**, mesmo que o asset final de referência seja HD. HD pode ser testado posteriormente, antes de Smart/retopologia. Não é necessário gerar um terminal monolítico para validar escala.

### 4.1 Famílias de módulos sugeridas
| Prefixo | Conteúdo |
|---|---|
| SM_TM_Shell_* | Pilares clássicos, vigas, vidro, madeira, fachadas, segmentos de varanda |
| SM_TM_Levels_* | Lajes laterais, bordas de mezanino, guarda-corpos, forros, shafts |
| SM_TM_Transit_Rail_* | Plataformas laterais, trilhos convencionais, para-choques, viaduto, pilares |
| SM_TM_Transit_Mono_* | Viga, pilares, plataformas laterais e término |
| SM_TM_Transit_Metro_* | Túneis, vias laterais, plataforma ilha, paredes |
| SM_TM_Vertical_* | Escadas, rolantes, elevadores, bilheterias, catracas |
| SM_TM_Park_* | Canteiros, pisos, vegetação, claraboias, mobiliário |
| SM_TM_Emblem_* | Medalhão, mosaico e ornamento de vidro, derivados do arquivo oficial |
| SM_TM_BusLink_* | Portal traseiro, conexão coberta; terminal externo separado |

Blueprints sugeridos: BP_TM_Terminal, BP_TM_Elevator, BP_TM_Escalator, BP_TM_TicketGate, BP_TM_TrainStop. Adequar nomes ao contrato real do repositório, que não foi acessado nem alterado.

### 4.2 Regras de produção
1. Construir volumes simples em unidades reais e cotas fixas; grade de 100 cm como ponto de partida, módulos arquitetônicos múltiplos (ex.: 5 m/10 m) onde couberem. Não forçar encaixe nos trilhos.
2. Pivôs consistentes: base/encaixe, origem local estável, orientação explícita; modularizar fachadas em vãos repetíveis e peças de canto.
3. Separar geometria visível, colisão simplificada, elementos interativos e ornamentação. Evitar colisão complexa indiscriminada e blocos únicos gigantes.
4. Separar estações e cobertura em grupos de visibilidade/streaming após medir; instanciar elementos repetidos quando apropriado.
5. HD/Tripo: importar cópia de teste, registrar unidades, triângulos, materiais, UVs, colisão e memória. Preservar original e comparar qualidade/performance antes de Smart. Separar vidros, madeira, plantas e ornamentos do shell. Não embutir símbolo oficial em texturas geradas sem conferir fidelidade.
6. Avaliar LODs ou outra técnica de redução, occlusion/culling, instâncias e texturas em Windows e Android; não presumir que o mesmo recurso de renderização desktop esteja habilitado no mobile.
7. Interação: testar rotas de pedestre, NavMesh, conexões, bilhetes por estação, câmera e colisões. Comportamento de trem/elevador/rolante pertence à lógica do jogo, não ao modelo estático.

### 4.3 Sequência recomendada
| Etapa | Entrega verificável |
|---|---|
| 01 | Envelope 250 × 110 × 35 m e subsolo até −16 m; origem, cotas e biblioteca no contexto |
| 02 | Eixo praça–ônibus contínuo; átrio, vazios, mezaninos e circulação |
| 03 | Volumes de composições; vias, plataformas, fins de linha, viadutos separados e relação com biblioteca |
| 04 | Fachadas, varandas, cobertura e jardim; Clássico Sóbrio |
| 05 | Bilheterias/gates próprios, escadas, elevadores, conexões de jogo |
| 06 | Ornamentos, iluminação, arte HD, otimização e testes Windows/Android |

## 5. Critérios de aceite e pendências

**Consolidado:** seis alturas; escala inicial; modais separados; configurações de plataformas; praça–ônibus; jardim; fachadas segmentadas, arquitetura e ornamentos; modularidade.

**Propostas a validar:** posições métricas exatas, larguras de plataformas e vias, espessuras de lajes, dimensões e folgas de veículos, reversão, sentido de túnel, vista da biblioteca, posições dos ornamentos, grade de módulos, dimensões de comércio e áreas técnicas. As pranchas mostram uma solução possível para acolher a composição convencional longa sem bloquear o térreo.

**Testes mínimos:** percorrer praça–ônibus; chegar a cada modal e às catracas próprias; verificar duas vias dos sistemas previstos e monotrilho de via única; alinhar plataformas e composições; checar vista externa e biblioteca; medir memória/FPS, colisões, transparências e iluminação em Windows/Android.

Projeto ficcional para videogame: os desenhos não certificam engenharia estrutural, circulação ferroviária, acessibilidade normativa, evacuação ou segurança de estação real. No jogo, acessibilidade funcional e legibilidade deverão ser testadas com personagens, câmera e controles.
