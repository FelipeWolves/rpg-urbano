# Prioridade 2 · Experiência de jogo

<!-- LOBO:resumo -->
> Revisão documental 31/12/2026 · Medição de 21/12/2026 · **Demo estimada em [58,02%](PROGRESSO-GERAL.md)** · r18 candidata à Alfa.
> [P1](PRIORIDADE-1.md) com 6/6 ajustes locais entregues e retestes pendentes. [P2](PRIORIDADE-2.md) com 0/13 concluídas. **P2-10 · Exploração e câmeras (Em curso)**.
> P2 · 9 em validação, 1 em curso, 3 planejadas e 0 bloqueadas. [Verificações abertas](VALIDACOES-P1-P2.md) · Windows 28, Pixel 19, S23 20. [Entregas](../../CHANGELOG.md)
<!-- /LOBO:resumo -->

[Validações do jogador](VALIDACOES-P1-P2.md) · [Windows](VALIDACOES-P1-P2.md#windows) · [Android virtual](VALIDACOES-P1-P2.md#android-virtual--pixel-7) · [S23 Ultra](VALIDACOES-P1-P2.md#samsung-galaxy-s23-ultra)

## Preparação transversal antes da retomada

Primeira versão da [triagem incremental](../../scripts/README.md#impacto-incremental) disponível. Dez testes locais passaram, incluindo céu isolado, esqueleto compartilhado e troca de engine. Conferir a revisão realmente carregada em cada ensaio conforme a [política incremental](POLITICA-VERSIONAMENTO.md#validação-incremental-por-impacto). Exigir justificativa para reaproveitamento e revisão em caso de incerteza. Não alterar aceites automaticamente. A [checagem semanal do Doty](../regulatorio/REVISAO-SEMANAL.md) complementa a fila sem mudar a medição.

## Como iniciar

Abrir uma frente por vez. Consultar o [plano por tamanho](PLANO-PRIORIDADES.md#plano-de-execução) e a [lista de validações por tópico](VALIDACOES-P1-P2.md#consulta-por-tópico). Registrar o cenário reproduzível e reaproveitar a evidência válida antes de desenvolver. Se a funcionalidade já existe, verificar a apresentação e corrigir apenas as lacunas. Ao depender de material externo, registrar o bloqueio e avançar para a próxima frente independente. As siglas indicam os responsáveis técnicos, não percentuais adicionais.

A fila abaixo é a fonte da ordem de execução. Cada linha exige evidência vinculada à versão, formato de tela e ambiente. Estados permitidos em ordem de trabalho são `Planejado`, `Em curso`, `Em validação` e `Concluído`. Usar `Bloqueado` quando houver impedimento real. Só marcar conclusão com o critério atendido e uma referência na última coluna. Registrar separadamente aceite do jogador e verificação técnica.

## Fila de execução

| ID | Bloco | Entrega | Estado | Esforço | Dependência ou limite | Critério de aceite | Evidência da P2 |
|---|---|---|---|---|---|---|---|
| P2-01 | VIS / ESC | Escudos e efeitos | Em validação | Médio | Reusar Standard e Silver e o painel existente. Não mudar fórmulas. | Aplicar, consumir, renovar e expirar. Conferir camadas, duração, valores, ícone em zero e leitura em retrato e paisagem. | [Ensaio no editor](#p2-01--escudos-e-efeitos) |
| P2-02 | VIS / HAB | Habilidades e alvos | Em validação | Médio | Aproveitar a inspeção da P2-01 e os kits atuais. | Conferir passivas, recargas, silêncio, troca de alvo, recusa de alvo inválido e consulta sem disparo. No Padrão preservar a ação direta. | [Ensaio no editor](#p2-02--habilidades-e-alvos) |
| P2-03 | VIS / ENG | Formações e acessibilidade | Em validação | Médio | Partir das quatro vistas e pontos fixos da P1. | Conferir duelo, grupo cheio e chefe, aliados, inimigos e alvo sem cortes. Testar áreas seguras, toque de 48×48 dp, contraste e Movimento Reduzido. | [Ensaio no editor](#p2-03--formações-e-acessibilidade) |
| P2-04 | SIS / CIC | Inventário, equipamento e progressão | Em validação | Grande | Usar o Selo da Tempestade e o save atual. A economia final depende de definição. | Mostrar origem e efeito, equipar e remover. Reabrir com 31 PV máximos quando equipado e um único selo após repetir 1-2. | [Ponte local](#p2-04a--obsidian) · [Persistência](#p2-04b--inventários-por-modo) · [Atributos](#p2-04c--equipamentos-e-atributos) · [Simulação](#p2-04d--simulação-de-combate) · [Evolução](#p2-04e--orçamento-por-evolução) · [Fichas](#p2-04f--identidade-entre-modos) · [Terminal](#p2-04g--hub-e-terminal) |
| P2-05 | PvE / ART | Primeiro ataque do Kouryshuu | Em validação | Grande | Conferir fonte editável e permissão de ensaio. Preservar a vitrine aprovada. | Articular cabeça, asas e cauda. Mostrar preparação, contato e retorno ao repouso sem alterar o instante de resolução do golpe. | [Diagnóstico](#p2-05a--diagnóstico-do-kouryshuu) |
| P2-06 | LAB-PVE / WAVE | Ondas, resultados e recompensas | Em validação | Médio | Laboratórios 01–06 existentes. Usar dados de teste até definir recompensas finais. | Conferir transições, contadores, 12 ações aceitas no encontro de pontuação, resultado, recibo sem duplicação e retorno ao Terminal. | [Automação](#p2-06a--laboratórios) |
| P2-07 | SEQ / PAR | Equipes e frentes | Em validação | Grande | Conferir a troca de equipe e os pulsos das três frentes no Monotrilho. | Identificar equipe ativa, troca, frente escolhida, PV global, efeito local ou global e resultado. Preservar os contadores. | [SEQ](#p2-07b--equipes-sequenciais) · [PAR](#p2-07c--três-frentes) |
| P2-08 | ART / AUT-13 | Movimentos compartilhados e personagens | Em validação | Grande | Mapear esqueletos compatíveis e preservar ajustes na reimportação. | Ensaiar corrida em outro rig, verificar pés, pulsos, roupa, apoio, retorno e enquadramento. Registrar exceções por personagem. | [Marcha no jogo](#p2-08o--marcha-no-jogo) |
| P2-09 | HUB / VIS | Cidade, materiais e iluminação | Em validação | Muito grande | Validar as seis frentes do Hub e comparar a [Biblioteca HD](#bib-hd-01--biblioteca) na etapa de integração. Manter Terminal 2D. | Comparar arquitetura, profundidade, materiais, cor, vida urbana e sinalização em Foco e Panorama, de dia e à noite. Medir fluidez por perfil. | [Prévia do Hub](#p2-09a--identidade-das-alas) |
| P2-10 | HUB / ENG | Exploração e câmeras | Em curso | Muito grande | [Navegação e exploração](#p2-10--controles-de-exploração), [Terminal em teste](#ter-hd-01--terminal-e-praça), HUB-MOB-01 e HUB-PC-01 a 03. Panorama inicial elevado e mirante móvel ficam para o futuro. | Testar aproximação suave por toque, exploração com Felipe no PC, vistas manuais, minimapa, seleção e retorno sem perder o destino. | [Zoom](#p2-10a--zoom-no-hub-3d), [percurso](#p2-10b--percurso-na-praça), [câmera](#p2-10c--câmera-de-acompanhamento) · [teclado](#p2-10d--teclado-na-praça) · [entradas](#p2-10e--entradas-da-praça) e [vistas](#p2-10f--vistas-e-minimapa) |
| P2-11 | EXP / CIC | A Bola Perdida, cenas 03–10 | Planejado | Por cena | O jogador define roteiro, nós, artes e recompensas por cena. Publicação de teste não fecha conteúdo autoral. | Conferir diálogo, entrada por toque, batalha quando prevista, conclusão, desbloqueio e retomada após reabrir sem regredir 1-1 e 1-2. | — |
| P2-12 | FUN / ENG | Editores de fases, personagens e chefes | Planejado | Grande | Aproveitar o ciclo local de edição já testado. Definir o catálogo a ampliar. | Editar, validar, salvar, reabrir e testar equipe e fase. Separar rascunho local da configuração comum da vitrine. | — |
| P2-13 | AUD / AUT-10 / AUT-11 | Abertura e mixagem | Planejado | Médio | Aproveitar vídeos e sons locais. Conferir direitos antes da distribuição. | Verificar emendas, pulo, retorno, pausa, canais em 0/50/100%, impactos e retomada sem salto de volume nos dois formatos. | — |

## P2-01 · Escudos e efeitos

**21/12/2026 · Windows, editor UE 5.8, trabalho local sobre a base `474aa90`.** A r18 permanece a última candidata empacotada. As fórmulas de combate estão preservadas. A faixa azul do escudo padrão aparece antes da prateada e ambas se limitam à vida preenchida. O painel informa a proteção total, os pontos por camada e a duração em turnos do portador. Ao zerar uma camada, saem a faixa e o ícone correspondentes.

- **Verificação técnica** · 74 grupos em sete suítes C++ aprovados com [`-Escudos`](../../scripts/README.md#escudos-da-arena--p2-01). Os [17 casos da inspeção](AUT-05-INSPECAO.md#casos-disponíveis) incluem aplicação, consumo, renovação, expiração e morte. Com 100/200 PV, A2 recebe 10 + 150. Um golpe de 18 deixa 142 prateados e mantém os 100 PV. A renovação volta a 160. Depois de dois turnos naturais de A2 sobram 10 do padrão por um turno.
- **Editor** · Inspeção no perfil Padrão, com marcadores de teste. Conferidos arena e detalhes de `ShieldLayers` em retrato (450 × 800) e paisagem (1024 × 576). Em retrato, `ShieldSilver`, `ShieldSilverExpired` e `ShieldExhausted` mostraram, respectivamente, só o ícone prateado, só o padrão e nenhum. A indicação por cor é pequena em barras curtas. O painel é a referência para os valores exatos. Falta conferir o HUD do Clássico e a faixa do chefe em combate jogável.
- **Aceite pendente** · Conferir a leitura nas barras menores e no painel, inclusive no aparelho físico quando houver pacote autorizado. Os casos 14 a 17 podem ser vistos sem jogar a batalha inteira. Para o zero, usar `ShieldExhausted` e `ShieldExpired`. A aprovação visual do jogador continua separada da verificação técnica.

## P2-02 · Habilidades e alvos

**21/12/2026 · Base local `2476b8f` · Windows, editor UE 5.8.** No Padrão, segure uma habilidade por meio segundo para consultar. Um toque na passiva ou na habilidade indisponível também abre os detalhes. A restrição da primeira lição do tutorial continua valendo. Uma habilidade pronta age diretamente se o alvo marcado for válido. Uma habilidade de uso próprio usa o lançador. Para um ataque com vários alvos possíveis, sem marca prévia, escolha o inimigo depois da habilidade.

- **Verificação técnica** · 89 grupos em dez suítes C++ passaram com [`-Habilidades`](../../scripts/README.md#habilidades-e-alvos--p2-02). Incluem recusa de alvo derrotado seguida de escolha válida no mesmo turno, aliados vivos, alvo próprio, ataque em área e distinção entre a Vigília do Felipe e um escudo de abertura.
- **Editor** · Ensaio do Padrão com marcadores de laboratório e entradas simuladas em 450 × 800 e 1024 × 576. Conferidos consulta da passiva, gesto prolongado sem disparo, recusa de aliado para o ataque básico, ação com a habilidade primeiro, troca de B1 para B2 e ação direta. Durante a consulta o adversário aguardou. Após fechar, retomou com a pausa prevista de 0,5 s. A condição de PV, a recarga e o silêncio aparecem na tela. A velocidade dos participantes e a aplicação do silêncio são específicas do ensaio isolado.
- **Aceite pendente** · Validar com os personagens no jogo, inclusive leitura, paginação, ícones e gesto no Galaxy S23 Ultra quando houver pacote autorizado. A r18 não contém estas mudanças.

## P2-03 · Formações e acessibilidade

**21/12/2026 · Base local `c10d898` · Windows, editor UE 5.8.** O enquadramento considera a altura disponível acima dos comandos sem mudar os pontos no chão. Desenho e toque compartilham margens e escala. O Clássico reserva 48 unidades por linha e redistribui comandos em duas colunas quando falta altura no retrato. Itens abre a consulta da bolsa. O uso de consumíveis continua fora deste ajuste.

- **Testes locais** · [69 grupos em oito suítes](../../scripts/README.md#formações-e-acessibilidade--p2-03), incluindo conversão entre tela e toque, projeção e comandos com e sem Especial. No editor, 450 × 800, 360 × 772 e 1024 × 576.
- **Padrão** · A primeira medição detectou invasão do rodapé e toques desviados pelas barras vizinhas em 5 × 5. A margem adicional de toque só vale quando a seleção não atingiu um corpo ou barra visível. Foram conferidos 1 × 1, 2 × 1, 3 × 3, 5 × 5, 1 × 5 e 5 × 1 com marcadores, contraste alto, Movimento Reduzido e margens simuladas de 8 nas laterais, 28 no topo e 20 na base. Na rodada final, 18 capturas e 198 verificações de centro (99 corpos e 99 barras) sem erro de alvo, com as áreas dos corpos dentro dos limites medidos.
- **Clássico** · No Lab-Exp, quatro vistas, alvo, avanço, retorno, duelo, quatro e cinco por lado e chefe grande. Os ensaios com e sem Movimento Reduzido confirmaram a abertura de Itens, o retorno ao ponto de origem e a ausência de avanço na opção reduzida. Os modelos de ensaio permanecem restritos a testes internos. Nenhuma nova aprovação de distribuição.
- **Falta o aceite do jogador** · [Lista por ambiente](VALIDACOES-P1-P2.md#p2). Conferir silhuetas, identificação das equipes, alvo, leitura, recortes e toque real de 48 × 48 dp. As caixas projetadas aproximam o corpo. Não verificam todos os pixels de asas, armas e roupas. A escala do Android usa a densidade informada pelo aparelho quando disponível e requer teste em pacote autorizado. A r18 é anterior a esta revisão.

## P2-04A · Obsidian

**29/12/2026 · Atualização da ponte.** [Central, opção O](../../scripts/README.md#itens-do-obsidian). Primeiro inventário do banco atual com 77 notas, 64 em Ambos e 13 no Clássico. Há 54 registros gerais e 23 vínculos com oito personagens sem ficha de nome correspondente. Nenhuma nota traz id_item. Os 25 conjuntos padrão permanecem sem associação comprovada. Revisar editorialmente antes de integrar ao jogo. Sem mudança de aceite, distribuição ou progresso.


Primeira etapa local após `23ead6c`. A [ponte de itens](../../scripts/README.md#itens-do-obsidian) valida as notas dedicadas, confere o vínculo com as fichas e identifica IDs existentes nos catálogos. Sete casos sintéticos passaram. A leitura do cofre encontrou seis fichas e nenhuma pasta Jogo/Itens. Falta conferir o primeiro item real, aprovar seu vínculo com o jogo e testar a leitura pelo inventário. O JSON de revisão não entra no pacote. Preservar o save e o efeito atual do Selo da Tempestade.

## P2-04B · Inventários por modo

21/12/2026 · Editor Windows sobre a base `23ead6c`. Registros separados por modo na pasta Tutorials. [Retorno de versão](POLITICA-VERSIONAMENTO.md#compatibilidade-dos-saves-e-retorno-de-versão) exige cópia anterior completa em perfil separado. O Padrão consulta o equipamento antigo apenas na ausência do novo arquivo e grava no formato novo ao alterar o equipamento. A conclusão da fase continua sendo a única fonte da posse do Selo. A mochila do Clássico abre em Itens para consulta. Não há concessão automática, consumo nem transferência de atributos.

[Ensaios locais](../../scripts/README.md#inventários-por-modo) · 30 grupos passaram após a revisão de compatibilidade, incluindo isolamento de quantidades, falhas de gravação e proteção de arquivo inválido. Em perfil isolado da Unreal, a etapa 1-2, o Selo equipado e os 31 PV foram recuperados em outro processo sem criar inventário clássico. Pendentes a conferência do jogador, repetição da vitória, remoção e retomada nos pacotes autorizados. A integração do catálogo e a apresentação dos equipamentos continuam na P2-04.

## P2-04C · Equipamentos e atributos

Editor Windows, base `23ead6c`. Equipe / Save → Catálogos de equipamentos mostra o modo, os atributos dos itens fixos do Clássico e os bônus e requisitos dos conjuntos do Padrão. As fichas do Atlas identificam o Padrão. A consulta usa os nomes locais em desenvolvimento e preserva o ID técnico. Um ID sem ficha no modo atual permanece sem bônus. O catálogo não concede itens.

O inventário do Padrão mostra a origem do Selo, os PV com e sem equipamento e a próxima tentativa de 1-2. A prévia usa os dados da fase. O Selo continua sendo o único equipamento funcional desta etapa. O inventário clássico segue em consulta. Ainda faltam aquisição, escolha e aplicação dos demais itens, além do balanceamento. Nenhum número dos catálogos foi aplicado ao combate nesta etapa.

[Ensaio de inventário](../../scripts/README.md#inventários-por-modo) · Em perfil isolado, duas sessões do editor confirmaram a reabertura com 31 PV e a leitura dos exemplos de teste nos dois modos. Falta o [aceite visual por ambiente](VALIDACOES-P1-P2.md#p2).

## P2-04 · Decisões de balanceamento

Complemento às Diretrizes Alinhadas de 21/12/2026, em entregas/00-entrada-geral/recebidos. O ensaio local da P2-04D está disponível. A aplicação dos valores ao jogo aguarda decisão.

- Passo da Garoa (SET_STD_4P_WIND) dá +25 SPD fixos no catálogo de teste do Padrão. Conferir a aplicação ao fechar quatro peças quando o sistema estiver integrado.
- Crescimento por modo continua candidato. Para simular com 400 PV no nível 1, usar provisoriamente n = nível − 1, Clássico = base × (1 + 0,10 × n), Padrão = base × 1,08ⁿ. Confirmar a origem da curva antes de fixá-la. Preservar o tutorial de 31 PV.
- A pressão do chefe é intencional. Com 400 PV, o quarto golpe de 110–120 é fatal sem mitigação. Pode-se reduzir a vida do chefe do exemplo para acomodar defesa e cura dentro de aproximadamente 15 turnos. Simular antes de escolher o valor. Não alterar Kouryshuu nem seus limites de laboratório com base neste exemplo.
- Clássico, preliminarmente, conta um turno por ação de personagem comandada pelo jogador e efetivamente executada, inclusive defesa. Navegação, seleção e tentativas recusadas não contam. Separar esta métrica dos relógios de ATB e efeitos.
- **Padrão · regra de contagem aprovada.** Cada ataque básico ou habilidade ativa executada no turno do personagem consome um turno. O turno extra concedido por habilidade também conta, em contador separado dos naturais. Classificar a ação uma única vez. Contra-ataques, assistências e efeitos passivos não consomem turno. Ações inimigas contam apenas para o lado inimigo.
- **Critério de contagem** · Em duelo e 3 contra 1, registrar ações por personagem e turnos naturais e extras por equipe. Um ataque natural seguido de habilidade em turno extra, assistência e contra-ataque deve registrar um turno natural e um extra para o atacante. As duas reações não acrescentam turnos. Não usar o total global de ações aceitas como equivalente a turnos do jogador.

## P2-04D · Simulação de combate

[Ensaio local](../../scripts/README.md#simulação-de-combate) concluído com 202 cenários de referência e 18 por fases no núcleo C++ e 37 grupos aprovados, incluindo as regressões de inventário. Padrão e Clássico usam seus relógios reais e dano fixo de laboratório. Nível 1 com 400 PV e ataque 70, bônus hipotético de 50 PV e 30 de ataque. Velocidades de teste 110 contra 100. O inimigo foca o primeiro aliado vivo. Com cura, cada aliado gasta uma ação para recuperar 250 PV quando chega a 200 ou menos, sem recarga ou custo de recurso.

- Comum com ataque 90 e equipamento nos aliados. 500 PV em duelo exigem 5 ações. 1.500 PV contra três exigem 15 ações da equipe, 5 por integrante.
- Chefe com ataque 115 e cura disponível. Em ambos os modos, 1.500 PV em duelo exigem 24 ações e 4.500 PV contra três exigem 51. Para 15 ações da equipe, o duelo comportou 1.000 PV (10 golpes e 5 curas) e o trio 1.400 PV (14 golpes e 1 cura).
- Busca em passos de 100 PV. Com ataque 110 os limites se repetem. Com 120, o duelo admite 900 PV em 14 ações e o trio mantém 1.400. Sem equipamento e sem cura, o quarto golpe derruba cada aliado nos três valores de ataque.
- Conferidos comando recusado, defesa clássica, turno extra por habilidade, contra-ataque sem consumo e curvas de PV nos níveis 1 e 3. A sequência controlada de ataque natural, habilidade extra, assistência e contra-ataque consome apenas dois turnos. A assistência usa um contexto derivado simulado. Revalidar quando uma habilidade real a disparar.

**P2-04D concluída no laboratório.** As fases mudam após a quinta e a décima ação aliada. O ataque do chefe passa de 110 para 115 e 120. O ensaio termina em vitória, derrota ou 15 ações aliadas. Cada aliado pode usar até cinco curas de 250 PV. No Clássico cada uma custa também 20 dos 100 SP iniciais. Os limites de uso são hipóteses locais.

| Formação | PV candidatos | Resultado nos dois modos com cura automática |
| --- | ---: | --- |
| Duelo | 1.000 | 10 ataques e 5 curas em 5 + 5 + 5 ações. Sem cura o aliado morre. Com quatro curas vence em 14 ações. |
| Trio | 1.400 | 14 ataques e 1 cura em 5 + 5 + 5 ações. Sem cura vence em 14 ações e pode vencer com 1.500 PV em 15 ações. |

Com 100 PV adicionais e a mesma estratégia automática de cinco cargas, restam 100 PV ao chefe na ação 15. A cura é opcional no trio. Conferir o ritmo em jogo antes de decidir se é necessário mais risco. Em ensaios isolados, o escudo padrão absorveu 4 de 110 pontos e a defesa clássica reduziu 110 para 55 e recuperou 15 SP. Uma tentativa sem SP suficiente preservou o estado. O balanceamento de produção, Kouryshuu, o tutorial e os saves reais permanecem inalterados.

## P2-04E · Orçamento por evolução

Ensaio de laboratório vinculado à seção 5 das Diretrizes Alinhadas. O [simulador](../../scripts/README.md#simulação-de-combate) separa a participação no orçamento total de cada forma dos atributos usados no duelo. Perder participação relativa ao evoluir não reduz os PV ou o ataque do personagem.

| Evolução do Padrão | Personagem | Equipamentos e sistemas | Ponto médio ensaiado |
| --- | --- | --- | --- |
| 1 | 65–70% | 30–35% | 67,5 / 32,5% |
| 2 | 60–65% | 35–40% | 62,5 / 37,5% |
| 3 | 55–60% | 40–45% | 57,5 / 42,5% |

A verificação cobre limites, pontos médios e rejeição de valores fora das faixas. Formas especiais continuam sem curva. A parcela disponível equivale ao personagem mais a fração obtida dos sistemas. Esse índice serve para planejar. Ainda falta medir quanto cada kit, conjunto ou sinergia realmente entrega.

**47 casos de progressão.** Níveis de amostra 1, 10, 30 e 60, sem fixar o nível máximo. Duelos contra inimigo comum, sem cura, com as velocidades e curvas candidatas da P2-04D. Ensaio separado com dois alvos verifica que a evolução 3 pode ampliar a cobertura mantendo o dano individual. Atingir dois alvos aumenta o dano total e requer avaliação de cadência e custo.

- Padrão · 36 casos, com 0%, 50% e 100% do bônus de referência. O ensaio escala os bônus iniciais de 50 PV e 30 de ataque pela mesma curva dos atributos. Com o bônus completo, os quatro níveis mantêm cinco ataques para vencer. Sem itens o personagem perde o duelo de ataques básicos. Rever a experiência inicial sem farm antes de aplicar a curva.
- Clássico · 8 controles com e sem a peça inicial fixa. A partir da amostra de nível 10, o bônus inicial de 30 de ataque não basta. Três peças alternativas de teste mantêm +50 PV e substituem o bônus de ataque por +57, +117 e +207 nos níveis 10, 30 e 60, respectivamente. São os mínimos para cinco golpes neste duelo. Nenhuma peça se valoriza automaticamente.
- O ensaio não altera o catálogo, o Selo, o combate jogável ou o progresso salvo. Os valores do laboratório não alimentam as fichas.

## P2-04F · Identidade entre modos

Atlas → personagem → Modo Padrão ou Modo Clássico. A escolha é de consulta e preserva a aparência selecionada. As versões compartilham a ficha do personagem. A consulta não troca o perfil de combate nem grava um inventário.

- Padrão · Coleção, relíquias e conjuntos. Felipe permite consultar os valores base do tutorial e do piloto. O Selo pertence ao tutorial. Gib, Igor e Michel usam os valores experimentais do elenco de teste. Jackky ainda não tem números no Padrão.
- Clássico · Memória, equipamentos fixos e escala própria com SP. Os dados são dos postos de treino do Lab-Exp, inclusive os adversários Michel e Jackky. Não representam fichas definitivas de campanha.
- [Validação por ambiente](VALIDACOES-P1-P2.md#p2) pendente. O [ensaio de inventário](../../scripts/README.md#inventários-por-modo) passou no editor Windows em perfil isolado. Confirmou os vínculos das cinco identidades nos dois modos, a ausência de atributos padrão de Jackky e a reabertura com o Selo equipado sem criar inventário clássico. O ensaio verifica os dados. Layout e interação ainda dependem de aceite visual.

## P2-04G · Hub e Terminal

- O Hub 3D é a entrada principal. O Hub 2D fica como referência de arte e contingência, acessível por “Ver Hub 2D” ou `-Hub2D`. A opção de voltar ao 3D continua disponível. Panorama e foco são controles de câmera distintos. Manter a alternativa até validar a fluidez no S23 Ultra.
- No 3D a câmera se aproxima do Terminal antes de liberar os bilhetes 2D. A aproximação leva cerca de 0,74 s em condições normais. Movimento Reduzido e o Hub 2D abrem a lista imediatamente. O laboratório independe da posição da câmera. A arena compartilhada e as regras dos modos permanecem intactas.
- Os controles ativos dos bilhetes, de paginação e de retorno usam no mínimo 48 unidades de tela por eixo nos formatos ensaiados. Quando a arte não comporta os alvos de toque, o Terminal usa a lista adaptável.
- [Ensaios locais](../../scripts/README.md#hub-e-terminal) aprovados em 13 grupos nativos e duas sessões do editor sem janela. A passagem de tempo foi simulada. Ainda faltam [aceite visual e verificação física](VALIDACOES-P1-P2.md#p2). A P2-04 está em validação nos três ambientes.

**Evolução posterior** · A aquisição e o uso dos demais equipamentos, a economia definitiva, a adoção das curvas de balanceamento e os atributos faltantes dos personagens seguem pendentes em escopo separado do aceite do Selo.

## P2-05A · Diagnóstico do Kouryshuu

**27/12/2026 · Ferramenta implementada, uma divergência de exportação.** [Executar o diagnóstico](../../scripts/README.md#diagnóstico-de-chefes). Inspeção técnica dos arquivos existentes, sem salvar a cena, gerar ativos ou iniciar animação. Não concede aceite de arte nem autorização de distribuição.

| Fonte | Resultado |
|---|---|
| Blender 5.3.1 | Quatro malhas, 22.039 triângulos, dois mapas de cor 4096 × 4096, sem esqueleto ou ações. Cabeça integrada ao corpo. Asas e cauda independentes. |
| Cópia anterior e FBX | As posições dos vértices da cauda no FBX correspondem à cópia anterior. O editável atual desloca a cauda em (+0,016604, −0,089271, +0,014622) nas coordenadas do Blender. As outras três peças não apresentaram divergência geométrica no ensaio. |
| Unreal | Os limites espaciais das quatro peças são compatíveis com o editável atual. A cauda difere do FBX. Materiais atribuídos, perfil oficial da vitrine preservado com campo de visão de 19°. Sem validação visual de câmera ou animação nesta etapa. |

**Fonte de trabalho** · Usar uma cópia de Kouryshuu_Asas_Cauda.blend. Preservar a pasta original. Evitar reimportar o FBX anterior. A próxima exportação deve ir para outra pasta e ser comparada com o editável antes de qualquer substituição. [Identificação das fontes](../regulatorio/AUTORIA.md#kouryshuu--comparação-das-fontes).

| Passo | Estado | Critério para avançar |
|---|---|---|
| 05A · Diagnóstico | Executado com alerta | Manter o aviso enquanto o FBX divergir. A cena atual usa a posição ajustada. |
| 05B · Rig | Ensaio local concluído com ressalva | Cópia v01 com 15 ossos e texturas incorporadas. Oito poses isoladas voltaram à base sem mover os pés. Conferir visualmente o vão entre espada e pata na 05C. |
| 05C · Repouso | Ensaio local concluído | Ciclo de 4 s a 30 fps. Peito, cabeça, asas e cauda em movimento. Pés fixos, emenda contínua e zero contatos inferiores nos 120 quadros e na repetição. Cauda_4 em −3° ± 0,45°. Extremos conferidos no Blender. Aceite artístico e integração pendentes. |
| 05D · Primeiro ataque | Ensaio local concluído | Garra livre, 18 ossos. Preparação no quadro 8, alcance máximo no 13 (0,4 s), retorno no 43. Repouso e ataque conferidos no mesmo editável após reabertura. [Repetir ensaio](../../scripts/README.md#primeiro-ataque-do-kouryshuu). Aceite visual pendente. |
| 05E · Integração | Em validação | [Ensaio no Editor](../../scripts/README.md#ensaio-da-garra-na-unreal) realizado em paisagem e retrato. Aguardando aceite artístico. |

**27/12/2026 · Windows, Editor 5.8.** A prévia do PvE por pontuação usa o rig apenas na batalha. Vitrine, Movimento Reduzido e pacotes permanecem estáticos. O ensaio descartou uma importação com escala incorreta. A versão atual mantém o nó de escala e duas cópias dos materiais com uso esquelético. Em 960 × 540 e 450 × 800 foram capturados repouso, preparação, impacto e retorno. A garra avançou 73,5 cm no eixo Y e retornou à posição inicial medida. Três rastros ligam a mão ao alvo real à distância. O quadro 13 acompanha a ação aceita sem controlar dano ou turno. Evidências locais em `build/qa-p2/rig/arena-419a123d` e `arena-7f1a8a71`. Sem aceite de aparelho ou distribuição.

## P2-06A · Laboratórios

A [rotina de regressão](../../scripts/README.md#regressão-p2-06) reúne Ritual, Ondas, Pontuação, Sobrevivência, Equipes Sequenciais e Três Frentes. Em 27/12/2026, os 65 grupos passaram nas cinco suítes locais. Ritual 12/12, Ondas e transições 13/13, Pontuação e Sobrevivência 13/13, Equipes Sequenciais 13/13 e Três Frentes 14/14. Evidência local em `build/qa-p2/pve06/resultado.json`.

Na Pontuação, `score_lab_definition` em `src/pve_visual.cpp` e `window` em `tests/scored_visual_tests.cpp` usam 12 ações aceitas no total, incluindo as do jogador. A regra permanece inalterada. Recompensas definitivas continuam fora do ensaio.

## P2-06B · Contadores e encerramento

Em `wave_phase_visual_tests.cpp`, a partida completa agora confere o consumo do orçamento de 200 ações a cada comando aceito e a única troca de onda, com reinício apenas do contador local. Em `scored_visual_tests.cpp`, a janela de 12 ações inclui os dois lados e proíbe recibo antecipado. Os dois casos ampliam grupos existentes. Os dois casos passaram na execução local, assim como as leituras repetidas sem duplicação de recibo e a nova tentativa. O ensaio de interface está registrado na P2-06C.

## P2-06C · Resultado e retorno

Em 27/12/2026, o [ensaio no Editor](../../scripts/README.md#resultado-e-retorno-dos-laboratórios) confirmou duas consultas com o mesmo recibo único por tentativa e o retorno à página 2 do Terminal. Pontuação em 960 × 540 encerrou com 12 ações e 13.750 pontos. Sobrevivência em 450 × 800 encerrou com três turnos naturais do chefe, oito ações e 11.000 pontos. As telas couberam em uma página. As faixas de itens continuam sem definição. Nenhum prêmio real é entregue.

Capturas locais em `build/qa-p2/pve06/Score-d664afb5/Saved/resultado.png` e `build/qa-p2/pve06/Survival-b27855b5/Saved/resultado.png`. A origem foi simulada e o comando de retorno foi chamado pelo ensaio. Restam navegação manual, conferência das demais modalidades no Editor e validação nos aparelhos após pacote autorizado.

## P2-07A · Equipes e frentes

A [conferência de evidências](../../scripts/README.md#equipes-e-frentes) reutilizou a regressão de 27/12/2026. Nenhum novo aceite visual.

- **SEQ · 13/13** — Trocas, esgotamento, vitória antecipada, fases, limites e reinício. A arena mostra equipe, janela local e ações globais. A troca anterior está nos detalhes. Ensaio de apresentação registrado na P2-07B.
- **PAR · 14/14** — PV compartilhados, rotação, frente eliminada, escopos e isolamento. Após SEQ, conferir na arena a distinção entre frente atuante, alvo local e especial global, além do resultado das três frentes.

## P2-07B · Equipes sequenciais

O HUD identifica equipe e integrante, destaca a troca e separa as ações da equipe do total do encontro. Os PV do chefe seguem entre equipes. O resultado informa o total e a última equipe, com fase apenas na variante correspondente.

[Ensaio do Editor](../../scripts/unreal/Testar-Equipes.ps1) no Windows aprovado em 960×540 com fases e 450×800 com kit fixo. Usando a primeira habilidade, os PV foram de 12.500 para 1.500, 500 e zero. Ações locais 0/0/0/1 e totais 0/4/8/9. Vitória antecipada, resultado e retorno à página 2 do Monotrilho. A automação entra direto na arena com modelos provisórios. Entrada manual, pacotes e aparelhos seguem pendentes.

## P2-07C · Três frentes

A arena identifica quem age e a frente aliada da vez, o último pulso do chefe e o próximo alvo local. Os PV são compartilhados. O resultado discrimina ações por frente, ações do chefe e quantas delas foram globais. Cada pulso global conta uma vez e mantém a ordem local.

[Ensaio do Editor](../../scripts/unreal/Testar-Frentes.ps1) em paisagem com ataques locais e retrato com especial global. Nos dois casos houve vitória em 67 ações (53 + 5 + 5 das frentes, 4 do chefe), abertura do resultado e retorno à terceira página do Monotrilho. Os dois pulsos globais no retrato preservaram a rotação local. Entrada direta na arena. A navegação manual e a validação em aparelhos permanecem na [lista de aceite](VALIDACOES-P1-P2.md). A regressão de 07A antecede as mudanças no HUD e precisa ser renovada antes de ser reutilizada.

## P2-08A · Mapa de esqueletos

[Leitura no Editor](../../scripts/unreal/Mapear-Rigs.ps1) de 28/12/2026 sobre 13 malhas e 18 clipes SK/AN de Characters. Só o Jovem Lobo usa diretamente o esqueleto da corrida compartilhada. Comparação por nomes sem distinção de caixa e vínculo de cada osso com seu pai.

| Malhas | Ossos | Decisão para a corrida |
| --- | ---: | --- |
| Jovem Lobo | 80 | Referência. Preservar a corrida estacionária do Atlas. |
| Jackky Smart e Igor Mestiço original | 80 | Mesmos nomes e pais, esqueletos distintos. Priorizar cópia de Jackky Smart para ensaio. Conferir pose, proporções, punhos, mãos, casaco e cauda. |
| IgorLivre | 6 | Versão da saudação no Atlas. Não substituir pelo Igor de 80 ossos. Requer novo rig para corrida completa. |
| Gib V2 e Jackky original | 65 | Mapear nomes antes de transferir. Preservar a passada e braços de Gib V2. |
| Gib original, Igor dálmata e Michel | 24 | Adaptação por cadeia. Igor e Michel já têm corrida própria. |
| Lobo Base, Piloto e Refino06 | 30 | Manter versões separadas e preservar corrida e ataque do Felipe. |
| Kouryshuu | 19 | Fora da transferência humanoide. |

## P2-08B · Ensaio isolado do Jackky Smart

[Ensaio no Blender](../../scripts/unreal/ensaiar-corrida.py) com LOD0 exportado do Editor e AN_LoboJovem_Run. A referência do Jackky tem antebraço dobrado. A adaptação parte do início de Agree, mantém os comprimentos do Jackky, ajusta braços, fixa a corrida no lugar e suaviza os pesos inferiores só na cópia. Nenhuma alteração nos ativos do jogo.

A primeira triagem da P1 não detectou a inversão de braço e mão apontada pelo usuário. A revisão distribui o giro pelo braço direito e verifica, dos dois lados, flexão do cotovelo, direção do indicador e polegar em relação ao mínimo e oposição entre braço e perna. As 33 amostras passaram na nova triagem e nas medidas de pele, punhos e mangas. Pico de alongamento de arestas de 4,19 cm na revisão. Pés alternados com altura corrigida pelo pé inferior em cada quadro. Margem estimada de 14,27 px pelo modelo de projeção da P1 em 512 px. O fechamento do ciclo é imposto e não comprova transição para repouso.

Na prancha, a barra do casaco acompanha demais as coxas e abre em ponta. Próximo passo é desacoplar a barra, revisar cauda e contato com as pernas, avaliar fluidez e retorno ao repouso antes de testar um clipe esquelético na Unreal. Prévia interna sem aceite visual ou liberação.

## P2-08C · Triagem de personagens

[Central · Personagens](../../scripts/README.md#movimentos-compartilhados) em 28/12/2026. Catálogo de 13 malhas, 5 perfis com 8 clipes e 566 poses, incluindo a corrida experimental do Jackky. Oito malhas têm só conferência estrutural. Controles sintéticos de inversão, passada, interseção e separação passaram. Resultado 2, revisão humana necessária.

- IgorLivre · saudação sem alerta entre mãos e corpo. Conferir acabamento dos bolsos separadamente.
- Gib V2 e Jackky Smart · contatos da mão esquerda na referência, ausentes nos quadros medidos. Kouryshuu · 36 pares na referência da cauda distal, nenhum durante garra e repouso. Preservar o alinhamento manual e verificar junto da espada, pata e acessórios.
- Jovem Lobo · inspecionar mão direita contra corpo no quadro 0 e orientação do polegar direito no 25. A projeção lateral isolada não comprova inversão.
- Nenhum triângulo de ligação ou peso misto pelos critérios das regiões medidas. Identificar bolsos, barra, corpo e acessórios fundidos com os mesmos pesos requer mapeamento adicional. Havendo união indevida, separar no editável, corrigir pesos, recompor faces e UVs e repetir a triagem. Não cortar costuras ou raízes intencionais.

Os alertas não revogam aceites anteriores nem autorizam integração. Seguem pendentes a revisão visual, a barra do Jackky e o retorno ao repouso.

### Investigação dos contatos da P2-08C

[Ensaio local](../../scripts/unreal/investigar-contatos.py) sobre os alertas de 28/12. Os nomes indicam ossos dominantes, não a identidade do material.

- Jovem Lobo · 56 pares de triângulos no quadro 0 entre base do polegar direito e região da coxa direita. Abertura de 3,5° isolada falhou na emenda simulada. A candidata de 6,5° no ombro, com queda suave em três amostras de cada ponta, passou nas 33 poses e em 49 interpolações locais de diagnóstico. O original apresentou contato em sete delas. A simulação interpola poses em espaço global e não reproduz necessariamente o playback da Unreal. Pendente aplicar numa cópia esquelética, conferir continuidade e margem no Atlas antes de integrar.
- Quadro 25 · projeção lateral normalizada do polegar de +0,039 para −0,010 e +0,056. Indicador continua positivo e a direção do polegar varia 7,6° na entrada e 9° na saída. Suspeita de projeção, sem comprovação de inversão. Manter alerta para revisão.
- Gib V2 · dedos esquerdos contra braço direito e tronco. Jackky Smart · pontas do médio e anelar esquerdos contra região das coxas. Kouryshuu · segmentos 5 a 7 contra região controlada por root, sem identificação inequívoca da peça. Contatos na malha de referência, ausentes nas poses amostradas dos clipes. Preservar fontes e alinhamento manual. Não separar ilhas com base nisso.

## P2-08D · Corrida e casaco

28/12/2026 · Editor Windows compilado. O Atlas e a arena usam a cópia AN_LoboJovem_Run_Ombro no Editor. Fora dele o caminho original foi preservado. 13 malhas e 19 clipes no levantamento atualizado. O relatório da P2-08C continua medindo a versão original.

- Jovem Lobo · ombro direito com afastamento máximo de 6,5° na emenda e segundo ajuste de 3° em torno de 24,5% da duração. Após recarregar a cópia, 257 poses avaliadas sem contato das mãos contra o restante do corpo nas regiões testadas. Margem projetada de 17,43 px. Persiste o sinal lateral do polegar nas amostras 195–201. Rever visualmente a emenda e o polegar no Editor. Revisão de entrada pendente.
- Jackky · ensaio Blender de corrida com barra curva, menor influência das coxas, cauda vinculada à pelve e antebraços afastados. Nas 33 amostras, a soma dos pares de triângulos em contato entre barra e regiões mapeadas das pernas e botas passou de 5.236 para zero. Sem contatos da barra com a cauda ou alertas nos pulsos em movimento. Na referência do ensaio há 81 pares mão/corpo. A curva é própria da corrida. Conferir fluidez, transição para repouso, textura e conversão para rig antes de integrar. Preservar gestos e modelo do Atlas.

## P2-08E · Continuidade e apoio nas corridas

Triagem local executada com `scripts/Central.ps1 Movimento`. As 33 poses por ciclo permitem comparar as duas versões do Jovem Lobo. A leitura de 257 poses da cópia do Editor é complementar.

- Gib V2 passou sem alerta nesse recorte.
- Jovem Lobo original e cópia do Editor apresentam 18 sinais cada. Na emenda, a mão esquerda varia 17,6 cm e o pé esquerdo 9 cm. Rever a repetição do ciclo antes de atribuir a causa ao ajuste do ombro. Os picos de aceleração na amostragem densa exigem conferir a interpolação.
- Jackky em ensaio local tem três alertas de velocidade na emenda e dois de apoio esquerdo, com resíduos de 23,2 e 13,3 cm. Conferir a passada em movimento antes da transferência. O ensaio não substitui a animação do Atlas.

## P2-08F · Proteção de reimportação

[Rotina local](../../scripts/README.md#proteção-antes-de-reimportar-personagens) implementada. Referência local `212e7158e3dae46c6bbe9f12` com 106 arquivos de Characters, zero divergências no projeto. Ensaio em duplicata detectou movimento alterado, textura ausente e arquivo novo. Controle sintético rejeitou cópia corrompida.

A conferência compara arquivos e preserva uma cópia. Uma reimportação real ainda exige conferir as diferenças e repetir a triagem visual e de movimento antes de promover a variante. Nenhum ativo modificado no projeto.

## P2-08G · Corrida entre hierarquias diferentes

[Ensaio interno reproduzível](../../scripts/README.md#transferência-de-corrida-entre-esqueletos) de Gib V2 (65 ossos) para Jovem Lobo (80). Preserva a referência do destino, transfere a direção dos segmentos, a flexão dos cotovelos e a passada, mantendo a pelve no ponto horizontal. A corrida existente do destino é descartada apenas na cópia em memória. Perfil específico desse par.

- Antes do ajuste, 53 pares de triângulos da mão esquerda contra o corpo em cada uma das poses 7 e 23. Com abertura de 5° no ombro esquerdo, nenhum contato nas regiões mapeadas das duas mãos em 33 poses e 96 interpolações locais. Sem alerta de orientação dos braços e dedos, alternância, emenda ou apoio nas 33 poses. Resíduo máximo estimado no apoio de 1,17 cm e margem projetada de 14,26 px em 512 px.
- Manter como ensaio isolado. A prancha cobre frente, perfil e costas nas poses 0, 4, 7 e 12. Rever em movimento o retorno ao repouso, o contato com o piso, a roupa e a leitura das asas antes de decidir sobre qualquer integração. Não há novo clipe no jogo. Os alertas da P2-08E nas outras versões seguem abertos.
- IgorLivre continua sem cadeia de pernas para essa transferência.

## P2-08H · Apoio e frenagem do Jackky

[Ensaio reproduzível](../../scripts/README.md#parada-do-jackky) em cópia da P2-08D. A corrida usa uma passada repetida com emenda local e fase de voo. Nas 33 poses, os cinco alertas da P2-08E caíram para zero e o maior resíduo estimado do antepé durante apoio caiu de 23,20 para 4,51 cm. O arquivo de origem da P2-08E permanece intacto.

- Parada de 24 intervalos (0,9375 s), a partir da emenda do ciclo até a pose inicial da concordância. Ajuste das pernas por cinemática inversa. Avanço acumulado com sola abaixo de 1 cm inferior a 0,04 cm por lado. Diferença final entre solas de 0,13 cm. A medida não exclui movimento lateral ou recuo.
- Sem alerta de pele, punhos e mangas ou contato nas regiões medidas entre mãos e corpo, barra e pernas ou barra e cauda nas poses animadas. Permanecem os 81 pares na referência da mão esquerda. A barra da corrida continua elevada quando o personagem para.
- O caimento de repouso foi tratado na cópia P2-08I. Rever a fluidez durante a reprodução e outras fases de saída. Validar o repouso real na Unreal. Sem alteração no Atlas ou aceite visual.

## P2-08I · Postura e caimento do Jackky

[Central · Postura](../../scripts/README.md#postura-e-casaco-do-jackky). Somente teste interno. A referência usada para parar deixava a palma direita invertida. A nova cópia orienta os dois braços pelo plano de flexão da corrida, preserva a cadeia dos dedos e distribui 15° no braço direito. O menor determinante de deformação local do cotovelo direito passou de 0,375 para 0,479, acima do limite de 0,40. A barra abre com o movimento e desce ao parar.

- 168 poses, incluindo extremos compartilhados, em repouso, corrida, caminhada e quatro transições. Sem alertas nas medidas de postura, punhos, mangas e contatos mapeados de mãos, pernas, barra e cauda. Nas oito emendas a diferença máxima de posição dos vértices foi inferior a 0,001 cm. Prévia Blender reaberta em lote e conferida em 11 quadros, incluindo ambos os retornos.
- Controles de palma invertida, giro abrupto, desvio do punho e membro preso. A posição global do personagem não deve mudar a avaliação. O teste original da mão direita continua como controle de regressão.
- A triagem geral de corrida sinalizou giros rápidos das mãos e orientação do polegar direito nas duas versões do Jovem Lobo. Rever os quadros no relatório Movimento, sem assumir inversão pela projeção. Gib V2 sem sinais adicionais.
- A P2-08J trata o apoio da caminhada e os pontos médios da prévia. A conversão e o ensaio na Unreal estão em K e L. Aceite visual pendente. O Atlas e os dois gestos continuam preservados.

## P2-08J · Apoio e poses intermediárias

- Jackky · [Central Postura](../../scripts/README.md#postura-e-casaco-do-jackky). A marcha usa cinemática inversa com apoios alternados, elevação do pé livre e abertura do painel esquerdo em função do avanço do joelho. O resíduo máximo estimado no ciclo regular caiu de 13,73 para 3,80 cm segundo o mesmo critério da P2-08E. A estimativa desconta a progressão longitudinal da caminhada no lugar.
- A prévia foi verificada nas 168 poses e em 161 pontos médios lineares. Sem interseções nas superfícies medidas de mãos, corpo, barra, pernas e cauda. Na marcha, a maior distância da sola de apoio ao chão no meio do intervalo foi de 0,112 cm. A medição intermediária não cobre o intervalo contínuo nem a interpolação da Unreal.
- Jovem Lobo · a Central Movimento mede o giro da mão em relação ao antebraço. Na amostragem de 33 poses do original, a mão direita atinge 1.013°/s na arena e 325°/s em relação ao antebraço. Na cópia com 257 poses, os picos são 1.142°/s e 603°/s. Picos em instantes e frequências diferentes não são diretamente comparáveis. A orientação da palma permaneceu positiva. Há sinais de projeção do polegar e giros rápidos para rever visualmente, sem inversão confirmada. Preservar o clipe atual.
- Manter o ensaio do Jackky separado até o aceite visual e a validação na Unreal. A referência P2-08I permanece na pasta anterior para comparação.

## P2-08K · Conversão local do Jackky

[Central Clipes](../../scripts/README.md#clipes-locais-do-jackky) separa os movimentos dos 80 ossos e o tecido em cinco formas com curvas normalizadas para 494 vértices. Sete clipes da prévia J, incluindo repouso, caminhada, corrida e respectivas entradas e saídas. Reconstrução do JSON em 168 poses, comparando os 27.370 vértices por pose com as chaves da prévia Blender. Diferença máxima de 0,000518 cm na malha e 0,000315 cm nas posições dos ossos.

O resultado mede fidelidade da conversão nos quadros amostrados. A etapa L confere a cópia no Editor. O aceite visual da prévia J segue pendente. Nenhuma substituição no Atlas.

## P2-08L · Jackky em projeto isolado

[Central Laboratorio](../../scripts/README.md#laboratório-do-jackky-na-unreal) cria um projeto temporário na UE 5.8 com cópias locais. A importação compara topologia, ordem dos vértices e pesos de origem. Aplica os pesos do ensaio, uma forma constante para a base e cinco formas animadas. Só a cópia usa limite de 0,00001 cm para preservar a menor forma. A taxa nativa da animação é mantida e Rate Scale preserva a duração efetiva, evitando reamostragem fracionária.

Em uma segunda sessão, a conferência verifica os 27.370 conjuntos de pesos, o material e a referência à textura, as seis formas e suas curvas, a duração efetiva e os 80 ossos, incluindo a escala da raiz. Nos sete clipes, compara 168 poses no espaço do componente e 161 pontos médios por interpolação local. Os limites técnicos e os valores máximos ficam em `retorno.json`. A comparação dos pontos médios usa a média das translações e escalas e a média normalizada de quaterniões de mesmo hemisfério.

Ensaio de 28/12/2026 aprovado nos limites técnicos. Pacote de clipes `d2db8686aa4c7ecc8d709a7dfb8c19a9d85d793c45ddded1f8de81e9c3aa91bc`. Na reabertura, desvios máximos de 0,00111 cm e 0,00164° nas poses, 0,000025 nos pesos e menos de 0,000001 nas curvas. A referência de reimportação `212e7158e3dae46c6bbe9f12` cobre 106 originais.

Pendente o aceite visual de mãos, pulsos, passada, retorno e tecido na prévia. A conferência sem renderização não mede a superfície final desenhada nem as transições entre clipes no jogo. Atlas, gestos e pacotes de distribuição permanecem intactos. Uso restrito a teste interno.

## P2-08M · Revisão visual do Jackky

Em 28/12/2026, [Central Marcha](../../scripts/README.md#pranchas-da-marcha-do-jackky) gerou 165 capturas de sete clipes em três ângulos no laboratório L. Na primeira tentativa havia imagens diferentes com a mesma postura. A rotina passou a reinicializar a animação na posição pedida e conferir o deslocamento dos ossos das mãos e pés e a silhueta. A cópia do material precisou de suporte a morph targets para exibir a textura.

As amostras mostram avanço alternado dos braços e pernas, elevação da barra na corrida e retorno ao repouso. Rever a faixa clara na dobra da manga direita do Jackky, à esquerda da imagem frontal, especialmente em Idle e Walk. Conferir a abertura dos dedos na corrida e o caimento lateral ao parar. As imagens não comprovam ausência de interpenetrações nem fluidez contínua. Aceite visual pendente antes de qualquer integração ao Atlas.

## P2-08N · Manga e dedos do Jackky

29/12/2026 · Laboratório isolado lab-20261229-143208 na UE 5.9. Mesma fonte da 5.8. A compilação do material exigiu renderização fora de tela em vez de NullRHI. Importação e releitura de 7 clipes, 168 poses e 161 pontos intermediários sem reprovação técnica. Marcha gerou 165 capturas em três vistas e duas de diagnóstico. Comparação com lab-20261228-144821 (UE 5.8), oito pixels claros na manga em ambas. Nos 165 pares de 640 × 640, a maior diferença absoluta média RGB por quadro foi 0,0052 em 255, ignorando pixels com soma RGB combinada inferior a 30. Isso mede a estabilidade entre versões, sem avaliar a naturalidade do movimento. A captura completa no mesmo laboratório produziu 504 imagens de 168 poses. Em dez emendas, incluindo os ciclos, de 0 a 19 das 76.800 amostras por emenda variaram mais de 0,1 em brilho (grade de 4 pixels nas três vistas). É uma triagem de saltos, sem medir naturalidade anatômica. A validação contínua passa para o jogo na etapa O.

28/12/2026 · Somente teste interno. Mesmas fontes da M. [Postura](../../scripts/README.md#postura-e-casaco-do-jackky) redistribui os pesos perto da dobra direita, ajusta a rotação do braço em repouso e flexiona gradualmente os quatro dedos de cada mão na corrida e em menor grau ao andar. Polegares preservados. O primeiro ensaio reprovou a compressão do cotovelo (0,392 abaixo de 0,40). O ajuste de rotação elevou o indicador a 0,426 em repouso.

- Na região amostrada, o pico de sinais de inversão caiu de 23 para 6 faces em repouso e de 21 para 5 na corrida em relação à M. Restam sinais locais para inspeção. As 168 poses passaram nos controles e os 161 pontos intermediários não acusaram contatos nos pares monitorados. Clipes reconstruídos e reabertos na Unreal.
- A comparação sem iluminação mostrou cor contínua. A dobra refletia a luz. No laboratório, o material reduz o reflexo nos tons escuros usando o canal vermelho da textura. Essa aproximação pode atingir outros detalhes escuros. Na janela fixa de 22 × 21 pixels em repouso, a contagem de pixels com todos os canais acima de 110 caiu de 97 para 72 com a geometria e para 8 com o material.
- [Marcha e comparação](../../scripts/README.md#pranchas-da-marcha-do-jackky) produziram 165 capturas de movimento e duas de diagnóstico. A visualização contínua dos pulsos, dedos, tecido e emendas aguarda aceite. Preservar a versão anterior e os dois gestos. Atlas, arena e pacotes sem alteração.

## P2-08O · Marcha no jogo

29/12/2026 · A pedido do responsável, o aceite visual passa a ocorrer depois da integração interna. O laboratório N continua separado. A [prévia no Editor](../../scripts/README.md#jackky-na-prévia-do-editor) usa dez derivados locais em JackkyP208, com registro privado por versão. A variante Marcha alterna corrida e caminhada a cada toque concluído, com saída, ciclo, parada e repouso. O giro continua livre. A variante Smart mantém os dois gestos.

No treino clássico o mesmo modelo usa o início da transferência de peso, com retorno ao ponto da formação dentro do tempo do golpe. A câmera, a seleção e as regras permanecem as mesmas. Movimento reduzido mantém a postura de repouso. O ensaio bruto de transferência entre esqueletos continua como referência de diagnóstico. [Validação visual](VALIDACOES-P1-P2.md) em aberto, sem liberação de distribuição ou pacote novo.

**Verificação local no Editor 5.9** · Compilação concluída. AtlasJackky registrou repouso → saída → corrida → parada → repouso → saída → caminhada → parada → repouso. A outra sessão abriu o Smart original com a Marcha desativada. A comparação com a referência P2-08F encontrou 106 originais preservados e somente dez adições. Em Windows, seis formações padrão em paisagem e 15 enquadramentos do treinamento clássico por tamanho (450 × 800 e 1024 × 576) passaram na verificação. O Clássico carregou os sete clipes e as seis formas do casaco. A ação capturada não exercitou o avanço do próprio Jackky. Validar esse trecho manualmente. Sem teste em dispositivo Android nesta etapa.

## P2-09A · Identidade das alas

29/12/2026 · Início da P2-09 por decisão do responsável. A P2-08 segue em validação interna. A transferência Gib V2 → Jovem Lobo permanece em laboratório como pendência separada, sem trocar a corrida do Atlas.

Primeira passagem pelas três alas no Editor Windows. Usar a [comparação do Hub](../../scripts/README.md#comparação-do-hub) para conferir o leque de ferro e vidro na estação, o relevo e os estandartes da Biblioteca, os arcos do viaduto e a sinalização da Arena. A cidade ganhou planos laterais e recortes de telhados. O piso estende a pedra do kit, a luz de preenchimento e o brilho do pós-processamento foram ajustados. O trem mantém o trajeto original. Os estandartes acompanham o vento da praça e param com Movimento Reduzido. Sem geração externa, alterações no mapa salvo, troca de destino ou mudança da câmera de jogo. História continua no Terminal 2D.

**Evidência local de 29/12, UE 5.9 Windows** · Módulo do Editor `02844AFD3035` (prefixo SHA-256). Oito pares de imagens com hashes conferidos em `build/qa-p2/hub09/Depois-20261229-200359-502/comparar.html`, referência `Antes-20261229-193328-861`. Foco em 450 × 800 e Panorama em 1024 × 576, dia e noite. No detalhe 2, o p95 dos intervalos reais variou de 23,976 a 28,667 ms. Para a praça diurna, níveis 0, 1 e 2 registraram 23,582, 25,816 e 24,057 ms respectivamente. Uma sessão por caso, 129 amostras por vista, sem inferir desempenho móvel ou ganho relativo. A noite com tempestade, sem placas, à altura de ombro e em Movimento Reduzido foi conferida em `Depois-20261229-200744-337/Panorama-4-2.png`. A leitura da lateral do Pub à noite e a oclusão do quiosque no ângulo de ombro ainda merecem revisão. A posição do Jovem Lobo é a do Hub atual.

Ainda em aberto nas [seis frentes](../../entregas/07-cenarios3d-personagens-animacoes/Cenarios/2026-12-13_evolucao-visual-hub-3d.md) · conferir leitura sem placas e à altura do ombro, materiais com desgaste, reflexo da fonte e do piso sob chuva, gradação à distância, iluminação de tempestade, rotinas dos NPCs, acesso real a Eventos e apresentação por plataforma. Medir transições e fluidez nos aparelhos. A simulação no Editor não dá aceite móvel. Exploração e troca manual de câmera pertencem à P2-10.

## P2-09B · Profundidade da cidade e lateral do Pub

29/12/2026 · No Editor Windows, o Hub usa névoa por distância a partir de 20,5 m, com corte a 76 m e desligamento na restauração da cena. A torre atrás da Arena recebeu janelas nas duas faces, e os prédios laterais ganharam recortes e nervuras. A luminária existente agora alcança as três janelas e os degraus do Pub nos perfis que a ativam.

Módulo do Editor `E8D924B0CFC6` (prefixo SHA-256). Comparação local de `Depois-20261229-200359-502` com `build/qa-p2/hub09/Depois-20261229-203632-696/comparar.html`. Oito vistas diurnas e noturnas com tempo limpo, detalhe 2, 129 amostras por vista. Medianas de 7,793 a 10,897 ms e P95 de 15,847 a 20,915 ms. A lateral iluminada aparece na ala direita e no Panorama. A entrada sob o toldo ainda está escura à noite. Conferir exposição em cada câmera, chuva, saída do Hub e perfis móveis. P2-09 segue em andamento, sem aceite do usuário ou pacote novo.

## P2-09C · Pedra e água da praça

29/12/2026 · O material das lajes varia o tom conforme os veios da textura e a peça. A umidade realça o brilho no aro da fonte e na drenagem, com atenuação na marquise. As luzes têm reflexos estilizados calculados conforme a câmera, o relevo e o horário, sem nova captura da cena. A fonte usa a máscara da bacia para receber a cor do céu e a ondulação da chuva. Movimento Reduzido mantém o tempo da água fixo. O perfil leve dispensa os reflexos dos postes e as lajes adicionais. O perfil alto usa 386 lajes, incluindo mais 36 no patamar do Pub e 16 na borda superior. Sem alterar a simulação do escoamento.

**Editor Windows 5.9** · Módulo `6B8CA7B0BE91` (prefixo SHA-256). Em `build/qa-p2/hub09`, comparar as três alas e o Panorama de dia e à noite, 129 intervalos por vista, detalhe 2. As pranchas `comparar.html` de chuva e tempo limpo estão em `Depois-20261229-231922-998` e `Depois-20261229-232046-347`, respectivamente. Referências `Depois-20261229-230336-699` e `Depois-20261229-203632-696`. A [rotina de comparação](../../scripts/README.md#comparação-do-hub) rejeita pares com climas diferentes. [Revisão dos materiais](../regulatorio/ENTRADAS.md) em aberto.

**Ao fim da P2-09C** · As poças existentes ainda têm contorno muito circular junto à escada. Ver entrada sob o toldo e iluminação de tempestade, acompanhar secagem, movimento da água e desempenho nos aparelhos. A P2-09 continua em curso, sem novo pacote ou aceite físico.

## P2-09D · Poças, tempestade e entrada do Pub

29/12/2026 · As poças usam uma película translúcida com borda irregular e mantêm o limite de 36 instâncias nas três alas. A água acumulada define o tamanho. O sentido do escoamento orienta a mancha, que respeita as bordas do patamar e dos degraus. Os trechos cobertos e os degraus continuam drenando sem receber a película. A chuva só abre anéis na bacia ou quando há espaço no interior de uma poça visível. O reflexo é uma aproximação de cor e ângulo de visão. Não houve mudança no cálculo de vazão ou na malha de colisão.

A tempestade altera gradualmente a névoa distante, o preenchimento e o equilíbrio entre céu e luzes quentes, sem relâmpagos. A entrada ganhou vidros, batentes, soleira e iluminação sob o toldo. Uma luz já existente atende a lateral e a porta. Na primeira passagem a água ficou pálida e a lateral perdeu iluminação. A segunda passagem suavizou a borda e recuperou a luz da escada.

**Evidência local** · Editor Windows 5.9, módulo `8772DF6DD5F5`, película `41AE6AC2C531` (prefixos SHA-256). Séries em `build/qa-p2/hub09`, com oito pares por clima no arquivo `comparar.html` de cada pasta final. As imagens usam os mesmos enquadramentos e horários. Trem, folhas e gotas podem estar em fases diferentes.

| Clima | Referência | P2-09D |
| --- | --- | --- |
| Tempestade | `Depois-20261229-233411-938` | `Depois-20261229-234439-836` |
| Chuva | `Depois-20261229-231922-998` | `Depois-20261229-234604-230` |
| Tempo limpo | `Depois-20261229-232046-347` | `Depois-20261229-234726-741` |

**Limites** · O perfil leve com Movimento Reduzido foi exercitado na vista direita em tempestade à noite (`Depois-20261229-234845-251`). Na vista leve as janelas permanecem visíveis, mas os degraus ficam escuros e o patamar usa o piso simples. Os registros de acúmulo e escoamento por ala são uma verificação da simulação. Ainda conferir naturalidade das poças em movimento, leitura das janelas, secagem e desempenho na [validação do responsável](VALIDACOES-P1-P2.md). Prévia do Editor sem aceite móvel. [Revisão humana do material](../regulatorio/ENTRADAS.md) pendente. A P2-09 permanece em curso.

## P2-09E · Vida urbana

29/12/2026 · Dois mensageiros mecânicos provisórios percorrem a ala da Biblioteca e a aproximação do Pub. Em detalhe leve fica apenas o do Pub. O [código dos mensageiros](../../experiments/unreal/RpgEngineProbe/Source/RpgEngineProbe/ProbeHubCouriers.h) monta formas básicas da Unreal em quatro grupos, sem colisão, navegação, interação, novos assets externos ou dependência do ensaio do Jackky. Passada e balanço seguem o deslocamento. O mensageiro desacelera, para, observa e volta. Movimento Reduzido usa pose fixa. Aparência e papel narrativo sem aceite definitivo.

**Editor 5.9 Windows** · Módulo `766F3E5A56A1`. Em `build/qa-p2/hub09`, oito comparações diurnas e noturnas na prancha `Depois-20261229-235551-912/comparar.html`, referência `Depois-20261229-234726-741`. A [rotina de captura](../../scripts/README.md#comparação-do-hub) registrou dois instantes junto ao Pub em `Depois-20261229-235458-160` e a pose fixa na tempestade noturna em `Depois-20261229-235712-867`. No Panorama, o poste pode ocultar brevemente o mensageiro esquerdo. No perfil leve o mensageiro fica perto da borda da vista direita e tem pouco contraste à noite. Conferir o movimento contínuo, os toques, a saída e o retorno e o custo nos aparelhos. Sem aprovação móvel. P2-09 segue em curso.

## P2-09F · Sinalização de História e Eventos

30/12/2026 · O Terminal continua levando à História pelos bilhetes 2D. A placa verde do Lab-Exp identifica Eventos e leva ao menu do laboratório, onde a busca clássica de A Bola Perdida fica separada do treino de combate. O evento é local e experimental. A conclusão continua separada do progresso da História. A interface reserva o espaço dos comandos superiores e tenta deslocar a placa na horizontal antes de mudar de linha.

**Editor 5.9 Windows** · Módulo `1354A44283EA`, oito capturas em `build/qa-p2/hub09/Depois-20261230-085425-028` com a rotina Comparar-Hub. Amostra visual do Panorama noturno (1024 × 576) com sete placas e das três alas focadas (450 × 800, esquerda e direita diurnas, centro noturno) sem cortes nas placas ou conflito com os comandos superiores. A captura não exercita cliques.

Conferir as duas rotas e o retorno em [validações por ambiente](VALIDACOES-P1-P2.md). Ficam em aberto a apresentação específica por plataforma, texto ampliado e aceite nos aparelhos. P2-09 segue em curso.

## P2-09G · Atalhos do Hub 3D

30/12/2026 · Faixa compacta com ícones desenhados no HUD. No Foco, nomes curtos abaixo dos ícones. No Panorama com largura suficiente, comandos completos ao lado da identidade. História permanece condicionada ao tutorial e Editor à configuração de desenvolvimento. Hub 2D preservado.

Editor 5.9 Windows · módulo `E0CD89A511EC`, oito capturas automáticas em `build/qa-p2/hub09/Depois-20261230-091105-971`. Na conferência visual diurna, o limite inferior dos comandos passou de 212 para 108 px no centro em 450 × 800 e para 56 px no Panorama 1024 × 576. Conferir gestos, texto ampliado, recortes e alvos de 48 dp em aparelho, inclusive sem o atalho História. P2-09 continua em validação visual e ajuste por plataforma.

## P2-09H · Navegação e leitura

30/12/2026 · Barra inferior do widget compartilhado pelos Hubs com fundo translúcido e destaque da ala em foco ou do comando de vista no Panorama. A escala de texto influencia a barra e os atalhos 3D até o limite disponível. Em 450 × 800 a fonte inferior já chega ao limite na escala padrão. Aumentar a preferência não garante ampliação proporcional em telas estreitas. O Hub 3D reserva altura para o toque conforme a escala da interface.

Editor Windows 5.9 · módulo `B4BB866C023F`, [rotina de captura](../../scripts/README.md#comparação-do-hub) em `build/qa-p2/hub09`. Oito vistas a 150% em `Depois-20261230-092253-910`, Centro diurno a 100% em `Depois-20261230-092419-573` e Direita noturna a 125% em `Depois-20261230-092452-066`. Conferência visual do Centro, Esquerda e Panorama sem cortes nos comandos. Validar leitura e toque reais, retorno ao 2D, áreas seguras e mudança de orientação. Sem aceite móvel.

## BIB-HD-01 · Biblioteca

**P2-09 / P2-10 · Matriz recebida e inspecionada em 30/12/2026.** Ensaio experimental de arquitetura ligado às IDEIA-01 a 03 do Banco de ideias. O autor informou geração no Tripo 3.5. A [triagem](../../scripts/README.md#triagem-de-edifícios) no Blender 5.3.1 registrou uma malha com UV, 1.699.721 vértices, 3.403.422 triângulos e um material. Cor base 8192², normal, metallic, roughness e RM 4096². Quatro imagens importadas. Amostra de 12.321 pixels do RM confirmou G para rugosidade e B para metal (erro médio absoluto de 0,21 e 0,32 em 255). O material usa os mapas individuais. Evidência local em `build/qa-p2/edificios/Biblioteca-20261230-100605-108`. Quatro caminhos dos JPGs excediam 150 caracteres. Pasta local encurtada para `Edificios/BIB` com os seis hashes originais preservados. Trabalhar sobre cópia. Desempenho ainda não medido. A P2-10 continua pela câmera e locomoção. Manter o edifício atual disponível para comparação e reversão.

1. **Receber e preservar.** Guardar o HD inteiro, mapas, versão, referências e termos de uso conforme REG-IA. Inventariar hashes, triângulos, materiais, dimensões, canais e tamanho. Trabalhar sobre cópia em cena de teste isolada. Sem nova geração paga sem orçamento e autorização.
2. **Comparar.** A = Biblioteca atual. B = HD fiel, sem redução intencional. C = mesma geometria e mapas de B separados por visibilidade, se disponíveis. Medir custo de chamadas de desenho e descarte de partes ocultas. Não combinar com troca de textura. Se houver pressão de memória, testar 4K e depois 2K com a mesma malha. Se houver custo geométrico, testar níveis de detalhe ou Smart Mesh com os mesmos mapas e registrar diferenças inevitáveis.
3. **Repetir por aparelho.** PC Windows físico e S23 Ultra físico, emulador complementar. Fixar revisão, perfil de GPU, resolução, câmera, luz e clima entre variantes. Comparar Panorama, ala esquerda, aproximação 1,35× e vista de ombro quando disponível. Verificar brasão, estandartes, silhueta, juntas, sombras, reflexos, chuva, placas e acesso. Revalidar obstáculos e âncoras se mudar a planta.
4. **Registrar evidência.** Separar carga fria e três passagens aquecidas pelo mesmo trajeto. Anotar por variante e aparelho tempo mediano e p95 de quadro, CPU/GPU, pico de memória, residência e mip efetivo das texturas, carregamento, tamanho instalado e aquecimento quando mensuráveis. Marcar dados ausentes. Anexar imagens pareadas e comparar com A. O parâmetro 8K na origem não comprova exibição em 8K. O comparador atual cobre vistas e tempos no Editor. Medições físicas e comparação entre variantes continuam pendentes.
5. **Decidir por perfil.** Registrar variante escolhida, ganho, perdas visuais, limites do aparelho e aceite do responsável. Manter a maior fidelidade sustentada. Smart Mesh somente com necessidade ou vantagem demonstrada. Sem evidência suficiente, manter a versão vigente e preservar a matriz.

**Ensaio local B compacto · Somente teste interno.** Com `-HubCompact` no Editor (ou `-Compacto` no comparador), a cópia em /Game/Hub/BibHD usa 16,50 m de largura, 9,65 m de profundidade e 7,46 m de altura antes da rotação. Escala uniforme experimental equivalente a dez alturas do Jovem Lobo na largura. Sem redução intencional. O interior permanece independente. Para reproduzir com a matriz local, executar `scripts/unreal/Importar-Biblioteca.ps1` e depois `scripts/unreal/Comparar-Hub.ps1 -ExigirHD`. Repetir com `-BibliotecaAntiga` no lugar de `-ExigirHD` para a referência A. O CSV indica qual foi mostrada. Sem a importação ou com `-HubLibraryLegacy`, permanece A. A pasta HD local fica fora do Git e do empacotamento. Testes no S23 dependem de autorização de pacote interno futuro.

**Capturas do Editor Windows na escala compacta.** Em `build/qa-p2/hub09/Depois-20261230-140303-075`, período 2, clima 0, detalhe 2. HD confirmado pelo registro em ambas as vistas. Mediana e p95 de quadro na ala esquerda 450×800 de 6,41 e 7,64 ms e no Panorama 1024×576 de 6,97 e 8,97 ms. Amostra curta fora da tela, sem conclusão de desempenho. Revisar obstrução da entrada pela sinalização do Lab-Exp e vegetação antes do aceite. Faltam comparação controlada com A, rotas a pé, chuva, noite e validação física.

**Inventário A.** Seis ativos HubLibraryFacade preservados em Content/Hub/SceneArt e no ZIP local `entregas/07-cenarios3d-personagens-animacoes/recebidos/Arquivo/Biblioteca-5eaf4c3.zip`. Restauração em pasta de teste verificada. SHA-256 do ZIP `58E7B1F9314695909F86A071EF8C61D3F1E0C9FE5396808A42C3105BEC70329B`. Mapa e código de referência em `5eaf4c3`.

### Hub jogável em escala urbana · Somente teste interno

Com a HD importada, o Editor usa a escala urbana por padrão. A Biblioteca tem 25 m de altura e o Terminal provisório conserva as medidas da maquete. O acesso anterior funciona como pavilhão de entrada para o menu 2D. O trem animado passa pela nova via a 25 m, respeitando movimento reduzido. Os arcos baixos da praça permanecem como estrutura secundária. A circulação do Jovem Lobo continua delimitada à praça. A expansão visual não estende o piso navegável nem a simulação de escoamento até os edifícios ao fundo.

Executar `& ./scripts/unreal/Comparar-Hub.ps1 -ExigirHD` para conferir a escala urbana nas oito vistas. Para comparar, usar `-Compacto -ExigirHD` ou `-BibliotecaAntiga`. A maquete isolada continua opcional. Sem a matriz local ou fora do Editor permanece a fachada anterior. Pendentes o tamanho definitivo do Terminal, acabamento, validação de acessos manuais e comparação por aparelho antes de qualquer promoção.

**Verificação local em 30/12/2026.** O panorama e as três alas passaram de dia e à noite no Editor Windows (`build/qa-p2/hub09/Depois-20261230-143948-981`). Percurso com desvio, redirecionamento, chegada e repouso aprovado em Panorama (`Depois-20261230-144128-136`). Rever a queda de iluminação na ponta direita do Terminal à noite com a fachada definitiva. Não equivale a aceite dos destinos por toque ou teste físico Android.

### TER-HD-01 · Terminal e praça

**Exterior de ensaio no Editor Windows.** O modelo inteiro substitui o pavilhão e o volume simples quando ambas as fachadas HD estão presentes. A maquete continua selecionável. Escala uniforme de 170 × 75,44 × 41,82 m incluindo as pontas de via e vegetação, com cerca de 108 m de corpo principal. A base desce 80 cm para assentar o modelo. A superfície de circulação da viga fica a 25 m, alinhada ao topo da Biblioteca, e a dos trilhos a 19 m. São cotas do exterior recebido. O projeto modular tem outros níveis. Piso estendido, calçadas, ruas laterais e horizonte em camadas preservam a praça de exploração e o Pub rebaixado. O monotrilho usa a viga do lado da Biblioteca e o trem regional os trilhos do outro lado. Manter acesso pelo Terminal 2D, com destinos e retorno existentes, sem bloquear a Rota Dourada. O FBX de Edificios/TER tem uma malha, 1.033.366 vértices, 2.068.484 triângulos, um material, UVs e cinco mapas 4096². Inventário em [REG-IA](../regulatorio/ter-hd.csv). Arquivos de trabalho locais, somente teste interno.

**Verificação técnica de 30/12/2026.** Em `build/qa-p2/hub09`, o módulo do Editor Windows `B7DF0173DB53` passou nas oito vistas de dia e noite (`Depois-20261230-192423-770`), na entrada pelos bilhetes e retorno sob chuva noturna com Movimento Reduzido (`Depois-20261230-192606-694`) e no percurso da praça (`Depois-20261230-192648-506`). As sete placas foram projetadas no Panorama e nas alas correspondentes, com zoom padrão. Na vista diurna a posição do monotrilho passou de −72,08 para −113,53 m no eixo lateral e a do regional de +132,01 para +168,14 m entre os quadros 90 e 170, mantendo eixo de via e altura. Com redução, ambos ficaram imóveis. O p95 das oito vistas variou de 6,13 a 10,50 ms na sessão fora de tela. Esses números não estimam o desempenho no celular. [Repetir o ensaio](../../scripts/README.md#ensaio-do-terminal-hd).

#### Comparação da praça no Editor

31/12/2026 · Módulo Windows `48D05BBFE5D8`, RTX 3060, detalhe 2, tempo limpo, zoom e texto a 100%. Uma passagem com 129 intervalos por vista, Panorama 1024×576 e Foco 450×800. [Comparador](../../scripts/README.md#comparação-da-praça-original-com-a-praça-hd) em `build/qa-p2/hub09` com original `Depois-20261231-000632-462` e conjunto HD `Depois-20261231-000806-400`. Medianas e p95 por vista em `edificios.csv`, imagens em `edificios.html`.

| p95 em ms · original → HD | Dia | Noite |
| --- | --- | --- |
| Panorama | 6,740 → 10,056 | 6,159 → 10,950 |
| Biblioteca | 6,129 → 8,625 | 6,075 → 9,375 |
| Centro | 6,210 → 6,701 | 5,979 → 9,054 |
| Arena e Pub | 5,619 → 6,931 | 5,669 → 8,364 |

A praça HD inclui o entorno e outro enquadramento. O maior acréscimo foi de 4,791 ms no Panorama noturno. No Panorama diurno a árvore cobre parte da Biblioteca. Conferir a placa sobre a fachada do Terminal e a leitura da entrada ao aproximar. As sete placas e os deslocamentos nas duas vias passaram no ensaio. Sob chuva noturna com Movimento Reduzido, os veículos permaneceram parados e a sequência placa → bilhetes 2D → Hub passou em `Depois-20261231-000927-553`.

Manter as matrizes. A medição não isola o custo de um edifício. Faltam três repetições aquecidas, medição de carga fria, memória, CPU/GPU separadas, texturas residentes, aproximação, operação física e comparação por aparelho antes de escolher uma otimização.

**[Estudo do térreo · TER-MOD](TERMINAL-MODULAR.md)** · Esforço muito grande em seis etapas. Nove módulos inspecionados no Blender em cópias portáveis. Primeiro encaixe de fachada, átrio e rodoviária em teste isolado. Conferir escala e vãos antes de ampliar o interior com encaixes nas duas linhas, acessos caminháveis, colisão, câmera e pontos de interação que acionem os mesmos destinos do menu 2D. Decidir com o autor se será continuidade direta da praça ou ambiente separado. Preservar saída e retomada sem duplicar progresso. PC e celulares com desempenho comprovado poderão abrir o espaço 3D. Aparelhos limitados, perfil desconhecido, falta de recursos ou falha de carregamento devem ter o Terminal 2D acessível. Melhorar sua interface independentemente do 3D. Verificar tempo de quadro, memória, carregamento, aquecimento e navegação em Windows, emulador e S23 antes de definir o corte. O exterior inteiro não habilita um interior jogável.

### Maquete de escala · Somente teste interno

A prévia opcional do Editor mantém a praça jogável intacta. O estudo usa a altura de 25 m para a Biblioteca HD (55,32 × 32,37 m de planta), afastamento lateral de 8 m e o Jovem Lobo de 1,65 m como referência de escala. A frente do Terminal é vista parcialmente. O volume de 250 × 110 × 35 m é a referência inicial das pranchas modulares, sujeita a teste de encaixe. A via entra pela lateral no penúltimo andar. Com 35 m de altura, cinco pavimentos inferiores chegam à cota de 25 m, alinhada ao ponto mais alto da Biblioteca. A estação ocupa 25–30 m e o último piso de 30–35 m fica reservado para outro uso. O viaduto passa atrás do telhado, com o trem parcialmente oculto pela perspectiva. Se o Terminal baixar de 35 m, a maquete baixa a via para reservar dois pisos de 5 m e a composição deve ser revista. A grade da praça, o viaduto e o trem são referências estáticas, sem compromisso com a implantação definitiva. O personagem acompanha a câmera para comparação. Sem validação de percurso, clima, acesso, colisão ou desempenho da cidade final.

Executar no PowerShell a partir da raiz, com a HD já importada e o módulo atualizado, ajustando as medidas em metros inteiros quando necessário.

```powershell
& ./scripts/unreal/Comparar-Hub.ps1 -Maquete -Alas Panorama,Left -Periodos 2 -Largura 250 -Profundidade 110 -Altura 35
```

Para voltar à cena habitual, executar sem `-Maquete`. O comparador verifica as dimensões no registro da Unreal e grava as medidas solicitadas no CSV. Após a decisão de escala, revisar os acessos e a distância a pé antes de deslocar outros edifícios ou adaptar os efeitos ambientais.

**Recorte offline proposto.** Praça + primeiro andar da Biblioteca para consultar o compêndio, com mesa, dois ou três NPCs, saída clara e transição curta. Pub como alternativa. Comparar o custo de ocultar ou descarregar o exterior durante a transição e verificar retomada, posição e câmera na volta. Validar o recorte antes de ampliar bairros. O ensaio da fachada independe de o modelo conter interior.

## P2-10 · Controles de exploração

Em curso pelo zoom e percurso na praça. Preservar a navegação rápida pelas três alas e oferecer exploração com Felipe. Manter a entrada em retrato no mobile e o Panorama manual em paisagem no Android. No Windows, validar a troca manual de vistas e o minimapa em Seguir Felipe. A escolha da câmera inicial continua em aberto.

| Ação no Hub | Celular | Windows |
| --- | --- | --- |
| Caminhar | Toque no chão | Clique esquerdo ou WASD |
| Correr | Toque duplo ou destino distante | Clique duplo ou destino distante |
| Zoom em vistas compatíveis | Abrir e fechar dois dedos | Roda do mouse |
| Girar na exploração | Arrastar um dedo | Arrastar com botão direito |
| Ir até um marco | Toque | Clique esquerdo |

1. Separar gestos da câmera, comandos de UI e movimento. Pinça, arrasto, menus e rolagem de painéis não devem ordenar caminhada. Manter o deslize de alas em Navegação. Avaliar controle virtual opcional.
2. Testar rotas pelas três alas, desvio de árvores, bancos e postes, degraus, destino inacessível, troca de destino e interrupção pelo teclado. Reutilizar animações compatíveis e validar aceleração, passada, desaceleração e repouso.
3. Limitar zoom e colisão da câmera, acompanhar suavemente e respeitar Movimento Reduzido. Em Exploração, aproximar Felipe da entrada antes de abrir o estabelecimento. Cancelar interação antiga ao redirecionar. Voltar preservando a posição e o foco. Em Navegação, manter o acesso rápido.
4. Conferir no Windows, emulador e S23. Validar primeiro zoom e distinção de gestos, depois deslocamento, câmera e interação. Não considerar concluído por existir o plano.

## P2-10A · Zoom no Hub 3D

30/12/2026 · Roda sobre a cena ou abertura e fechamento de dois dedos no Foco e Panorama. Variação óptica de 1× a 1,35×. O zoom acompanha a troca de ala e volta à lente inicial na troca de vista ou saída da câmera. Movimento Reduzido aplica o valor sem interpolação. A pinça cancela o arrasto de ala e consome os contatos até soltar o último dedo. A navegação rápida continua disponível. O deslocamento no terraço superior entrou na [P2-10B](#p2-10b--percurso-na-praça). A tabela de controles descreve o objetivo da exploração completa.

Editor Windows 5.9 · módulo `0272D6F4360A`. A [rotina de captura](../../scripts/README.md#comparação-do-hub) com `-Zoom 135` confirmou o ensaio da lógica de roda e pinça, limites, liberação do último contato, bloqueio fora da área e Movimento Reduzido. Oito capturas em `build/qa-p2/hub09/Depois-20261230-093118-469`. Conferência visual do Panorama diurno, esquerda e centro diurnos e direita noturna sem cortes nas placas. A escala das capturas é forçada no Editor. Faltam roda real, pinça e retorno nos dispositivos.

## P2-10B · Percurso na praça

30/12/2026 · Clique ou toque no piso após a prioridade das placas. O Jovem Lobo do Hub aceita novo destino, desacelera na chegada e volta à pose de repouso. Círculo ciano no destino. A rota usa o menor caminho no [grafo de visibilidade da praça](../../experiments/unreal/RpgEngineProbe/Source/RpgEngineProbe/ProbeHubWalk.h) com margens de passagem. As posições estão em centímetros no espaço local do mapa. Revisar os limites ao mover o mobiliário. A lente e as regras de toque da P2-10A continuam independentes.

Escopo inicial no terraço superior. Obstáculos fixos aproximados. O percurso foi ampliado na P2-10E. Desvio dinâmico dos mensageiros e comando duplo ainda pendentes. As placas mantêm a navegação direta. O clipe do Jovem Lobo é reaproveitado com cadência e mistura ajustadas conforme a velocidade. A passada lenta ainda usa o ciclo de corrida. Uso interno, sem alteração da aprovação para distribuição.

Editor 5.9 Windows · módulo `C6B1389D864D`. [Ensaio de percurso](../../scripts/README.md#comparação-do-hub) em `build/qa-p2/hub09` no Panorama diurno (`Depois-20261230-094225-660`) e Centro noturno com Movimento Reduzido (`Depois-20261230-094302-771`). Passaram desvio simulado da fonte, segmentos livres, rejeição de pontos inválidos, troca de destino e projeção de tela. A posição do modelo acompanhou o trajeto. Nos dois casos, 50 ossos fora do repouso no quadro 90 e nenhum além da respiração e cabeça no 170. A primeira medição falhou por comparar o ponto anterior ao arredondamento do pixel com a chegada. A rotina agora mede separadamente a reprojeção (até 1,01 px por eixo) e a chegada ao ponto efetivamente escolhido (até 0,1 cm por eixo). A captura noturna ainda mostra o modelo muito claro. Conferir iluminação, giro, passada, toques físicos, zoom e obstáculos nas alas. Sem aceite móvel.

## P2-10C · Câmera de acompanhamento

Na praça 3D, **Seguir Felipe** alterna da navegação pelas alas para uma câmera que acompanha o personagem com direção livre. As placas saem da tela para liberar o piso. Usar **Ir até** na exploração ou **Navegar** para voltar às placas. O acompanhamento não altera a posição do personagem nem grava uma preferência no save.

Arrastar com botão direito ou um dedo gira e inclina. Clique esquerdo ou toque escolhe o destino. Roda ou pinça controla a lente. Movimento Reduzido dispensa a interpolação. A [câmera](../../experiments/unreal/RpgEngineProbe/Source/RpgEngineProbe/ProbeHubFollow.h) usa os volumes da praça superior, encurta a distância e eleva o ponto de vista quando necessário. Novas peças e áreas transitáveis precisam dos próprios limites. A P2-10E acrescenta escada e entradas.

**Ensaio de 31/12/2026 · Editor Windows 5.9** · A primeira captura revelou a lente de retrato aplicada ao Panorama. A correção usa o aspecto da janela ao seguir em paisagem. No módulo `14D61583AD37`, em `build/qa-p2/hub09`, passaram Panorama diurno com zoom 1,35× (`Depois-20261231-002448-553`) e Centro em retrato à noite com Movimento Reduzido (`Depois-20261231-002529-018`). O [ensaio](../../scripts/README.md#comparação-do-hub) verifica deslocamento, projeção vertical, giro de 90° junto à fonte, encurtamento e volta à câmera da praça. A altura de referência no Panorama passou de 43,8% para 50,6% durante o giro. Conferir o horizonte vazio atrás do Pub à noite, iluminação do personagem e outros ângulos. Sem validação física de entrada ou de dispositivos.

## P2-10D · Teclado na praça

Em **Seguir Felipe** no Windows, W avança na direção horizontal da câmera, S recua e A/D deslocam para os lados. Shift acelera. A diagonal mantém a velocidade de uma direção. Uma direção manual cancela a rota por clique. Ao soltar, Felipe para e aceita um novo destino. O passo respeita os limites do terraço e permite deslizar junto ao mobiliário. A animação acompanha a distância percorrida.

O teclado assume a caminhada manual, inclusive ao interromper uma rota da P2-10E.

Antes da P2-10E, o limite frontal da praça caminhável era 7,52 m no eixo X local. O Terminal começa em 52,50 m. A diferença de 44,98 m nesse eixo não é uma distância de rota. A Biblioteca fica além dos limites frontal e lateral. As placas são referências visuais, não pontos de chegada.

**Editor Windows · 31/12/2026** · Módulo `D8FE02DEA9B4`, registros em `build/qa-p2/hub09`. O [roteiro de teclado](../../scripts/README.md#comparação-do-hub) simulou os eixos após a leitura das teclas. Passaram Panorama de dia (`Depois-20261231-003403-158`) e Centro à noite com Movimento Reduzido (`Depois-20261231-003442-158`). Conferidos giro de 90°, interrupção da rota, passada, parada do modelo e verificações isoladas de corrida, diagonal, borda e fonte. Regressão do percurso por destino no Panorama aprovada (`Depois-20261231-003516-910`). Teclado físico, perda de foco e sensação de controle aguardam aceite.

## P2-10E · Entradas da praça

Em **Seguir Felipe**, usar **Ir até** para escolher um dos sete destinos ou caminhar livremente. Ao parar perto da entrada, confirmar **Entrar** por clique, toque ou tecla E. Não há embarque automático. Alterar o destino ou usar WASD cancela o percurso anterior. As placas em **Navegar** preservam os atalhos. Ambos usam as mesmas telas. O retorno na sessão mantém o ponto de chegada e recupera a direção e o zoom de exploração.

A passagem para o Pub fica entre a árvore e o poste. O banco e um trecho do guarda-corpo mudaram de posição. Os pés seguem uma rampa contínua nos seis degraus até o patamar 1,50 m abaixo. Sem ajuste individual de cada pé aos degraus. Na praça HD do Editor, a circulação alcança o acesso do Terminal e a via lateral da Biblioteca. Na planta compacta, usar os pontos próximos aos edifícios antigos. A geometria de circulação e os volumes de obstáculo são aproximações. Ainda conferir as junções, o enquadramento e os limites visuais no chão.

A chegada abre as opções já existentes, inclusive os bilhetes 2D. O [térreo modular do Terminal](TERMINAL-MODULAR.md) tem atalho de teste separado. A Praça mantém o aviso existente. Não há gravação de posição entre sessões.

**31/12/2026 · Editor Windows 5.9** · Módulo `F21132FCD61F`. O [ensaio de entradas](../../scripts/README.md#comparação-do-hub) percorreu 42 pares direcionais por planta, 84 no total, com limites de deslocamento e desnível. Sessões fora da tela em `build/qa-p2/hub09` no exterior HD, com seleção e confirmação simuladas.

| Destino | Evidência | Resultado |
| --- | --- | --- |
| Pub | `Depois-20261231-004613-710` | Chegada a −150 cm, interior e retorno |
| Terminal | `Depois-20261231-004719-294` | Foco noturno, Movimento Reduzido, bilhetes 2D e retorno |
| Biblioteca | `Depois-20261231-004758-342` | Interior e retorno |
| Clique no piso | `Depois-20261231-004846-951` | Reprojeção, desvio, troca de destino e parada |

Os três retornos verificaram coordenada, yaw, inclinação e zoom alvo na sessão. A simulação chama o percurso e a confirmação sem pressionar os botões físicos. Conferir as demais telas e os controles reais na [lista de validações](VALIDACOES-P1-P2.md). A câmera ficou quase vertical junto ao quiosque no percurso do Pub. Revisar antes do aceite visual. Sem pacote novo ou validação física.

## P2-10F · Vistas e minimapa

**Windows · Seguir Felipe**. Use V ou o botão com o nome da próxima vista. O ciclo passa pelo ombro, primeira pessoa e elevada, depois recupera o ângulo do ombro. Arraste com o botão direito para olhar em primeira pessoa. WASD acompanha a direção horizontal da vista. Na elevada, W segue para o alto do mapa. Movimento Reduzido troca de vista sem interpolação.

O minimapa gira com a câmera. O norte usa o eixo +X da praça. A seta ciano acompanha Felipe ou o olhar em primeira pessoa. Pontos distantes ficam na borda. A rota ativa aparece em dourado. Na elevada, selecione uma placa para caminhar até a entrada. **Ir até** continua disponível em janelas pequenas. Confirme **Entrar** ou E ao chegar. **Navegar** retorna aos atalhos das alas.

Preservar a entrada atual do Hub. O panorama elevado inicial e o mirante em primeira pessoa no celular continuam para uma etapa futura. Ver [validações de PC](VALIDACOES-P1-P2.md).

**31/12/2026 · Editor Windows 5.9** · Módulo `9274935A4ECE`. O [roteiro de vistas](../../scripts/README.md#comparação-do-hub) passou em Panorama de dia (`Depois-20261231-105456-075`) e Centro à noite com Movimento Reduzido (`Depois-20261231-105541-312`) em `build/qa-p2/hub09`. Em ambas as cenas, o corpo ficou oculto em primeira pessoa, sete pontos ficaram livres das placas e do minimapa e o retorno ao ombro restaurou o ângulo com a rota do Terminal em andamento. O ensaio anterior de giro e recolhimento junto à fonte passou em Panorama (`Depois-20261231-105626-896`). A vista elevada revela as bordas provisórias da praça. Revisar o entorno antes do aceite visual. A seleção foi simulada. Faltam teclado e mouse reais.

## Evidências e limites

- Para P2-01 a 03, comparar o [painel de combate](../batalhas/PAINEL-BLOCOS.md) e as evidências de [câmera da P1](PRIORIDADE-1.md#evidência-de-câmera--1912). REG-01 a 03 são contratos relacionados. Reabrir somente diante de divergência reproduzida ou mudança aprovada.
- Para P2-04 a 08, preservar o [percurso aprovado](ROTA-DOURADA-BOLA-PERDIDA.md), o [enquadramento do chefe](VITRINE_CHEFES.md) e os [ensaios internos](../regulatorio/ENTRADAS.md). Nenhum resultado de laboratório concede recompensa real automaticamente.
- Para P2-09 a 13, consultar a [diretriz urbana](../../entregas/07-cenarios3d-personagens-animacoes/Cenarios/2026-12-13_evolucao-visual-hub-3d.md), os [recebíveis](../../entregas/NECESSIDADES-ATUAIS.md) e o [editor](EDITOR-FASES-UNREAL.md).
- Os [detalhes adiados da P1](PRIORIDADE-1.md#acabamento-posterior) permanecem separados. O responsável decide o recorte ao abrir a frente correspondente. Nova geração de EXE ou APK e gastos no Tripo dependem de autorização prévia.

[Automações](../../scripts/README.md) · [Pendências](PENDENCIAS.md) · [Estado](ESTADO.md)
