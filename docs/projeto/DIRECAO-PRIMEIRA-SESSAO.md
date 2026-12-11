# Direção da primeira sessão e qualidade dos personagens

**07/12/2026 · Pré-Alfa.** A [estimativa da demo](PROGRESSO-GERAL.md) mede cobertura e maturidade técnica. O teste no Galaxy S23 Ultra revelou lacunas percebidas antes do combate, principalmente identidade da abertura, leitura do hub, transições, objetivo inicial e visibilidade da progressão.

## Referências e decisões

| Referência observada | Aplicação ao Lobo |
|---|---|
| **Dislyte · Hub em vídeo.** A cidade dá um lugar visível a História, Praça e Provações. Os setores e os letreiros fazem parte da navegação. | Trabalhar o hub central em retrato como chegada à cidade. Organizar História e provações no centro, competição à direita e atividades sociais à esquerda. Remover a grade que sobrepunha o cenário e usar o Terminal ilustrado como rota principal. |
| **Dislyte · Ritual e combate em fotos.** A vitrine enfatiza a silhueta do chefe. Dificuldade e recompensas ficam junto da decisão de desafiar. A arena tem poucos controles por cima do combate. | A vitrine do Kouryshuu antecipa o desafio de dano limitado. No padrão, alvo e habilidade executam a ação em dois toques possíveis, em qualquer orientação. Câmera, pose, impacto e retorno devem tornar o golpe legível. |
| **Dislyte · Espers na gravação.** Ollie usa a pose e o movimento da roupa. Brewster dá peso à arma com animação e efeitos. Javid tem presença em repouso pela postura, cabelo e contraste entre tecidos e metais. | Manter a disposição já aprovada do Atlas. Dar ao Felipe um acabamento próprio e comparar corpo inteiro e close na mesma luz, além de testar a leitura na arena. Reaproveitar esse padrão no elenco após o piloto. |
| **Dislyte · Música e mundo.** A ficção liga ondas sonoras, poderes e personagens. A música aparece em interfaces e lugares. | Usar o Pub e a Performance como locais de música da cidade. Trabalhar temas, sinais de interface e impacto com funções distintas. |
| **Final Fantasy IX · História e clássico.** Alexandria apresenta o conflito por meio do teatro, dos objetivos dos personagens e do lugar. Active Time Events ampliam os pontos de vista. ATB, equipamentos e Trance dão identidade às ações. | Conduzir a História pelos contos autorais. Cada trecho apresenta um motivo, um encontro e uma consequência. Preservar o ATB e as regras do Clássico. Usar momentos de outros personagens e reflexos no Atlas ou Sociograma quando a história justificar. |

Fontes de referência: [universo do Dislyte](https://dislyte.farlightgames.com/), [perfis oficiais de Espers](https://www.youtube.com/channel/UCl0soh4xkFhg-7_1t_JbVUQ), [Final Fantasy IX](https://www.square-enix-games.com/en_GB/games/final-fantasy-ix) e [manual oficial de FFIX](https://shared.fastly.steamstatic.com/store_item_assets/steam/apps/377840/manuals/Manual_EN.pdf). As imagens e a gravação de referência do usuário ficam locais, assim como os dois MP4 originais da abertura de Sonhando.

## Primeiro percurso jogável

1. **Sonhando → hub inicial.** Vídeo local pulável, versão em paisagem ou retrato e término no hub. A r12 confirmou a abertura até o hub nas duas orientações no EXE e em retrato no Android virtual com GPU do computador.
2. **Hub → Terminal 2D → Trem Regional → A Bola Perdida.** Hub 3D abre no perfil de retrato e permite voltar ao 2D. O Terminal abre a tela ilustrada também ao entrar pelo 3D. A rota até o tutorial foi conferida na prévia. Reformulação do interior 3D do Terminal segue adiada.
3. **Tutorial → resultado → inventário.** A1 entra no combate imediatamente depois do alvo marcado. Em caso de múltiplos alvos e habilidade escolhida primeiro, a ação espera a escolha de um alvo válido. A conclusão libera o Selo da Tempestade de QA, com +5% de PV máximo do Felipe nas tentativas seguintes do mesmo tutorial. Duas vitórias automatizadas confirmaram o selo único, o retorno a 2/10 e a recuperação do selo e do bônus. Falta validar uma sessão limpa pela interface e no S23 Ultra. [Resultados da r12](VALIDACAO-PRE-ALFA-R12-2026-12-10.md)
4. **Atlas.** Corpo inteiro com elenco no rodapé, atributos e selo à direita em paisagem ou abaixo em retrato. Mínimo e máximo testados no Felipe. O Gib troca na galeria, ainda começa de costas e as fichas do restante do elenco estão em preparação.

## Próximo corte artístico

A jaqueta verde recebeu acabamento mais fosco. O nariz ganhou brilho localizado e o olho mais visível ganhou tom âmbar. As alterações estão no material de prévia do Felipe do Atlas, com pose, malha, luz e câmera constantes nas comparações de material. A primeira luz de três pontos do Felipe foi ajustada antes desse recorte. A abertura do material e a leitura de corpo inteiro foram verificadas em retrato. O acabamento detalhado da pupila e do outro olho continua pendente.

Usar o Felipe base sem asas para a primeira comparação de qualidade. Tratar malha, texturas, materiais, rig e clipes como entregas editáveis. Reservar Blender para forma, UVs, textura e pesos, Unreal para iluminação, sequência da ação e reaproveitamento de clipes, e Tripo para geração que tenha uma lacuna específica. As asas ficam para evolução posterior. A qualidade precisa ser conferida no Atlas e na arena com vários personagens no S23 Ultra. O primeiro lote pode avançar com os recursos disponíveis, sem novos créditos.

Ordem independente: fechar o olhar em close, ajustar materiais restantes do Felipe, ensaiar repouso e A1 com preparação, contato e retorno, e trabalhar o rig do Kouryshuu com cabeça, asas e cauda. Rever o enquadramento do Atlas em outra rodada com a gravação como referência. O projeto mantém identidade visual, personagens, histórias e interface próprios.
