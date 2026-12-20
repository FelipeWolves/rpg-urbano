# Prioridade 1 · Revisão de estabilidade de 15/12/2026

Somente teste interno. A candidata r18 permanece igual. A nova geração de EXE e APK depende de permissão explícita. Não houve aceite físico desta revisão ou mudança de percentual.

## Atlas

- O erro do Gib V2 vinha de pesos dos dedos em vértices do tronco e de influências cruzadas nas mangas. Jackky Smart tinha vértices do casaco sob influência dos dedos. Foram ajustados os pesos e a abertura dos braços no LOD0 e nos clipes correspondentes. A vitrine usa o LOD0 do Jackky para preservar o ajuste. Avaliar custo no Android.
- O teste anterior dos ossos não media tecido. A nova rotina reconstrói a malha deformada com as poses da Unreal, compara comprimentos com o repouso e cruza as ilhas das mãos com triângulos dominados pelo corpo. O alerta inicial de estiramento é de 5 cm adicionais numa aresta. A triagem identifica clipe, instante, região e aresta. Não substitui revisão artística. Reanotar as regiões se houver retopologia.
- Maior alongamento observado na corrida do Gib caiu de 71,38 para 3,55 cm. No Jackky o gesto de concordância passou de 10,32 para 4,33 cm e a reverência de 10,85 para 2,99 cm. Foram amostradas 33, 97 e 145 poses respectivamente. Sem alerta nos três clipes. Em repouso ainda foram detectados 83 pares de triângulos na mão esquerda do Gib e 22 na do Jackky. Verificar contato intencional, dedos, mangas, entrada e saída dos gestos. Pares de triângulos não equivalem ao número de defeitos.
- Igor Mestiço e Jovem Lobo passaram a usar UV de alta precisão no primeiro nível, sem carregamento progressivo nem mipmaps na cor e limite de 2048 na preparação da textura. Monitorar memória e cintilação em movimento. Verificar quatro modelos com referências aprovadas e no pacote real. Orientação frontal é o único aceite visual anterior.
- Saíram apenas do catálogo do Atlas as entradas Piloto e Alado (Refino06). Adulto e Jovem permanecem. As fontes e os recursos históricos continuam preservados.
- A rodada atual tem 19 versões em ensaio interno, incluindo duas entradas adicionais do Jovem Lobo. As 17 da conferência de origem anterior permanecem como recorte específico. As alterações de pesos foram feitas nos recursos da Unreal. Reimportar os FBX originais sem transferir os ajustes pode desfazê-los. Registrar o resultado individual e encerrar a ficha só após decidir o destino de cada versão. Distribuição bloqueada.

## Hub e batalha

1. HUB / AMB. O arrasto limita a distância por quadro e suaviza a curva do centro. A gravação da preferência ocorre depois da transição. Vento, folhas, passo das nuvens e intervalo dos efeitos foram ajustados. Repetir gestos rápidos e lentos nas bordas, comparar com botões, medir os quadros durante o movimento das nuvens e verificar Movimento Reduzido. Flashes e fluidez continuam em reteste no S23 Ultra.
2. FUN / LAB-PVE. [Vitrine oficial](VITRINE_CHEFES.md) com foco 0,70 e campo de visão 19° recuperados do perfil de 13/12. Revisar janela de edição e vitrine comum em perfis novos e existentes. No Android a resolução da captura é 384 ou 512 conforme qualidade de efeitos. A cadência preserva o tempo fracionário, com alvos de 30 e 60 Hz. Não confundir alvo com desempenho medido.
3. AUD. Música de Kouryshuu com ganho base 0,24 e curva quadrática no controle Música. O impacto reutiliza o som local de chute em tom mais baixo e atenua a música por 340 ms. Conferir o ataque real e Testar efeito, com cada canal em 0, 50 e 100%, silêncio e retomada.
4. ENG / VIS. Hub → Lab-Exp → Combate Clássico. O treino abre a referência clássica com ATB em sessão separada. Conferir pausa, abandono, nova tentativa, término e retorno. A busca clássica continua disponível como segunda escolha.

## Verificação local

O módulo do Editor compilou. Em 450×800 e 1024×576, o teste automatizado entrou no Clássico pelo Lab-Exp, verificou o ATB e a restauração da sessão após abandono e resultado simulado. A vitrine leu o campo de visão de 19° nos dois formatos.

