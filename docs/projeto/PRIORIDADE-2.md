# Prioridade 2 · Experiência de jogo

<!-- LOBO:resumo -->
> **21/12/2026 · Demo estimada em [58,02%](PROGRESSO-GERAL.md)** · r18 candidata à Alfa.
> [P1](PRIORIDADE-1.md) com 6/6 ajustes locais entregues e retestes pendentes. [P2](PRIORIDADE-2.md) com 0/13 concluídas. **P2-04 · Inventário, equipamento e progressão (Em curso)**.
<!-- /LOBO:resumo -->

[Validações do jogador](VALIDACOES-P1-P2.md) · [Windows](VALIDACOES-P1-P2.md#windows) · [Android virtual](VALIDACOES-P1-P2.md#android-virtual--pixel-7) · [S23 Ultra](VALIDACOES-P1-P2.md#samsung-galaxy-s23-ultra)

## Como iniciar

Abrir uma frente por vez, começando por **P2-01**. Registrar o cenário reproduzível e reaproveitar a evidência válida antes de desenvolver. Se a funcionalidade já existe, verificar a apresentação e corrigir apenas as lacunas. Ao depender de material externo, registrar o bloqueio e avançar para a próxima frente independente. As siglas indicam os responsáveis técnicos, não percentuais adicionais.

A fila abaixo é a fonte da ordem de execução. Cada linha exige evidência vinculada à versão, formato de tela e ambiente. Estados permitidos em ordem de trabalho são `Planejado`, `Em curso`, `Em validação` e `Concluído`. Usar `Bloqueado` quando houver impedimento real. Só marcar conclusão com o critério atendido e uma referência na última coluna. Registrar separadamente aceite do jogador e verificação técnica.

## Fila de execução

| ID | Bloco | Entrega | Estado | Esforço | Dependência ou limite | Critério de aceite | Evidência da P2 |
|---|---|---|---|---|---|---|---|
| P2-01 | VIS / ESC | Escudos e efeitos | Em validação | Médio | Reusar Standard e Silver e o painel existente. Não mudar fórmulas. | Aplicar, consumir, renovar e expirar. Conferir camadas, duração, valores, ícone em zero e leitura em retrato e paisagem. | [Ensaio no editor](#p2-01--escudos-e-efeitos) |
| P2-02 | VIS / HAB | Habilidades e alvos | Em validação | Médio | Aproveitar a inspeção da P2-01 e os kits atuais. | Conferir passivas, recargas, silêncio, troca de alvo, recusa de alvo inválido e consulta sem disparo. No Padrão preservar a ação direta. | [Ensaio no editor](#p2-02--habilidades-e-alvos) |
| P2-03 | VIS / ENG | Formações e acessibilidade | Em validação | Médio | Partir das quatro vistas e pontos fixos da P1. | Conferir duelo, grupo cheio e chefe, aliados, inimigos e alvo sem cortes. Testar áreas seguras, toque de 48×48 dp, contraste e Movimento Reduzido. | [Ensaio no editor](#p2-03--formações-e-acessibilidade) |
| P2-04 | SIS / CIC | Inventário, equipamento e progressão | Em curso | Grande | Usar o Selo da Tempestade e o save atual. A economia final depende de definição. | Mostrar origem e efeito, equipar e remover. Reabrir com 31 PV máximos quando equipado e um único selo após repetir 1-2. | [Ponte local](#p2-04a--obsidian) · [Persistência](#p2-04b--inventários-por-modo) · [Atributos](#p2-04c--equipamentos-e-atributos) |
| P2-05 | PvE / ART | Primeiro ataque do Kouryshuu | Planejado | Grande | Conferir fonte editável e permissão de ensaio. Preservar a vitrine aprovada. | Articular cabeça, asas e cauda. Mostrar preparação, contato e retorno ao repouso sem alterar o instante de resolução do golpe. | — |
| P2-06 | LAB-PVE / WAVE | Ondas, resultados e recompensas | Planejado | Médio | Laboratórios 01–06 existentes. Usar dados de teste até definir recompensas finais. | Conferir transições, contadores, 12 ações do chefe, resultado, recibo sem duplicação e retorno ao Terminal. | — |
| P2-07 | SEQ / PAR | Equipes e frentes | Planejado | Grande | Reusar Ritual, equipes e três frentes locais já testadas. Fazer SEQ antes de PAR. | Identificar equipe ativa, troca, frente escolhida, PV global, efeito local ou global e resultado. Preservar os contadores. | — |
| P2-08 | ART / AUT-13 | Movimentos compartilhados e personagens | Planejado | Grande | Mapear esqueletos compatíveis e preservar ajustes na reimportação. | Ensaiar corrida em outro rig, verificar pés, pulsos, roupa, apoio, retorno e enquadramento. Registrar exceções por personagem. | — |
| P2-09 | HUB / VIS | Cidade, materiais e iluminação | Planejado | Muito grande | Seguir as seis frentes do Hub com os recursos existentes. Manter Terminal 2D. | Comparar arquitetura, profundidade, materiais, cor, vida urbana e sinalização em Foco e Panorama, de dia e à noite. Medir fluidez por perfil. | — |
| P2-10 | HUB / ENG | Exploração e câmeras | Planejado | Muito grande | HUB-MOB-01 e HUB-PC-01 a 03. Panorama inicial elevado e mirante móvel ficam para o futuro. | Testar aproximação suave por toque, exploração com Felipe no PC, vistas manuais, minimapa, seleção e retorno sem perder o destino. | — |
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

Primeira etapa local após `23ead6c`. A [ponte de itens](../../scripts/README.md#itens-do-obsidian) valida as notas dedicadas, confere o vínculo com as fichas e identifica IDs existentes nos catálogos. Sete casos sintéticos passaram. A leitura do cofre encontrou seis fichas e nenhuma pasta Jogo/Itens. Falta conferir o primeiro item real, aprovar seu vínculo com o jogo e testar a leitura pelo inventário. O JSON de revisão não entra no pacote. Preservar o save e o efeito atual do Selo da Tempestade.

## P2-04B · Inventários por modo

21/12/2026 · Editor Windows sobre a base `23ead6c`. Registros separados por modo na pasta Tutorials. O Padrão consulta o equipamento antigo apenas na ausência do novo arquivo e grava no formato novo ao alterar o equipamento. A conclusão da fase continua sendo a única fonte da posse do Selo. A mochila do Clássico abre em Itens para consulta. Não há concessão automática, consumo nem transferência de atributos.

[Ensaios locais](../../scripts/README.md#inventários-por-modo) · 27 grupos passaram, incluindo isolamento de quantidades, falhas de gravação e proteção de arquivo inválido. Em perfil isolado da Unreal, a etapa 1-2, o Selo equipado e os 31 PV foram recuperados em outro processo sem criar inventário clássico. Pendentes a conferência do jogador, repetição da vitória, remoção e retomada nos pacotes autorizados. A integração do catálogo e a apresentação dos equipamentos continuam na P2-04.

## P2-04C · Equipamentos e atributos

Editor Windows, base `23ead6c`. Equipe / Save → Catálogos de equipamentos mostra o modo, os atributos dos itens fixos do Clássico e os bônus e requisitos dos conjuntos do Padrão. As fichas do Atlas identificam o Padrão. A consulta usa os nomes locais em desenvolvimento e preserva o ID técnico. Um ID sem ficha no modo atual permanece sem bônus. O catálogo não concede itens.

O inventário do Padrão mostra a origem do Selo, os PV com e sem equipamento e a próxima tentativa de 1-2. A prévia usa os dados da fase. O Selo continua sendo o único equipamento funcional desta etapa. O inventário clássico segue em consulta. Ainda faltam aquisição, escolha e aplicação dos demais itens, além do balanceamento. Nenhum número dos catálogos foi aplicado ao combate nesta etapa.

[Ensaio de inventário](../../scripts/README.md#inventários-por-modo) · Em perfil isolado, duas sessões do editor confirmaram a reabertura com 31 PV e a leitura dos exemplos de teste nos dois modos. Falta o [aceite visual por ambiente](VALIDACOES-P1-P2.md#p2).

## P2-04 · Decisões de balanceamento

Complemento às Diretrizes Alinhadas de 21/12/2026, em entregas/00-entrada-geral/recebidos. A implementação permanece planejada.

- Passo da Garoa (SET_STD_4P_WIND) dá +25 SPD fixos no catálogo de teste do Padrão. Conferir a aplicação ao fechar quatro peças quando o sistema estiver integrado.
- Crescimento por modo continua candidato. Para simular com 400 PV no nível 1, usar provisoriamente n = nível − 1, Clássico = base × (1 + 0,10 × n), Padrão = base × 1,08ⁿ. Confirmar a origem da curva antes de fixá-la. Preservar o tutorial de 31 PV.
- A pressão do chefe é intencional. Com 400 PV, o quarto golpe de 110–120 é fatal sem mitigação. Pode-se reduzir a vida do chefe do exemplo para acomodar defesa e cura dentro de aproximadamente 15 turnos. Simular antes de escolher o valor. Não alterar Kouryshuu nem seus limites de laboratório com base neste exemplo.
- Clássico, preliminarmente, conta um turno por ação de personagem comandada pelo jogador e efetivamente executada, inclusive defesa. Navegação, seleção e tentativas recusadas não contam. Separar esta métrica dos relógios de ATB e efeitos.
- **Padrão · regra de contagem aprovada.** Cada ataque básico ou habilidade ativa executada no turno do personagem consome um turno. O turno extra concedido por habilidade também conta, em contador separado dos naturais. Classificar a ação uma única vez. Contra-ataques, assistências e efeitos passivos não consomem turno. Ações inimigas contam apenas para o lado inimigo.
- **Verificação prevista** · Em duelo e 3 contra 1, registrar ações por personagem e turnos naturais e extras por equipe. Um ataque natural seguido de habilidade em turno extra, assistência e contra-ataque deve registrar um turno natural e um extra para o atacante. As duas reações não acrescentam turnos. Não usar o total global de ações aceitas como equivalente a turnos do jogador.

## Evidências e limites

- Para P2-01 a 03, comparar o [painel de combate](../batalhas/PAINEL-BLOCOS.md) e as evidências de [câmera da P1](PRIORIDADE-1.md#evidência-de-câmera--1912). REG-01 a 03 são contratos relacionados. Reabrir somente diante de divergência reproduzida ou mudança aprovada.
- Para P2-04 a 08, preservar o [percurso aprovado](ROTA-DOURADA-BOLA-PERDIDA.md), o [enquadramento do chefe](VITRINE_CHEFES.md) e os [ensaios internos](../regulatorio/ENTRADAS.md). Nenhum resultado de laboratório concede recompensa real automaticamente.
- Para P2-09 a 13, consultar a [diretriz urbana](../../entregas/07-cenarios3d-personagens-animacoes/Cenarios/2026-12-13_evolucao-visual-hub-3d.md), os [recebíveis](../../entregas/NECESSIDADES-ATUAIS.md) e o [editor](EDITOR-FASES-UNREAL.md).
- Os [detalhes adiados da P1](PRIORIDADE-1.md#acabamento-posterior) permanecem separados. O responsável decide o recorte ao abrir a frente correspondente. Nova geração de EXE ou APK e gastos no Tripo dependem de autorização prévia.

[Automações](../../scripts/README.md) · [Pendências](PENDENCIAS.md) · [Estado](ESTADO.md)