O Atlas passou na verificação do catálogo de nove malhas e da referência HD, no enquadramento dos dois gestos de Jackky e no balanço dos braços do Gib V2. Nas 275 poses animadas não houve cruzamento detectado entre as regiões mapeadas das mãos e do corpo. O repouso permanece em revisão. A comparação visual automática ainda precisa de imagens de referência aprovadas.

## Retorno do jogador e próxima fila

Aceites de 15/12 para a situação observada pelo jogador. Aparelho e versão não informados. Kouryshuu teve o enquadramento aprovado. O combate Clássico funcionou. A corrida do Gib V2 não apresentou deformação visível no teste. Continuam separados o aceite da postura, a persistência do enquadramento entre aparelhos, o holograma e o áudio.

Em 19/12 os itens 1 e 2 chegaram à prévia local. Os itens 3 a 6 aguardam execução.

1. **ENG / VIS · Combate Clássico.** Na lateral e na diagonal Noroeste do treino interno no Lab-Exp, Felipe, Gib e Igor ficam à direita (marcas em V ciano) contra Michel, Jackky e Jovem Lobo à esquerda (losangos vermelhos). Os marcadores acompanham os times em todas as perspectivas. Mantém IDs e regras do encontro de referência. Gib usa a pose estática do Atlas neste treino porque não ficou visível com o clipe de repouso. O Jovem Lobo também usa pose estática. O botão de câmera e a tecla C percorrem Lateral → Noroeste → Frente → Nordeste → Lateral. Frente olha de trás da equipe para os adversários. A entrada aleatória escolhe Lateral ou Noroeste para preservar os lados na seleção de comandos. A formação usa os mesmos pontos dos pés em retrato e paisagem. A equipe fica centralizada em um eixo, com recuo de 20 cm entre [F] e [R] no treino e orientação de repouso comum por lado. A câmera produz a diagonal e reserva espaço para o painel. As quatro vistas usam lente de 23° e distâncias adaptadas a duelo, treino, grupo cheio e chefe. O fundo acompanha a distância da câmera. A troca de tela não recria a formação. O avanço do treino é visual e retorna ao ponto de repouso. Para fixar a vista inicial, use `-ClassicCamera=Lateral|Noroeste|Frente|Nordeste`. `Diagonal` equivale a `Noroeste` e `Auto` usa Noroeste na interface empilhada e Lateral na horizontal. A automação com `-Visoes` verifica seis modelos renderizados nas quatro perspectivas e seus lados na lateral e em Noroeste. A prévia registra a seleção, o avanço e o retorno em 3×3, além de duelo, 4×4, 5×5 e chefe nas duas vistas iniciais. A opção `-RetratoAlto` acrescenta 360×772. Conferir manualmente silhuetas, transições, toque e área útil do aparelho. A entrada implementada na P1 ainda requer pacote e aceite físico no S23 Ultra.
2. **Atlas · Jackky Smart.** Em 20/12, o jogador confirmou no Atlas que as deformações observadas foram corrigidas. Aceite visual restrito à correção da malha. Em etapa posterior, revisar o giro dos antebraços e pulsos, a orientação das palmas e a articulação dos dedos ao estender e recolher as mãos. Suavizar também a transição entre repouso e gesto. Próximo da fila, Igor Mestiço v02.
3. **Atlas · Igor Mestiço v02.** Investigar por que o toque não dispara reação. Conferir o vínculo da animação e se mãos e bolsos têm geometria independente. Ajustar modelo e rig conforme necessário. Exigir mãos livres em repouso, resposta visível ao toque e retorno sem atravessar a roupa.
4. **Atlas · Jovem Lobo.** Manter a corrida no ponto de exibição, sem deslocamento acumulado ou saída parcial do quadro. Medir a posição da raiz e os limites projetados do corpo e das asas durante ciclos repetidos. Preservar o deslocamento em batalha.
5. **Atlas · Gib V2.** Usar a postura da corrida do Jovem Lobo como referência. Soltar tronco e ombros da pose original e revisar a alternância de braços e pernas. Comparar passadas lado a lado e repetir as verificações de deformação e contato.
6. **HUB / AMB · Vento.** O movimento foi quase imperceptível e só foi percebido em uma árvore no Panorama. Conferir a influência do vento na folhagem das três alas, em Panorama e Foco, perto e longe. Comparar com a mesma condição de clima, perfil gráfico e Movimento Reduzido. Verificar se as copas respondem de forma perceptível sem oscilar em sincronia.

### Extensão da mão direita · 20/12

No gesto de concordância, a rotação dos dedos em relação à palma chegava a 176,9° na base. Foi ajustada para uma abertura progressiva com flexão de até 30° na base e redução do desvio da palma. Os pesos da malha na junção da palma com o antebraço são compartilhados pelos gestos. As trilhas de reverência permanecem como na etapa de cotovelos. Comparação das poses 43, 65, 80 e 85 reexportadas pela Unreal em `build/qa-p1/jackky-mao-direita.png`. A conferência entre quadros durante a reprodução no Atlas permanece manual. O retorno imediato à pose estática observado perto de 4,65 s na gravação é uma pendência separada.

### Manga e cotovelos · 20/12

Na gravação do jogador, a concordância evidencia a deformação entre 9,4 e 11,1 s, especialmente na extensão à esquerda da tela. No LOD0, os dois cotovelos passaram a distribuir a dobra entre o braço, o antebraço e uma rotação intermediária em `lowerarm_twist_02_l/r`. O ajuste em `lowerarm_twist_01_r` controla a abertura do punho direito, os dois detalhes da roupa e a junção sob a manga. A reexportação dos dois gestos confirmou que só essas três trilhas auxiliares mudaram. Posições de repouso, triângulos, mãos e dedos preservados.

A verificação das poses exportadas pela Unreal no Blender passou sem alertas na concordância (97 poses), reverência (145) e corrida do Gib V2 (33). Na concordância, o menor determinante da transformação local no cotovelo direito passou de 0,064 para 0,627. Na reverência passou de 0,352 para 0,702. Quanto mais próximo de 1, menor a compressão indicada. A maior distância no percentil 95 entre o punho direito e seu apoio ficou em 2,03 cm e 1,99 cm, respectivamente. Os indicadores são aproximações, sem equivalência direta a volume anatômico ou aceite visual.

A comparação técnica em `build/qa-p1/jackky-antes-depois.png` mostra os quadros 43, 65 e 80 da concordância e 60 da reverência. Linha de cima anterior, linha de baixo atual. Cores de diagnóstico. Conferir clipes novos que usem esta malha, pois a compensação depende dos três ossos auxiliares. A pose de repouso continua em revisão separada. Somente teste interno.

### Evidência de pulso · 19/12

Em Jackky Smart, a torção axial direita relativa ao repouso alcançava 179,8° na concordância (quadro 86, 3,58 s) e 167,1° na reverência (quadro 66, 2,75 s). O ajuste de hand_r usa a rotação mínima entre as direções da palma em repouso e em movimento (mão até a base do dedo médio), limitada a 58°. Remove a torção axial local nos dois clipes, com possível mudança na orientação artística da palma. Mantidas as trilhas dos dedos, o tempo e a raiz. Os arquivos originais permanecem disponíveis em b6c644c.

Na concordância, 40 quadros indicaram cruzamento com a manga esquerda. A correção atribui ao antebraço esquerdo 456 vértices das duas ilhas do punho e da pele sob a manga. A reexportação confirmou os mesmos vértices e triângulos. A Central do Atlas passou em 97 poses da concordância, 145 da reverência e 33 da corrida de controle do Gib, sem alertas. A comparação local do pulso direito está em `build/qa-p1/pulso-jackky.png`. A pose de referência com 22 pares de contato entre mão e corpo continua separada dos testes animados. Ensaio interno restrito ao LOD0 da Unreal. Não altera a aprovação de distribuição nem o aceite do jogador.

### Evidência de câmera · 19/12

O ensaio interno do Editor passou em 45 capturas (15 por formato). A maior inclinação da vertical de referência foi 2,38° em 1024×576, 1,70° em 450×800 e 1,41° em 360×772. Nenhum corte estimado. O avanço no 3×3 retornou com 0,000 cm de desvio nos três formatos. A interseção máxima dos retângulos de tronco foi 9,9% durante o avanço. O teste não mede cada pixel de roupa, asas ou cauda. Os retratos são simulações no Windows. Manter em teste interno para revisão visual. A comparação local com b6c644c fica em `build/qa-p1/perspectiva.html`.

## Reteste e autorização

A conferência técnica em Windows não substitui o reteste no Android virtual e no Galaxy S23 Ultra. Ver [automações](../../scripts/README.md#prioridade-1). Aguardar autorização antes de gerar pacotes, instalar ou publicar.
